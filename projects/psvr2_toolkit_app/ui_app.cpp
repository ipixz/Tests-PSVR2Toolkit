#include "ui_app.h"

#include "custom_share_manager.h"

namespace psvr2_toolkit {

UIApp::UIApp(float scale) :
  m_io(&ImGui::GetIO()),
  m_viewport(ImGui::GetMainViewport())
{
  m_io->ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
  m_io->IniFilename = nullptr;
  m_io->LogFilename = nullptr;

  ImGui::StyleColorsDark(); // Set our default style to dark.

  ImGuiStyle &style = ImGui::GetStyle();
  style.ScaleAllSizes(scale);
  style.FontScaleDpi = scale;

  m_io->Fonts->AddFontFromFileTTF("c:\\Windows\\Fonts\\segoeui.ttf", 18.0f);
  m_largeFont = m_io->Fonts->AddFontFromFileTTF("c:\\Windows\\Fonts\\segoeui.ttf", 32.0f);
}

void UIApp::FetchSettings() {
  DriverCommand command{};
  command.type = DriverCommandType::LiveSettingsGet;
  if (CustomShareManager::getSingleton()->submitCommand(command)) {
    m_settings = command.liveSettings;
    m_synced = true;
    m_status = "Synced with running driver.";
  } else {
    m_status = "Failed to read settings from driver.";
  }
}

void UIApp::SendSettings() {
  DriverCommand command{};
  command.type = DriverCommandType::LiveSettingsSet;
  command.liveSettings = m_settings;
  if (CustomShareManager::getSingleton()->submitCommand(command)) {
    m_status = "Applied & saved to steamvr.vrsettings.";
  } else {
    m_status = "Failed to send command to driver.";
  }
}

void UIApp::NewFrame() {
  bool driverActive = CustomShareManager::getSingleton()->getDriverActive();
  if (driverActive && !m_synced) {
    FetchSettings();
  } else if (!driverActive && m_synced) {
    m_synced = false;
    m_status = "Driver disconnected. Waiting for SteamVR...";
  }

  ImGui::SetNextWindowPos(m_viewport->Pos);
  ImGui::SetNextWindowSize(m_viewport->Size);
  ImGui::Begin("PlayStation VR2 Toolkit", nullptr, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoDecoration);

  ImGui::PushFont(m_largeFont);
  ImGui::Text("Live Settings");
  ImGui::PopFont();
  ImGui::TextColored(driverActive ? ImVec4(0.35f, 0.90f, 0.45f, 1.0f) : ImVec4(0.95f, 0.65f, 0.25f, 1.0f),
                     driverActive ? "Driver Status: Connected" : "Driver Status: Offline");
  ImGui::SameLine();
  if (ImGui::SmallButton("Refresh") && driverActive) {
    FetchSettings();
  }
  ImGui::TextDisabled("%s", m_status);
  ImGui::Separator();

  bool changed = false;
  ImGui::BeginDisabled(!m_synced);

  ImGui::Text("Live Toggles (No Restart Needed)");
  changed |= ImGui::Checkbox("Disable Camera 2 & 3 Relocalizer (Experimental Filter)", &m_settings.enableRelocalizerFilter);
  changed |= ImGui::Checkbox("Passthrough Camera Upload (UploadBC4)", &m_settings.enableCameraUpload);
  changed |= ImGui::Checkbox("Custom Controller LED Model (Reconnect/Init)", &m_settings.enableCustomLedModel);
  changed |= ImGui::Checkbox("Controller Pose Offset", &m_settings.enableControllerPoseOffset);
  changed |= ImGui::Checkbox("Eye / Gaze Tracking Updates", &m_settings.enableGazeUpdates);

  ImGui::Spacing();
  ImGui::Separator();
  ImGui::Text("Tracking Stabilizer (No Restart Needed)");
  changed |= ImGui::Checkbox("Steady Headset When Still", &m_settings.stabilizeHeadset);
  changed |= ImGui::Checkbox("Steady Controllers When Still", &m_settings.stabilizeControllers);
  ImGui::SetNextItemWidth(ImGui::GetFontSize() * 14.0f);
  ImGui::SliderFloat("Strength", &m_settings.stabilizerStrength, 0.25f, 4.0f, "%.2fx", ImGuiSliderFlags_AlwaysClamp);
  changed |= ImGui::IsItemDeactivatedAfterEdit(); // Apply on release, since every change is saved to disk.
  changed |= ImGui::Checkbox("Log Tracking Movement (Every 5s, to vrserver.txt)", &m_settings.logTrackingWander);

  ImGui::Spacing();
  ImGui::Separator();
  ImGui::Text("Startup Settings (Requires SteamVR Restart)");
  changed |= ImGui::Checkbox("Use libusb-1.0 for Headset USB", &m_settings.enableCaesarUsbLibusb);

  ImGui::Spacing();
  if (ImGui::Button("Reset to Recommended")) {
    m_settings = k_recommendedLiveSettings;
    changed = true;
  }

  ImGui::EndDisabled();
  ImGui::End();

  if (changed) {
    SendSettings();
  }
}

}
