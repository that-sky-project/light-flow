#include <utility>
#include "utils/logger.hpp"
#include "utils/loaderUtils.hpp"
#include "record/modSettings.hpp"

// ---------------------------------------------------------------------------
// [SECTION] Settings
// ---------------------------------------------------------------------------

void Settings::Validate() {
  bitrateKbps = std::max(100, bitrateKbps);
  targetFps = std::min(240, std::max(0, targetFps));
  queueSize = std::min(16, std::max(1, queueSize));
  audioBitrateKbps = std::min(512, std::max(16, audioBitrateKbps));
}

void Settings::Load() {
  HTModLoader::LoadSetting("language", &language);
  HTModLoader::LoadSetting("output", &output);
  HTModLoader::LoadSetting("codec", &codec);
  HTModLoader::LoadSetting("bitrate_kbps", &bitrateKbps);
  HTModLoader::LoadSetting("target_fps", &targetFps);
  HTModLoader::LoadSetting("queue_size", &queueSize);
  HTModLoader::LoadSetting("show_overlay", &showOverlay);
  HTModLoader::LoadSetting("swap_red_blue", &swapRedBlue);
  HTModLoader::LoadSetting("audio_enabled", &audioEnabled);
  HTModLoader::LoadSetting("audio_bitrate_kbps", &audioBitrateKbps);
  HTModLoader::LoadSetting("normalize_audio", &normalizeAudio);
  Validate();

  LOG("Settings loaded.");
}

void Settings::Save() const {
  HTModLoader::SaveSetting("language", language);
  HTModLoader::SaveSetting("output", output);
  HTModLoader::SaveSetting("codec", codec);
  HTModLoader::SaveSetting("bitrate_kbps", bitrateKbps);
  HTModLoader::SaveSetting("target_fps", targetFps);
  HTModLoader::SaveSetting("queue_size", queueSize);
  HTModLoader::SaveSetting("show_overlay", showOverlay);
  HTModLoader::SaveSetting("swap_red_blue", swapRedBlue);
  HTModLoader::SaveSetting("audio_enabled", audioEnabled);
  HTModLoader::SaveSetting("audio_bitrate_kbps", audioBitrateKbps);
  HTModLoader::SaveSetting("normalize_audio", normalizeAudio);

  LOG("Settings saved.");
}

bool Settings::operator==(const Settings &rhs) const {
  return rhs.language == language
    && rhs.output == output
    && rhs.codec == codec
    && rhs.bitrateKbps == bitrateKbps
    && rhs.targetFps == targetFps
    && rhs.queueSize == queueSize
    && rhs.showOverlay == showOverlay
    && rhs.swapRedBlue == swapRedBlue
    && rhs.audioEnabled == audioEnabled
    && rhs.audioBitrateKbps == audioBitrateKbps
    && rhs.normalizeAudio == normalizeAudio;
}

