#include "utils/loaderUtils.hpp"
#include "record/modSettings.hpp"

// ---------------------------------------------------------------------------
// [SECTION] Settings
// ---------------------------------------------------------------------------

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
}
