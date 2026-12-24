#include "common.h"
#include "driver_interface/caesar_manager.h"
#include "custom_share_manager.h"
#include "caesar_usb_thread.h"
#include "trigger_effect_manager.h"
#include "utils/driver_settings.h"
#include "util.h"

#include "command_thread.h"

namespace psvr2_toolkit {
std::atomic<bool> CommandThread::m_running{false};
std::thread CommandThread::m_thread;

void CommandThread::Initialize() {
  if (!m_running) {
    m_running = true;
    m_thread = std::thread(&CommandThread::ThreadLoop);
  }
}

void CommandThread::Stop() {
  if (m_running) {
    m_running = false;
    if (m_thread.joinable()) {
      m_thread.join();
    }
  }
}

void CommandThread::ThreadLoop() {
  CustomShareManager *customShareManager = CustomShareManager::getSingleton();

  customShareManager->claimDriverMutex();

  while (m_running) {
    DriverCommand *command = customShareManager->popCommand(10);
    CaesarManager *caesarManager = CaesarManager::getSingleton();

    // This should run about every 10ms since popCommand is set to timeout after 10ms.
    TriggerEffectManager::Instance()->Update();

    if (command) {
      if (command->type == DriverCommandType::LiveSettingsSet) {
        if (vr::VRSettings()) {
          vr::VRSettings()->SetBool(STEAMVR_SETTINGS_SECTION_PLAYSTATION_VR2_EX, STEAMVR_SETTINGS_ENABLE_RELOCALIZER_FILTER,
                                    command->liveSettings.enableRelocalizerFilter);
          vr::VRSettings()->SetBool(STEAMVR_SETTINGS_SECTION_PLAYSTATION_VR2_EX, STEAMVR_SETTINGS_ENABLE_CAMERA_UPLOAD,
                                    command->liveSettings.enableCameraUpload);
          vr::VRSettings()->SetBool(STEAMVR_SETTINGS_SECTION_PLAYSTATION_VR2_EX, STEAMVR_SETTINGS_ENABLE_CUSTOM_LED_MODEL,
                                    command->liveSettings.enableCustomLedModel);
          vr::VRSettings()->SetBool(STEAMVR_SETTINGS_SECTION_PLAYSTATION_VR2_EX, STEAMVR_SETTINGS_ENABLE_CONTROLLER_POSE_OFFSET,
                                    command->liveSettings.enableControllerPoseOffset);
          vr::VRSettings()->SetBool(STEAMVR_SETTINGS_SECTION_PLAYSTATION_VR2_EX, STEAMVR_SETTINGS_ENABLE_GAZE_UPDATES,
                                    command->liveSettings.enableGazeUpdates);
          vr::VRSettings()->SetBool(STEAMVR_SETTINGS_SECTION_PLAYSTATION_VR2_EX, STEAMVR_SETTINGS_ENABLE_CAESAR_USB_LIBUSB,
                                    command->liveSettings.enableCaesarUsbLibusb);
          vr::VRSettings()->SetBool(STEAMVR_SETTINGS_SECTION_PLAYSTATION_VR2_EX, STEAMVR_SETTINGS_STABILIZE_HEADSET, command->liveSettings.stabilizeHeadset);
          vr::VRSettings()->SetBool(STEAMVR_SETTINGS_SECTION_PLAYSTATION_VR2_EX, STEAMVR_SETTINGS_STABILIZE_CONTROLLERS, command->liveSettings.stabilizeControllers);
          vr::VRSettings()->SetBool(STEAMVR_SETTINGS_SECTION_PLAYSTATION_VR2_EX, STEAMVR_SETTINGS_LOG_TRACKING_WANDER, command->liveSettings.logTrackingWander);
          vr::VRSettings()->SetFloat(STEAMVR_SETTINGS_SECTION_PLAYSTATION_VR2_EX, STEAMVR_SETTINGS_STABILIZER_STRENGTH, command->liveSettings.stabilizerStrength);
          DriverSettings::SyncLiveSettings();
          Util::DriverLog("Updated live settings via CommandThread.");
        }
      } else if (command->type == DriverCommandType::LiveSettingsGet) {
        if (vr::VRSettings()) {
          DriverSettings::SyncLiveSettings();
          command->liveSettings.enableRelocalizerFilter = DriverSettings::Live::relocalizerFilter.load(std::memory_order_relaxed);
          command->liveSettings.enableCameraUpload = DriverSettings::Live::cameraUpload.load(std::memory_order_relaxed);
          command->liveSettings.enableCustomLedModel = DriverSettings::Live::customLedModel.load(std::memory_order_relaxed);
          command->liveSettings.enableControllerPoseOffset = DriverSettings::Live::controllerPoseOffset.load(std::memory_order_relaxed);
          command->liveSettings.enableGazeUpdates = DriverSettings::Live::gazeUpdates.load(std::memory_order_relaxed);
          command->liveSettings.stabilizeHeadset = DriverSettings::Live::stabilizeHeadset.load(std::memory_order_relaxed);
          command->liveSettings.stabilizeControllers = DriverSettings::Live::stabilizeControllers.load(std::memory_order_relaxed);
          command->liveSettings.logTrackingWander = DriverSettings::Live::logTrackingWander.load(std::memory_order_relaxed);
          command->liveSettings.stabilizerStrength = DriverSettings::Live::stabilizerStrength.load(std::memory_order_relaxed);
          command->liveSettings.enableCaesarUsbLibusb =
              DriverSettings::GetOrInitBool(STEAMVR_SETTINGS_ENABLE_CAESAR_USB_LIBUSB, SETTING_ENABLE_CAESAR_USB_LIBUSB_DEFAULT_VALUE);
        }
      } else if (caesarManager && caesarManager->imuStatusThread) {
        switch (command->type) {
        case DriverCommandType::GazeCalibrationSet: {
          caesarManager->imuStatusThread->ControlCommand(true, 0x0D, &command->gazeCalibration.payload, sizeof(GazeCalibrationPacket), 0, 0,
                                                         reinterpret_cast<uint16_t &>(command->gazeCalibration.reportMode));

          break;
        }
        case DriverCommandType::GazeCalibrationGet: {
          caesarManager->imuStatusThread->ControlCommand(false, 0x8D, &command->gazeCalibration.payload, sizeof(GazeCalibrationPacket), 0, 0,
                                                         reinterpret_cast<uint16_t &>(command->gazeCalibration.status));

          break;
        }
        case DriverCommandType::HeadsetRumbleSet: {
          caesarManager->imuStatusThread->ControlCommand(true, 0x08, &command->headsetRumble.rumbleHz, 1, 0, 0, 1);

          break;
        }
        case DriverCommandType::UsbConnectionStateSet: {
          CaesarUsbThread::SetUsbConnectionState(command->usbConnection.isConnected);

          break;
        }
        case DriverCommandType::TriggerEffectSet: {
          TriggerEffectManager::Instance()->SetSlotEffect(command->triggerEffect.slot, command->triggerEffect.payload);

          break;
        }
        }
      }

      customShareManager->fulfillCommand(command);
    }
  }

  customShareManager->releaseDriverMutex();
}
} // namespace psvr2_toolkit