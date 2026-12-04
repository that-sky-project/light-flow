#include <algorithm>
#include <cstdio>

#include <Windows.h>
#include <commdlg.h>
#include <shellapi.h>
#include <imgui.h>

#include "record/modui.hpp"
#include "utils/fsUtils.hpp"
#include "utils/utf8Utils.hpp"

// ---------------------------------------------------------------------------
// [SECTION] ImGui Helper
// ---------------------------------------------------------------------------

namespace ImGui {

bool BeginLightFlowSettingSection(
  cstring label,
  f32 lebelWidth = 160.0f
) {
  bool s = ImGui::BeginTable(label, 2, ImGuiTableFlags_BordersInnerV);
  if (!s) return false;
  ImGui::TableSetupColumn("Label", ImGuiTableColumnFlags_WidthFixed, lebelWidth);
  ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch);
}

void EndLightFlowSettingSection() {
  ImGui::EndTable();
}

#define LightFlowSettingItem(_Widget, _Label, ...) (\
  ImGui::TableNextRow(),\
  ImGui::TableNextColumn(),\
  ImGui::AlignTextToFramePadding(),\
  ImGui::TextUnformatted(_Label),\
  ImGui::TableNextColumn(),\
  ImGui::SetNextItemWidth(-FLT_MIN),\
  _Widget("##" _Label, ## __VA_ARGS__)\
)

}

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
  if (!mod->m_capturing || !mod->m_showOverlay)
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

  if (ImGui::Begin("Light Flow", &open)) {
    if (ImGui::BeginTabBar("##nav")) {
      if (ImGui::BeginTabItem("Recording")) {
        m_DrawRecoringTab(mod);
        ImGui::EndTabItem();
      }
      if (ImGui::BeginTabItem("Settings & Abouts")) {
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
  if (ImGui::Button("Browse..."))
    m_BrowseOutput(mod);
  ImGui::SameLine();
  if (ImGui::Button("Folder"))
    m_OpenCapturesFolder(mod);

  ImGui::TextDisabled(
    "Empty = <mod folder>\\captures\\light-flow-<time>.mp4. "
    "rtmp://, srt://, udp:// URLs are written directly.");

  ImGui::Spacing();

  if (mod->m_capturing) {
    i64 seconds = std::chrono::duration_cast<std::chrono::seconds>(
      std::chrono::steady_clock::now() - mod->m_startTime).count();

    int queued = 0;
    {
      std::lock_guard<std::mutex> lock(mod->m_queueMutex);
      queued = static_cast<int>(mod->m_queue.size());
    }

    ImGui::Text(
      "State: recording%s",
      mod->m_failed.load() ? " (error)" : "");
    ImGui::Text(
      "Resolution: %dx%d",
      mod->m_encoderWidth.load(),
      mod->m_encoderHeight.load());
    ImGui::Text(
      "Captured: %llu   Encoded: %llu   Dropped: %llu",
      static_cast<unsigned long long>(mod->m_capturedFrames.load()),
      static_cast<unsigned long long>(mod->m_encodedFrames.load()),
      static_cast<unsigned long long>(mod->m_droppedFrames.load()));
    ImGui::Text("Queue: %d / %d", queued, mod->m_queueLimit.load());
    ImGui::Text(
      "Audio: %s   Dropped blocks: %llu",
      mod->m_audioEnabled.load() ? "on" : "off",
      static_cast<unsigned long long>(mod->m_audioDroppedBlocks.load()));
    ImGui::Text(
      "Elapsed: %02lld:%02lld",
      static_cast<long long>(seconds / 60),
      static_cast<long long>(seconds % 60));
  } else {
    ImGui::TextUnformatted("State: idle");
  }

  std::string status = mod->GetStatus();
  ImGui::TextWrapped("%s", status.c_str());

  bool coreDisabled = mod->IsCoreDisabled();
  ImGui::BeginDisabled(coreDisabled);
  if (ImGui::Button(
    mod->m_capturing ? "Stop recording" : "Start recording",
    ImVec2(220.0f, 0.0f)
  ))
    mod->ToggleCapture();

  ImGui::EndDisabled();
}

void LightFlowUi::m_DrawSettings(LightFlowMod *mod) {
  ImGui::SeparatorText("Video");

  std::string codec;
  i32 bitrate = 12000;
  i32 fps = 30;
  i32 queueSize = 4;
  {
    codec = mod->m_settings.codec;
    bitrate = mod->m_settings.bitrateKbps;
    fps = mod->m_settings.targetFps;
    queueSize = mod->m_settings.queueSize;
  }

  int codecIndex = 0;
  for (int i = 0; i < IM_ARRAYSIZE(kCodecs); ++i) {
    if (codec == kCodecs[i]) {
      codecIndex = i;
      break;
    }
  }

  if (ImGui::BeginLightFlowSettingSection("##VideoSettings")) {
    if (LightFlowSettingItem(ImGui::Combo, "Codec", &codecIndex, kCodecs, IM_ARRAYSIZE(kCodecs))) {
      mod->m_settings.codec = kCodecs[codecIndex];
      mod->MarkSettingsDirty();
    }

    if (LightFlowSettingItem(ImGui::InputInt, "Video bitrate (kbps)", &bitrate)) {
      bitrate = std::max(100, bitrate);
      mod->m_settings.bitrateKbps = bitrate;
      mod->MarkSettingsDirty();
    }

    if (LightFlowSettingItem(ImGui::InputInt, "Target FPS", &fps)) {
      fps = std::min(240, std::max(0, fps));
      mod->m_targetFps = fps;
      mod->m_settings.targetFps = fps;
      mod->MarkSettingsDirty();
    }

    if (LightFlowSettingItem(ImGui::SliderInt, "Encoder queue", &queueSize, 1, 16)) {
      queueSize = std::min(16, std::max(1, queueSize));
      mod->m_queueLimit = queueSize;
      mod->m_settings.queueSize = queueSize;
      mod->MarkSettingsDirty();
    }

    bool swapRedBlue = mod->m_swapRedBlue;
    if (LightFlowSettingItem(ImGui::Checkbox, "Swap R&B", &swapRedBlue)) {
      mod->m_swapRedBlue = swapRedBlue;
      mod->m_settings.swapRedBlue = swapRedBlue;
      mod->MarkSettingsDirty();
    }

    ImGui::EndLightFlowSettingSection();
  }

  ImGui::SeparatorText("Audio");

  if (ImGui::BeginLightFlowSettingSection("##AudioSettings")) {
    bool audioEnabled = mod->m_settings.audioEnabled;
    if (LightFlowSettingItem(ImGui::Checkbox, "Record audio", &audioEnabled)) {
      mod->m_settings.audioEnabled = audioEnabled;
      mod->MarkSettingsDirty();
    }

    bool normalizeAudio = mod->m_settings.normalizeAudio;
    if (LightFlowSettingItem(ImGui::Checkbox, "Normalize volume", &normalizeAudio)) {
      mod->m_settings.normalizeAudio = normalizeAudio;
      mod->MarkSettingsDirty();
    }

    i32 audioBitrate = mod->m_settings.audioBitrateKbps;
    if (LightFlowSettingItem(ImGui::InputInt, "Audio bitrate (kbps)", &audioBitrate)) {
      audioBitrate = std::min(512, std::max(16, audioBitrate));
      mod->m_settings.audioBitrateKbps = audioBitrate;
      mod->MarkSettingsDirty();
    }

    ImGui::EndLightFlowSettingSection();
  }

  ImGui::SeparatorText("Misc");

  if (ImGui::BeginLightFlowSettingSection("##AudioSettings")) {

    bool showOverlay = mod->m_showOverlay;
    if (LightFlowSettingItem(ImGui::Checkbox, "Show overlay", &showOverlay)) {
      mod->m_showOverlay = showOverlay;
      mod->m_settings.showOverlay = showOverlay;
      mod->MarkSettingsDirty();
    }
    ImGui::EndLightFlowSettingSection();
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
  ImGui::SameLine((ImGui::GetWindowSize().x - ImGui::CalcTextSize("Light Flow").x) * 0.5f); 
  ImGui::Text("Light Flow");

  ImGui::PopStyleColor();
  ImGui::PopFont();

  ImGui::TextWrapped("High quality in-game recording mod for Sky:CotL.");

  ImGui::TextLinkOpenURL(
    "<GitHub Repo>",
    "https://www.github.com/that-sky-project/light-flow");
  ImGui::SameLine();
  ImGui::TextLinkOpenURL(
    "<Bug Report>",
    "https://www.github.com/that-sky-project/light-flow/issues");
}

void LightFlowUi::m_BrowseOutput(LightFlowMod *mod) {
  wchar_t file[1024] = {0};
  std::string current(m_outputBuffer);

  if (current.find("://") == std::string::npos && !current.empty()) {
    std::wstring wide = Utf8Utils::ToWide(current);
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

  std::string output = Utf8Utils::ToUtf8(file);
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
