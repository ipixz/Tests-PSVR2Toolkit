#pragma once

#include <openvr_driver.h>

#include <algorithm>
#include <cmath>
#include <numbers>

namespace psvr2_toolkit {

namespace pose_stabilizer_detail {

inline double Smoothstep(double x) {
  x = std::clamp(x, 0.0, 1.0);
  return x * x * (3.0 - 2.0 * x);
}

inline double Dot(const vr::HmdQuaternion_t &a, const vr::HmdQuaternion_t &b) { return a.w * b.w + a.x * b.x + a.y * b.y + a.z * b.z; }

// Shortest angle between two unit quaternions, in radians. Uses the chord length since acos loses precision for tiny angles.
inline double AngleBetween(const vr::HmdQuaternion_t &a, const vr::HmdQuaternion_t &b) {
  double s = Dot(a, b) < 0.0 ? -1.0 : 1.0;
  double dw = a.w - s * b.w, dx = a.x - s * b.x, dy = a.y - s * b.y, dz = a.z - s * b.z;
  return 4.0 * std::asin(std::min(1.0, 0.5 * std::sqrt(dw * dw + dx * dx + dy * dy + dz * dz)));
}

inline vr::HmdQuaternion_t Slerp(const vr::HmdQuaternion_t &a, vr::HmdQuaternion_t b, double t) {
  if (Dot(a, b) < 0.0) {
    b = {-b.w, -b.x, -b.y, -b.z};
  }
  double halfAngle = AngleBetween(a, b) * 0.5;
  double wa = 1.0 - t, wb = t;
  if (halfAngle > 1e-4) {
    double s = std::sin(halfAngle);
    wa = std::sin((1.0 - t) * halfAngle) / s;
    wb = std::sin(t * halfAngle) / s;
  }
  vr::HmdQuaternion_t q = {wa * a.w + wb * b.w, wa * a.x + wb * b.x, wa * a.y + wb * b.y, wa * a.z + wb * b.z};
  double n = std::sqrt(Dot(q, q));
  return {q.w / n, q.x / n, q.y / n, q.z / n};
}

} // namespace pose_stabilizer_detail

// Holds a pose steady while the device is (nearly) still and gets out of the way once it moves.
// The output never differs from the driver's pose by more than the given radii, so it can hide tracking
// wobble smaller than the radii, but it can't hide drift that keeps going in one direction.
class PoseStabilizer {
public:
  struct Radii {
    double positionMeters;
    double rotationRadians;
  };

  void Reset() { m_hasState = false; }

  void Apply(vr::DriverPose_t &pose, double nowSeconds, const Radii &radii) {
    using namespace pose_stabilizer_detail;

    if (!pose.poseIsValid || !pose.deviceIsConnected || pose.result != vr::TrackingResult_Running_OK || radii.positionMeters <= 0.0 ||
        radii.rotationRadians <= 0.0) {
      Reset();
      return;
    }

    double dt = nowSeconds - m_lastTime;
    m_lastTime = nowSeconds;
    if (!m_hasState || dt > kMaxGapSeconds) {
      std::copy(pose.vecPosition, pose.vecPosition + 3, m_position);
      m_rotation = pose.qRotation;
      m_motion = 1.0;
      m_hasState = true;
      return;
    }
    dt = std::max(dt, 0.0);

    double delta[3];
    for (int i = 0; i < 3; ++i) {
      delta[i] = pose.vecPosition[i] - m_position[i];
    }
    double distance = std::sqrt(delta[0] * delta[0] + delta[1] * delta[1] + delta[2] * delta[2]);
    double positionMotion = MotionAmount(distance / radii.positionMeters);
    double positionBlend = Blend(positionMotion, dt);
    if (distance > radii.positionMeters) {
      positionBlend = std::max(positionBlend, 1.0 - radii.positionMeters / distance);
    }
    for (int i = 0; i < 3; ++i) {
      m_position[i] += delta[i] * positionBlend;
    }

    double angle = AngleBetween(m_rotation, pose.qRotation);
    double rotationMotion = MotionAmount(angle / radii.rotationRadians);
    double rotationBlend = Blend(rotationMotion, dt);
    if (angle > radii.rotationRadians) {
      rotationBlend = std::max(rotationBlend, 1.0 - radii.rotationRadians / angle);
    }
    m_rotation = Slerp(m_rotation, pose.qRotation, rotationBlend);

    // SteamVR extrapolates poses using these, so noise in them also shows up as wobble.
    // React to motion right away, but fade out slowly to avoid flickering between both states.
    m_motion = std::max({positionMotion, rotationMotion, m_motion * std::exp(-dt / kMotionReleaseSeconds)});

    for (int i = 0; i < 3; ++i) {
      pose.vecPosition[i] = m_position[i];
      pose.vecVelocity[i] *= m_motion;
      pose.vecAcceleration[i] *= m_motion;
      pose.vecAngularVelocity[i] *= m_motion;
      pose.vecAngularAcceleration[i] *= m_motion;
    }
    pose.qRotation = m_rotation;
  }

private:
  static constexpr double kStillCutoffHz = 0.03;
  static constexpr double kMovingCutoffHz = 100.0;
  static constexpr double kMotionReleaseSeconds = 0.15;
  static constexpr double kMaxGapSeconds = 0.25;

  // 0 inside the inner half of the radius, ramping up to 1 at its edge.
  static double MotionAmount(double normalizedDistance) { return pose_stabilizer_detail::Smoothstep(normalizedDistance * 2.0 - 1.0); }

  static double Blend(double motion, double dt) {
    double cutoffHz = kStillCutoffHz + (kMovingCutoffHz - kStillCutoffHz) * motion;
    return 1.0 - std::exp(-2.0 * std::numbers::pi * cutoffHz * dt);
  }

  bool m_hasState = false;
  double m_lastTime = 0.0;
  double m_motion = 1.0;
  double m_position[3] = {};
  vr::HmdQuaternion_t m_rotation = {1.0, 0.0, 0.0, 0.0};
};

// Measures how far a pose wanders within a time window. Used for logging only.
class PoseWander {
public:
  void Add(const vr::DriverPose_t &pose) {
    if (m_samples++ == 0) {
      std::copy(pose.vecPosition, pose.vecPosition + 3, m_min);
      std::copy(pose.vecPosition, pose.vecPosition + 3, m_max);
      m_firstRotation = pose.qRotation;
      m_maxAngle = 0.0;
    }
    for (int i = 0; i < 3; ++i) {
      m_min[i] = std::min(m_min[i], pose.vecPosition[i]);
      m_max[i] = std::max(m_max[i], pose.vecPosition[i]);
    }
    m_maxAngle = std::max(m_maxAngle, pose_stabilizer_detail::AngleBetween(m_firstRotation, pose.qRotation));
  }

  void Reset() { m_samples = 0; }

  int Samples() const { return m_samples; }
  double PositionMillimeters() const { return std::hypot(m_max[0] - m_min[0], m_max[1] - m_min[1], m_max[2] - m_min[2]) * 1000.0; }
  double RotationDegrees() const { return m_maxAngle * 180.0 / std::numbers::pi; }

private:
  int m_samples = 0;
  double m_min[3] = {};
  double m_max[3] = {};
  double m_maxAngle = 0.0;
  vr::HmdQuaternion_t m_firstRotation = {1.0, 0.0, 0.0, 0.0};
};

} // namespace psvr2_toolkit
