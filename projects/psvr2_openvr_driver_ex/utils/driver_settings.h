#pragma once

#include <atomic>
#include <openvr_driver.h>

#define STEAMVR_SETTINGS_SECTION_PLAYSTATION_VR2_EX "playstation_vr2_ex"

#define STEAMVR_SETTINGS_DISABLE_CHAPERONE "disableChaperone"
#define STEAMVR_SETTINGS_DISABLE_SENSE "disableSense"
#define STEAMVR_SETTINGS_DISABLE_GAZE "disableGaze"
#define STEAMVR_SETTINGS_USE_TOOLKIT_SYNC "useToolkitSync"
#define STEAMVR_SETTINGS_USE_ENHANCED_HAPTICS "useEnhancedHaptics"
#define STEAMVR_SETTINGS_DISABLE_HIDDEN_AREA_MESH "disableHiddenAreaMesh"
#define STEAMVR_SETTINGS_USE_LONGER_INITIAL_LED_PERIODS "useLongerInitialLEDPeriods"

// Live-toggleable & diagnostic settings (updated on change via VREvent_OtherSectionSettingChanged)
#define STEAMVR_SETTINGS_ENABLE_RELOCALIZER_FILTER "enableRelocalizerFilter"
#define STEAMVR_SETTINGS_ENABLE_CAMERA_UPLOAD "enableCameraUpload"
#define STEAMVR_SETTINGS_ENABLE_CUSTOM_LED_MODEL "enableCustomLedModel"
#define STEAMVR_SETTINGS_ENABLE_CONTROLLER_POSE_OFFSET "enableControllerPoseOffset"
#define STEAMVR_SETTINGS_ENABLE_GAZE_UPDATES "enableGazeUpdates"
#define STEAMVR_SETTINGS_ENABLE_CAESAR_USB_LIBUSB "enableCaesarUsbLibusb"
#define STEAMVR_SETTINGS_STABILIZE_HEADSET "stabilizeHeadset"
#define STEAMVR_SETTINGS_STABILIZE_CONTROLLERS "stabilizeControllers"
#define STEAMVR_SETTINGS_LOG_TRACKING_WANDER "logTrackingWander"
#define STEAMVR_SETTINGS_STABILIZER_STRENGTH "stabilizerStrength"

#define SETTING_DISABLE_CHAPERONE_DEFAULT_VALUE false
#define SETTING_DISABLE_SENSE_DEFAULT_VALUE false
#define SETTING_DISABLE_GAZE_DEFAULT_VALUE false
#define SETTING_USE_TOOLKIT_SYNC_DEFAULT_VALUE true
#define SETTING_USE_ENHANCED_HAPTICS_DEFAULT_VALUE true
#define SETTING_DISABLE_HIDDEN_AREA_MESH_DEFAULT_VALUE false
#define SETTING_USE_LONGER_INITIAL_LED_PERIODS_DEFAULT_VALUE false

#define SETTING_ENABLE_RELOCALIZER_FILTER_DEFAULT_VALUE false
#define SETTING_ENABLE_CAMERA_UPLOAD_DEFAULT_VALUE true
#define SETTING_ENABLE_CUSTOM_LED_MODEL_DEFAULT_VALUE true
#define SETTING_ENABLE_CONTROLLER_POSE_OFFSET_DEFAULT_VALUE true
#define SETTING_ENABLE_GAZE_UPDATES_DEFAULT_VALUE true
#define SETTING_ENABLE_CAESAR_USB_LIBUSB_DEFAULT_VALUE true
#define SETTING_STABILIZE_HEADSET_DEFAULT_VALUE true
#define SETTING_STABILIZE_CONTROLLERS_DEFAULT_VALUE true
#define SETTING_LOG_TRACKING_WANDER_DEFAULT_VALUE false
#define SETTING_STABILIZER_STRENGTH_DEFAULT_VALUE 1.0f

namespace psvr2_toolkit {

class DriverSettings {
public:
  struct Live {
    inline static std::atomic<bool> relocalizerFilter{SETTING_ENABLE_RELOCALIZER_FILTER_DEFAULT_VALUE};
    inline static std::atomic<bool> cameraUpload{SETTING_ENABLE_CAMERA_UPLOAD_DEFAULT_VALUE};
    inline static std::atomic<bool> customLedModel{SETTING_ENABLE_CUSTOM_LED_MODEL_DEFAULT_VALUE};
    inline static std::atomic<bool> controllerPoseOffset{SETTING_ENABLE_CONTROLLER_POSE_OFFSET_DEFAULT_VALUE};
    inline static std::atomic<bool> gazeUpdates{SETTING_ENABLE_GAZE_UPDATES_DEFAULT_VALUE};
    inline static std::atomic<bool> stabilizeHeadset{SETTING_STABILIZE_HEADSET_DEFAULT_VALUE};
    inline static std::atomic<bool> stabilizeControllers{SETTING_STABILIZE_CONTROLLERS_DEFAULT_VALUE};
    inline static std::atomic<bool> logTrackingWander{SETTING_LOG_TRACKING_WANDER_DEFAULT_VALUE};
    inline static std::atomic<float> stabilizerStrength{SETTING_STABILIZER_STRENGTH_DEFAULT_VALUE};
  };

