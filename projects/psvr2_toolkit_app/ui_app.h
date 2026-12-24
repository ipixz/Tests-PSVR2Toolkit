#pragma once

#include "common.h"
#include "imgui.h"

namespace psvr2_toolkit {

class UIApp {
public:
  UIApp(float scale);

  void NewFrame();

private:
  void FetchSettings();
  void SendSettings();

  ImGuiIO *m_io;
  ImGuiViewport *m_viewport;

  ImFont *m_largeFont;

  LiveSettingsPacket m_settings = k_recommendedLiveSettings;
  bool m_synced = false;
  const char *m_status = "Waiting for SteamVR PSVR2 driver...";
};

}
