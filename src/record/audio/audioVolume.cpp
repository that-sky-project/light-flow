#include "record/audio/audioVolume.hpp"

#include <algorithm>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <Windows.h>
#include <audiopolicy.h>
#include <endpointvolume.h>
#include <mmdeviceapi.h>

namespace {

// A newly started audio session may appear a moment after capture starts.
constexpr ULONGLONG kLookupRetryMs = 500;

template<typename T>
void SafeRelease(T **object) {
  if (*object) {
    (*object)->Release();
    *object = nullptr;
  }
}

} // namespace

// ----------------------------------------------------------------------------
// [SECTION] Impl
// ----------------------------------------------------------------------------

struct AudioVolume::Impl {
  IMMDeviceEnumerator *enumerator = nullptr;
  ISimpleAudioVolume *sessionVolume = nullptr;
  IAudioEndpointVolume *endpointVolume = nullptr;

  float sessionLevel = 1.0f;
  float masterLevel = 1.0f;
  bool hasSession = false;
  bool muted = false;
  ULONGLONG nextLookupTick = 0;

  DWORD processId = GetCurrentProcessId();

  void ReleaseSession() {
    SafeRelease(&endpointVolume);
    SafeRelease(&sessionVolume);
    hasSession = false;
    muted = false;
    sessionLevel = 1.0f;
  }

  void RefreshMaster() {
    if (!endpointVolume)
      return;

    float level = 1.0f;
    if (SUCCEEDED(endpointVolume->GetMasterVolumeLevelScalar(&level)))
      masterLevel = std::max(0.0f, std::min(1.0f, level));
  }

  bool TryDevice(IMMDevice *device) {
    IAudioSessionManager2 *manager = nullptr;
    HRESULT hr = device->Activate(
      __uuidof(IAudioSessionManager2),
      CLSCTX_ALL,
      nullptr,
      reinterpret_cast<void **>(&manager));
    if (FAILED(hr) || !manager)
      return false;

    IAudioSessionEnumerator *sessions = nullptr;
    bool found = false;

    if (SUCCEEDED(manager->GetSessionEnumerator(&sessions)) && sessions) {
      int count = 0;
      sessions->GetCount(&count);

      for (int i = 0; i < count && !found; ++i) {
        IAudioSessionControl *control = nullptr;
        if (FAILED(sessions->GetSession(i, &control)) || !control)
          continue;

        IAudioSessionControl2 *control2 = nullptr;
        control->QueryInterface(
          __uuidof(IAudioSessionControl2),
          reinterpret_cast<void **>(&control2));
        control->Release();

        if (!control2)
          continue;

        DWORD pid = 0;
        if (SUCCEEDED(control2->GetProcessId(&pid)) && pid == processId) {
          ISimpleAudioVolume *volume = nullptr;
          if (SUCCEEDED(control2->QueryInterface(
                __uuidof(ISimpleAudioVolume),
                reinterpret_cast<void **>(&volume))) &&
              volume) {
            sessionVolume = volume;
            hasSession = true;
            found = true;
          }
        }

        control2->Release();
      }
    }

    SafeRelease(&sessions);
    SafeRelease(&manager);

    if (!found)
      return false;

    IAudioEndpointVolume *endpoint = nullptr;
    hr = device->Activate(
      __uuidof(IAudioEndpointVolume),
      CLSCTX_ALL,
      nullptr,
      reinterpret_cast<void **>(&endpoint));
    if (SUCCEEDED(hr) && endpoint)
      endpointVolume = endpoint;

    float level = 1.0f;
    if (sessionVolume && SUCCEEDED(sessionVolume->GetMasterVolume(&level)))
      sessionLevel = std::max(0.0f, level);

    BOOL mute = FALSE;
    if (sessionVolume && SUCCEEDED(sessionVolume->GetMute(&mute)))
      muted = mute != FALSE;

    RefreshMaster();
    return true;
  }

  void LookupSession() {
    ULONGLONG now = GetTickCount64();
    if (now < nextLookupTick)
      return;
    nextLookupTick = now + kLookupRetryMs;

    if (!enumerator) {
      HRESULT hr = CoCreateInstance(
        __uuidof(MMDeviceEnumerator),
        nullptr,
        CLSCTX_ALL,
        __uuidof(IMMDeviceEnumerator),
        reinterpret_cast<void **>(&enumerator));
      if (FAILED(hr) || !enumerator) {
        enumerator = nullptr;
        return;
      }
    }

    IMMDevice *device = nullptr;
    if (SUCCEEDED(enumerator->GetDefaultAudioEndpoint(
          eRender, eConsole, &device)) &&
        device) {
      bool found = TryDevice(device);
      SafeRelease(&device);
      if (found)
        return;
    }

    // The game may render to a device that is not the default one.
    IMMDeviceCollection *collection = nullptr;
    if (FAILED(enumerator->EnumAudioEndpoints(
          eRender, DEVICE_STATE_ACTIVE, &collection)) ||
        !collection)
      return;

    UINT count = 0;
    collection->GetCount(&count);

    for (UINT i = 0; i < count; ++i) {
      IMMDevice *candidate = nullptr;
      if (FAILED(collection->Item(i, &candidate)) || !candidate)
        continue;

      bool found = TryDevice(candidate);
      SafeRelease(&candidate);

      if (found)
        break;
    }

    SafeRelease(&collection);
  }
};

// ----------------------------------------------------------------------------
// [SECTION] AudioVolume
// ----------------------------------------------------------------------------

AudioVolume::AudioVolume()
  : m_impl(new Impl()) {
}

AudioVolume::~AudioVolume() {
  Impl &impl = *m_impl;
  impl.ReleaseSession();
  SafeRelease(&impl.enumerator);
}

void AudioVolume::Refresh() {
  Impl &impl = *m_impl;

  if (!impl.hasSession) {
    impl.LookupSession();
    return;
  }

  float level = 1.0f;
  if (FAILED(impl.sessionVolume->GetMasterVolume(&level))) {
    // The session was destroyed (or moved to another device); find it again.
    impl.ReleaseSession();
    impl.nextLookupTick = 0;
    impl.LookupSession();
    return;
  }

  impl.sessionLevel = std::max(0.0f, level);

  BOOL mute = FALSE;
  if (SUCCEEDED(impl.sessionVolume->GetMute(&mute)))
    impl.muted = mute != FALSE;

  impl.RefreshMaster();
}

bool AudioVolume::HasSession() const {
  return m_impl->hasSession;
}

bool AudioVolume::IsMuted() const {
  return m_impl->muted;
}

float AudioVolume::SessionVolume() const {
  return m_impl->hasSession ? m_impl->sessionLevel : 1.0f;
}

float AudioVolume::MasterVolume() const {
  return m_impl->masterLevel;
}
