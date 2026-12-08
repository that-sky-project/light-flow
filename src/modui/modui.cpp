#include <algorithm>
#include <cstdio>

#include <Windows.h>
#include <commdlg.h>
#include <shellapi.h>
#include <imgui.h>

#include "modui/modui.hpp"
#include "utils/fsUtils.hpp"
#include "utils/stringUtils.hpp"
#include "modui/i18n.hpp"
#include "modui/uiHelpers.hpp"

// ---------------------------------------------------------------------------
// [SECTION] LightFlowUi
// ---------------------------------------------------------------------------

void LightFlowUi::Initialize(
  LightFlowMod *mod
) {
  if (!mod)
    return;

  snprintf(m_outputBuffer, sizeof(m_outputBuffer), "%s", mod->m_settings.output.c_str());
}

void LightFlowUi::BuildScene(
  LightFlowMod *mod
) {
  if (!mod)
    return;

  m_DrawOverlay(mod);

  if (m_menuOpen)
    m_DrawPanel(mod);
}

void LightFlowUi::m_DrawOverlay(LightFlowMod *mod) {
  if (!mod->m_capturing || !mod->m_settings.showOverlay)
    return;

  u64 captured = mod->m_capturedFrames.load();
  u64 dropped = mod->m_droppedFrames.load();

  std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();
  i64 seconds = std::chrono::duration_cast<std::chrono::seconds>(
    now - mod->m_startTime).count();

  ImGui::PushID("light-flow-overlay");
  ImGui::SetNextWindowPos(ImVec2(18.0f, 18.0f), ImGuiCond_Always);
  ImGui::SetNextWindowBgAlpha(0.55f);

  ImGuiWindowFlags flags =
    ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs |
    ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing |
    ImGuiWindowFlags_NoNav | ImGuiWindowFlags_AlwaysAutoResize;

  if (ImGui::Begin("##light-flow-rec", nullptr, flags)) {
    ImGui::TextColored(ImVec4(1.0f, 0.25f, 0.25f, 1.0f), "REC");
    ImGui::SameLine();
    ImGui::Text(
      "%02lld:%02lld F:%llu D:%llu",
      static_cast<i64>(seconds / 60),
      static_cast<i64>(seconds % 60),
      static_cast<u64>(captured),
      static_cast<u64>(dropped));
  }
  ImGui::End();
  ImGui::PopID();
}

void LightFlowUi::m_DrawPanel(LightFlowMod *mod) {
  bool open = m_menuOpen;

  ImGui::PushID("light-flow-panel");
  ImGui::SetNextWindowSize(ImVec2(560.0f, 0.0f), ImGuiCond_FirstUseEver);
  ImGui::SetNextWindowSizeConstraints(ImVec2(480.0f, 320.0f), ImVec2(FLT_MAX, FLT_MAX));
  ImGui::PushStyleVarX(ImGuiStyleVar_SeparatorTextAlign, 0.5f);

  if (ImGui::Begin(T_ID("light_flow_mod_window_name"), &open)) {
    if (ImGui::BeginTabBar("##nav")) {
      if (ImGui::BeginTabItem(T_ID("mod_window_nav_recording"))) {
        m_DrawRecoringTab(mod);
        ImGui::EndTabItem();
      }
      if (ImGui::BeginTabItem(T_ID("mod_window_nav_settings"))) {
        m_DrawAbouts(mod);
        m_DrawSettings(mod);
        ImGui::EndTabItem();
      }
      ImGui::EndTabBar();
    }
  }
  ImGui::End();

  ImGui::PopStyleVar();
  ImGui::PopID();

  m_menuOpen = open;
}

