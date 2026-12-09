#ifndef __RECORD_MODUI_HPP__
#define __RECORD_MODUI_HPP__

#include "record/lightflow.hpp"

class LightFlowMod;

// ----------------------------------------------------------------------------
// [SECTION] LightFlowUi
// ----------------------------------------------------------------------------

class LightFlowUi {
public:
  static constexpr cstring kLanguages[] = {
    "English",
    "简体中文"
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

  void SetAvaliableEncoders();
  void SetOutput(i32 outputMode, const TgcString &target);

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
  TgcString m_BrowseOutput(LightFlowMod *mod);
  void m_OpenCapturesFolder(LightFlowMod *mod);

  void m_SyncBuffer(const LightFlowSettings &src);

  char m_outputBuffer[1024] = {0};
  bool m_menuOpen = false;
};

#endif