  static bool GetBool(const char *pchSettingsKey, bool defaultValue) {
    vr::EVRSettingsError error;
    bool value = vr::VRSettings()->GetBool(STEAMVR_SETTINGS_SECTION_PLAYSTATION_VR2_EX, pchSettingsKey, &error);
    if (error != vr::EVRSettingsError::VRSettingsError_None) {
      value = defaultValue;
    }
    return value;
  }

  static bool GetOrInitBool(const char *pchSettingsKey, bool defaultValue) {
    vr::EVRSettingsError error;
    bool value = vr::VRSettings()->GetBool(STEAMVR_SETTINGS_SECTION_PLAYSTATION_VR2_EX, pchSettingsKey, &error);
    if (error == vr::EVRSettingsError::VRSettingsError_UnsetSettingHasNoDefault) {
      vr::VRSettings()->SetBool(STEAMVR_SETTINGS_SECTION_PLAYSTATION_VR2_EX, pchSettingsKey, defaultValue);
      return defaultValue;
    }
    if (error != vr::EVRSettingsError::VRSettingsError_None) {
      return defaultValue;
    }
    return value;
  }

  static float GetFloat(const char *pchSettingsKey, float defaultValue) {
    vr::EVRSettingsError error;
    float value = vr::VRSettings()->GetFloat(STEAMVR_SETTINGS_SECTION_PLAYSTATION_VR2_EX, pchSettingsKey, &error);
    if (error != vr::EVRSettingsError::VRSettingsError_None) {
      value = defaultValue;
    }
    return value;
  }

  static void SyncLiveSettings() {
    Live::relocalizerFilter.store(GetOrInitBool(STEAMVR_SETTINGS_ENABLE_RELOCALIZER_FILTER, SETTING_ENABLE_RELOCALIZER_FILTER_DEFAULT_VALUE),
                                  std::memory_order_relaxed);
    Live::cameraUpload.store(GetOrInitBool(STEAMVR_SETTINGS_ENABLE_CAMERA_UPLOAD, SETTING_ENABLE_CAMERA_UPLOAD_DEFAULT_VALUE), std::memory_order_relaxed);
    Live::customLedModel.store(GetOrInitBool(STEAMVR_SETTINGS_ENABLE_CUSTOM_LED_MODEL, SETTING_ENABLE_CUSTOM_LED_MODEL_DEFAULT_VALUE),
                               std::memory_order_relaxed);
    Live::controllerPoseOffset.store(
        GetOrInitBool(STEAMVR_SETTINGS_ENABLE_CONTROLLER_POSE_OFFSET, SETTING_ENABLE_CONTROLLER_POSE_OFFSET_DEFAULT_VALUE), std::memory_order_relaxed);
    Live::gazeUpdates.store(GetOrInitBool(STEAMVR_SETTINGS_ENABLE_GAZE_UPDATES, SETTING_ENABLE_GAZE_UPDATES_DEFAULT_VALUE), std::memory_order_relaxed);
    Live::stabilizeHeadset.store(GetBool(STEAMVR_SETTINGS_STABILIZE_HEADSET, SETTING_STABILIZE_HEADSET_DEFAULT_VALUE), std::memory_order_relaxed);
    Live::stabilizeControllers.store(GetBool(STEAMVR_SETTINGS_STABILIZE_CONTROLLERS, SETTING_STABILIZE_CONTROLLERS_DEFAULT_VALUE), std::memory_order_relaxed);
    Live::logTrackingWander.store(GetBool(STEAMVR_SETTINGS_LOG_TRACKING_WANDER, SETTING_LOG_TRACKING_WANDER_DEFAULT_VALUE), std::memory_order_relaxed);
    Live::stabilizerStrength.store(GetFloat(STEAMVR_SETTINGS_STABILIZER_STRENGTH, SETTING_STABILIZER_STRENGTH_DEFAULT_VALUE), std::memory_order_relaxed);
  }

  static int GetInt32(const char *pchSettingsKey, int defaultValue) {
    vr::EVRSettingsError error;
    int value = vr::VRSettings()->GetInt32(STEAMVR_SETTINGS_SECTION_PLAYSTATION_VR2_EX, pchSettingsKey, &error);
    if (error != vr::EVRSettingsError::VRSettingsError_None) {
      value = defaultValue;
    }
    return value;
  }
};

} // namespace psvr2_toolkit