void LightFlowUi::m_DrawRecoringTab(LightFlowMod *mod) {
  ImGui::TextDisabled("Game profile: %s", GetGameProfileName(mod->m_profile));
  ImGui::Separator();

  ImGui::SetNextItemWidth(-220.0f);
  ImGui::InputText("##output", m_outputBuffer, sizeof(m_outputBuffer));
  if (ImGui::IsItemEdited()) {
    mod->m_settings.output = m_outputBuffer;
    mod->MarkSettingsDirty();
  }
  ImGui::SameLine();
  if (ImGui::Button(T_ID("mod_record_browse_file")))
    m_BrowseOutput(mod);
  ImGui::SameLine();
  if (ImGui::Button(T_ID("mod_record_open_folder")))
    m_OpenCapturesFolder(mod);

  // ImGui::TextDisabled(
  //   "Empty = <mod folder>\\captures\\light-flow-<time>.mp4. "
  //   "rtmp://, srt://, udp:// URLs are written directly.");

  ImGui::Spacing();

  // if (mod->m_capturing) {
  //   i64 seconds = std::chrono::duration_cast<std::chrono::seconds>(
  //     std::chrono::steady_clock::now() - mod->m_startTime).count();

  //   int queued = 0;
  //   {
  //     std::lock_guard<std::mutex> lock(mod->m_queueMutex);
  //     queued = static_cast<int>(mod->m_queue.size());
  //   }

  //   ImGui::Text(
  //     "State: recording%s",
  //     mod->m_failed.load() ? " (error)" : "");
  //   ImGui::Text(
  //     "Resolution: %dx%d",
  //     mod->m_encoderWidth.load(),
  //     mod->m_encoderHeight.load());
  //   ImGui::Text(
  //     "Captured: %llu   Encoded: %llu   Dropped: %llu",
  //     static_cast<u64>(mod->m_capturedFrames.load()),
  //     static_cast<u64>(mod->m_encodedFrames.load()),
  //     static_cast<u64>(mod->m_droppedFrames.load()));
  //   ImGui::Text("Queue: %d / %d", queued, mod->m_queueLimit.load());
  //   ImGui::Text(
  //     "Audio: %s   Dropped blocks: %llu",
  //     mod->m_audioEnabled.load() ? "on" : "off",
  //     static_cast<u64>(mod->m_audioDroppedBlocks.load()));
  //   ImGui::Text(
  //     "Elapsed: %02lld:%02lld",
  //     static_cast<i64>(seconds / 60),
  //     static_cast<i64>(seconds % 60));
  // } else {
  //   ImGui::TextUnformatted("State: idle");
  // }

  // std::string status = mod->GetStatus();
  // ImGui::TextWrapped("%s", status.c_str());

  bool coreDisabled = mod->IsCoreDisabled();
  ImGui::BeginDisabled(coreDisabled);
  if (ImGui::Button(
    mod->m_capturing ? T_ID("mod_record_stop") : T_ID("mod_record_start"),
    ImVec2(220.0f, 0.0f)
  ))
    mod->ToggleCapture();

  ImGui::EndDisabled();
}

void LightFlowUi::m_DrawSettings(LightFlowMod *mod) {
  TgcString codec = mod->m_settings.codec;
  TgcString language = mod->m_settings.language;

  Settings local = mod->m_settings;

  i32 codecIndex = 0;
  for (int i = 0; i < IM_ARRAYSIZE(kCodecs); ++i) {
    if (codec == kCodecs[i]) {
      codecIndex = i;
      break;
    }
  }

  i32 languageIdx = 0;
  for (int i = 0; i < IM_ARRAYSIZE(kLanguageKeys); ++i) {
    if (language == kLanguageKeys[i]) {
      languageIdx = i;
      break;
    }
  }

  ImGui::SeparatorText(T("mod_settings_video"));

  if (Ui::BeginSettingSection("##VideoSettings")) {
    if (Ui::NextSettingItem<ImGui::SimpleCombo>("mod_settings_video_codec", &codecIndex, kCodecs, IM_ARRAYSIZE(kCodecs))) {
      local.codec = kCodecs[codecIndex];
    }

    Ui::NextSettingItem<ImGui::InputInt>("mod_settings_video_bitrate", &local.bitrateKbps);
    Ui::NextSettingItem<ImGui::InputInt>("mod_settings_video_fps", &local.targetFps);
    Ui::NextSettingItemTooltip<ImGui::SliderInt>("mod_settings_video_queue", "mod_settings_tooltip_video_queue", &local.queueSize, 1, 16);
    Ui::NextSettingItemTooltip<ImGui::Checkbox>("mod_settings_video_swaprb", "mod_settings_tooltip_video_swaprb", &local.swapRedBlue);

    Ui::EndSettingSection();
  }

  ImGui::SeparatorText(T("mod_settings_audio"));

  if (Ui::BeginSettingSection("##AudioSettings")) {
    Ui::NextSettingItem<ImGui::Checkbox>("mod_settings_audio_enable", &local.audioEnabled);
    Ui::NextSettingItemTooltip<ImGui::Checkbox>("mod_settings_audio_normalize", "mod_settings_tooltip_audio_normalize", &local.normalizeAudio);
    Ui::NextSettingItem<ImGui::InputInt>("mod_settings_audio_bitrate", &local.audioBitrateKbps);

    Ui::EndSettingSection();
  }

  ImGui::SeparatorText(T("mod_settings_overlay"));

  if (Ui::BeginSettingSection("##OverlaySettings")) {
    if (Ui::NextSettingItem<ImGui::SimpleCombo>("mod_settings_overlay_language", &languageIdx, kLanguages, IM_ARRAYSIZE(kLanguages))) {
      mod->m_settings.language = kLanguageKeys[languageIdx];
      I18N::SetLocale(kLanguageKeys[languageIdx]);
      mod->MarkSettingsDirty();
    }

    Ui::NextSettingItemTooltip<ImGui::Checkbox>("mod_settings_overlay_enable", "mod_settings_tooltip_overlay_enable", &local.showOverlay);

    Ui::EndSettingSection();
  }

  // ImGui::TextDisabled(
  //   "Records this game process only (WASAPI process loopback, "
  //   "Windows 10 2004+).");
  // ImGui::TextDisabled(
  //   "Normalize volume compensates the Volume Mixer level to preserve "
  //   "the game's original loudness.");
}

