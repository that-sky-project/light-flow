#ifndef __RECORD_MODSETTINGS_HPP__
#define __RECORD_MODSETTINGS_HPP__

#include "utils/types.hpp"

// ----------------------------------------------------------------------------
// [SECTION] Settings
// ----------------------------------------------------------------------------

enum OutputMode: i32 {
  kOutputMode_File = 0,
  kOutputMode_Stream
};

struct LightFlowSettings {
  void Load();
  void Validate();
  void Save() const;

  bool operator==(const LightFlowSettings &rhs) const;

  i32 outputMode = kOutputMode_File;
  TgcString outputFolder = "";
  TgcString outputStream = "";

  TgcString codec = "libx264";
  i32 bitrateKbps = 12000;
  i32 targetFps = 30;
  i32 queueSize = 4;
  bool swapRedBlue = false;

  bool audioEnabled = true;
  i32 audioBitrateKbps = 128;
  bool normalizeAudio = true;

  TgcString language = "en_US";
  bool showOverlay = true;
};

#endif
