#include <algorithm>
#include <cstdio>

#include <Windows.h>
#include <shobjidl.h>
#include <shellapi.h>
#include <imgui.h>
#include <implot.h>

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
  m_SyncBuffer(mod->m_settings);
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

void LightFlowUi::m_DrawOverlay(
  LightFlowMod *mod
) {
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

void LightFlowUi::m_DrawPanel(
  LightFlowMod *mod
) {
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

void LightFlowUi::m_DrawRecoringTab(
  LightFlowMod *mod
) {
  ImGui::TextDisabled("Game profile: %s", GetGameProfileName(mod->m_profile));
  ImGui::Separator();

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

void LightFlowUi::m_DrawSettings(
  LightFlowMod *mod
) {
  ImGuiStyle &style = ImGui::GetStyle(); 
  LightFlowSettings local = mod->m_settings;
  LightFlowSettings &settings = mod->m_settings;

  i32 codecIdx = 0;
  for (int i = 0; i < IM_ARRAYSIZE(LightFlowMod::kCodecs); ++i) {
    if (local.codec == LightFlowMod::kCodecs[i]) {
      codecIdx = i;
      break;
    }
  }

  i32 languageIdx = 0;
  for (int i = 0; i < IM_ARRAYSIZE(LightFlowMod::kLanguageKeys); ++i) {
    if (local.language == LightFlowMod::kLanguageKeys[i]) {
      languageIdx = i;
      break;
    }
  }

  ImGui::SeparatorText(T("mod_settings_output"));
  if (Ui::BeginSettingSection("##OutputSettings")) {
    Ui::NextSettingItem("mod_settings_output_mode");

    f32 width = ImGui::CalcItemWidth();
    // [As file] [As stream]
    ImGui::RadioButton(T_ID("mod_settings_output_mode_file"), &local.outputMode, kOutputMode_File);
    ImGui::SameLine(width / 2.0f);
    ImGui::RadioButton(T_ID("mod_settings_output_mode_stream"), &local.outputMode, kOutputMode_Stream);

    // Sync output target from saved settings when mode changed.
    if (local.outputMode != settings.outputMode)
      m_SyncBuffer(local);

    Ui::NextSettingItem("mod_settings_output_folder");

    if (local.outputMode == kOutputMode_File) {
      // [E:\] [...]
      f32 width = ImGui::CalcTextSize(T("mod_settings_output_browse")).x
        + style.ItemInnerSpacing.x + style.FramePadding.x * 2;

      // Left margin = width of folder picker button.
      ImGui::SetNextItemWidth(std::max(1.0f, ImGui::CalcItemWidth() - width));
      ImGui::InputText("##output", m_outputBuffer, sizeof(m_outputBuffer));
      if (ImGui::IsItemEdited())
        local.outputFolder = m_outputBuffer;

      // Folder picker button.
      ImGui::SameLine(0, style.ItemInnerSpacing.x);
      if (ImGui::Button(T_ID("mod_settings_output_browse"))) {
        TgcString picked = m_BrowseOutput(mod);
        if (!picked.empty()) {
          local.outputFolder = picked;
          snprintf(m_outputBuffer, sizeof(m_outputBuffer), "%s", picked.c_str());
        }
      }
    } else if (local.outputMode == kOutputMode_Stream) {
      // [rtmp://]
      ImGui::InputText("##output", m_outputBuffer, sizeof(m_outputBuffer));
      if (ImGui::IsItemEdited())
        local.outputStream = m_outputBuffer;
    }

    Ui::EndSettingSection();
  }

  ImGui::SeparatorText(T("mod_settings_video"));
  if (Ui::BeginSettingSection("##VideoSettings")) {
    if (Ui::NextSettingItem<ImGui::SimpleCombo>("mod_settings_video_codec", &codecIdx, LightFlowMod::kCodecs, IM_ARRAYSIZE(LightFlowMod::kCodecs)))
      local.codec = LightFlowMod::kCodecs[codecIdx];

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
    if (Ui::NextSettingItem<ImGui::SimpleCombo>("mod_settings_overlay_language", &languageIdx, kLanguages, IM_ARRAYSIZE(kLanguages)))
      local.language = LightFlowMod::kLanguageKeys[languageIdx];

    Ui::NextSettingItemTooltip<ImGui::Checkbox>("mod_settings_overlay_enable", "mod_settings_tooltip_overlay_enable", &local.showOverlay);

    Ui::EndSettingSection();
  }

  if (local == settings)
    return;

  I18N::SetLocale(local.language.c_str());
  settings = local;
  mod->MarkSettingsDirty();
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
  cstring title = T("mod_abouts_name");
  ImGui::SameLine((ImGui::GetWindowSize().x - ImGui::CalcTextSize(title).x) * 0.5f); 
  ImGui::Text(title);

  ImGui::PopStyleColor();
  ImGui::PopFont();

  ImGui::Separator();

  ImGui::TextWrapped(T("mod_abouts_description"));

  ImGui::TextLinkOpenURL(
    T("mod_abouts_github_repo"),
    "https://www.github.com/that-sky-project/light-flow");
  ImGui::SameLine();
  ImGui::TextLinkOpenURL(
    T("mod_abouts_bug_report"),
    "https://www.github.com/that-sky-project/light-flow/issues");
}

TgcString LightFlowUi::m_BrowseOutput(
  LightFlowMod *mod
) {
  TgcWString result;
  IFileOpenDialog *dialog = nullptr;

  HRESULT hr = CoCreateInstance(
    CLSID_FileOpenDialog,
    nullptr,
    CLSCTX_INPROC_SERVER,
    IID_PPV_ARGS(&dialog)
  );
  if (FAILED(hr))
    return "";

  DWORD options = 0;
  if (SUCCEEDED(dialog->GetOptions(&options)))
    dialog->SetOptions(options | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST);

  dialog->SetTitle(L"");

  hr = dialog->Show(mod->m_hWnd);
  if (SUCCEEDED(hr)) {
    IShellItem *item = nullptr;
    if (SUCCEEDED(dialog->GetResult(&item))) {
      PWSTR path = nullptr;
      if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &path))) {
        result = path;
        CoTaskMemFree(path);
      }
      item->Release();
    }
  }
  dialog->Release();

  return wcstoutf8(result);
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

void LightFlowUi::m_SyncBuffer(
  const LightFlowSettings &src
) {
  snprintf(
    m_outputBuffer, sizeof(m_outputBuffer),
    "%s",
    src.outputMode == kOutputMode_Stream
      ? src.outputStream.c_str()
      : src.outputFolder.c_str()
  );
}