void LightFlowUi::m_DrawAbouts(
  LightFlowMod *
) {
  // <br>
  ImGui::NewLine();

  ImGui::PushStyleColor(ImGuiCol_Text, (ImVec4)ImColor(255, 247, 218));
  // font-size: 1.5em
  ImGui::PushFont(nullptr, ImGui::GetStyle().FontSizeBase * 1.5f);

  // align: center
  cstring title = I18N::GetString("mod_abouts_name");
  ImGui::SameLine((ImGui::GetWindowSize().x - ImGui::CalcTextSize(title).x) * 0.5f); 
  ImGui::Text(title);

  ImGui::PopStyleColor();
  ImGui::PopFont();

  ImGui::Separator();

  ImGui::TextWrapped(I18N::GetString("mod_abouts_description"));

  ImGui::TextLinkOpenURL(
    I18N::GetString("mod_abouts_github_repo"),
    "https://www.github.com/that-sky-project/light-flow");
  ImGui::SameLine();
  ImGui::TextLinkOpenURL(
    I18N::GetString("mod_abouts_bug_report"),
    "https://www.github.com/that-sky-project/light-flow/issues");
}

void LightFlowUi::m_BrowseOutput(LightFlowMod *mod) {
  wchar_t file[1024] = {0};
  std::string current(m_outputBuffer);

  if (current.find("://") == std::string::npos && !current.empty()) {
    std::wstring wide = utf8towcs(current);
    wcsncpy_s(file, wide.c_str(), _TRUNCATE);
  } else {
    wcscpy_s(file, L"light-flow.mp4");
  }

  OPENFILENAMEW dialog = {0};
  dialog.lStructSize = sizeof(dialog);
  dialog.lpstrFile = file;
  dialog.nMaxFile = static_cast<DWORD>(countof(file));
  dialog.lpstrFilter =
    L"MP4 Video (*.mp4)\0*.mp4\0Matroska Video (*.mkv)\0*.mkv\0"
    L"All Files (*.*)\0*.*\0";
  dialog.lpstrDefExt = L"mp4";
  dialog.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST;

  FsUtils::EnsureDirectory(mod->m_capturesFolder);
  dialog.lpstrInitialDir = mod->m_capturesFolder.c_str();

  if (!GetSaveFileNameW(&dialog))
    return;

  std::string output = wcstoutf8(file);
  snprintf(m_outputBuffer, sizeof(m_outputBuffer), "%s", output.c_str());

  mod->m_settings.output = output;
  mod->MarkSettingsDirty();
}

void LightFlowUi::m_OpenCapturesFolder(LightFlowMod *mod) {
  FsUtils::EnsureDirectory(mod->m_capturesFolder);
  ShellExecuteW(
    nullptr,
    L"open",
    mod->m_capturesFolder.c_str(),
    nullptr,
    nullptr,
    SW_SHOWNORMAL);
}
