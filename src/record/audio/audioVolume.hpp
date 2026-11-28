#ifndef __RECORD_AUDIOVOLUME_HPP__
#define __RECORD_AUDIOVOLUME_HPP__

#include <memory>

#include "utils/types.hpp"

// ----------------------------------------------------------------------------
// [SECTION] AudioVolume
// ----------------------------------------------------------------------------

// Reads the Windows Volume Mixer level of this process's audio session on a
// render endpoint. Process loopback applies the session volume to the captured
// audio, so the capture can be scaled back to the game's original level.
//
// COM must be initialized as MTA on the calling thread. The class is designed
// to be owned and polled by the audio capture thread.
class AudioVolume {
public:
  AudioVolume();
  ~AudioVolume();

  AudioVolume(const AudioVolume &) = delete;
  AudioVolume &operator=(const AudioVolume &) = delete;

  // Looks the session up if it is not known yet, then refreshes the cached
  // levels. Safe to call periodically; failures leave the cached values as
  // they were.
  void Refresh();

  bool HasSession() const;
  bool IsMuted() const;

  // Session level in [0, 1]; 1.0 when no session is known.
  float SessionVolume() const;

  // Endpoint master level in [0, 1]; 1.0 when it could not be read. Kept for
  // diagnostics: process loopback capture is taken before the endpoint master
  // volume, so it is not used for compensation.
  float MasterVolume() const;

private:
  struct Impl;

  std::unique_ptr<Impl> m_impl;
};

#endif
