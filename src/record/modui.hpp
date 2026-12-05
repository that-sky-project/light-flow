#ifndef __RECORD_MODUI_HPP__
#define __RECORD_MODUI_HPP__

#include "record/lightflow.hpp"

class LightFlowMod;

// ----------------------------------------------------------------------------
// [SECTION] LightFlowUi
// ----------------------------------------------------------------------------

class LightFlowUi {
public:
  static constexpr const char *kCodecs[] = {
    "libx264",
    "h264_mf",
    "libopenh264",
    "mpeg4",
    "h264_nvenc",
    "hevc_nvenc"
  };

  static constexpr const char *kLanguages[] = {
    "English",
    "简体中文"
  };

  static constexpr const char *kLanguageKeys[] = {
    "en_US",
    "zh_CN"
  };

  LightFlowUi() = default;
  ~LightFlowUi() = default;
  LightFlowUi(const LightFlowUi &) = delete;
  LightFlowUi(LightFlowUi &&) = delete;
  LightFlowUi &operator=(const LightFlowUi &) = delete;

  void Initialize(LightFlowMod *mod);
  void BuildScene(LightFlowMod *mod);

  inline void ToggleMenu() { m_menuOpen = !m_menuOpen; }
  inline bool IsMenuOpen() const { return m_menuOpen; }

private:
  // Render simple overlay window.
  void m_DrawOverlay(LightFlowMod *mod);

  // Render the main panel.
  void m_DrawPanel(LightFlowMod *mod);

  // Render subpanels.
  void m_DrawRecoringTab(LightFlowMod *mod);
  void m_DrawSettings(LightFlowMod *mod);
  void m_DrawAbouts(LightFlowMod *mod);

  // File system operations.
  void m_BrowseOutput(LightFlowMod *mod);
  void m_OpenCapturesFolder(LightFlowMod *mod);

  char m_outputBuffer[1024] = {0};
  bool m_menuOpen = false;
};

#endif
