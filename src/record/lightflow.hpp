#ifndef __RECORD_LIGHTFLOW_HPP__
#define __RECORD_LIGHTFLOW_HPP__

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include <Windows.h>
#include <htmodloader/htmodloader.h>

#include "utils/types.hpp"
#include "skylink/skyCompositor.hpp"
#include "record/modSettings.hpp"
#include "modui/modui.hpp"
#include "record/audio/audioCapturer.hpp"
#include "record/video/frameGrabber.hpp"

// The two Sky releases supported by this mod. The value comes from
// HTGetGameStatus().edition (see mod.cpp).
enum GameProfile: u08 {
  kGameProfile_NetEase = 0,
  kGameProfile_Tgc = 1,
};

inline cstring GetGameProfileName(GameProfile profile) {
  return profile == kGameProfile_NetEase ? "netease" : "tgc";
}

inline const CompositorLayout &GetCompositorLayout(GameProfile profile) {
  return profile == kGameProfile_NetEase
    ? kCompositorLayoutNetease
    : kCompositorLayoutTgc;
}

// ----------------------------------------------------------------------------
// [SECTION] LightFlowMod
// ----------------------------------------------------------------------------

// Core object of the mod.
class LightFlowMod {
private:
  friend class LightFlowUi;

  struct QueuedFrame {
    std::vector<u08> pixels;
    i32 width = 0;
    i32 height = 0;
    SourcePixelFormat format = kSourcePixelFormat_Unknown;
    i64 ptsMs = 0;
  };

  // One block of interleaved 16-bit PCM from the process-loopback client.
  // `ptsMs` uses the same clock as QueuedFrame::ptsMs.
  struct QueuedAudio {
    std::vector<i16> samples;
    i32 frames = 0;
    i64 ptsMs = 0;
  };

  // What the render thread asks the grab worker to read. Only one request is
  // kept. If the worker is still busy, the newer frame replaces the stale one
  // (an old frame index may point at a texture slot the game is about to
  // reuse).
  struct GrabRequest {
    u32 frameIndex = 0;
    i64 ptsMs = 0;
    bool swapRedBlue = false;
  };

public:
  static constexpr cstring kLanguageKeys[] = {
    "en_US",
    "zh_CN"
  };

  static constexpr cstring kCodecs[] = {
    "libx264",
    "h264_mf",
    "libopenh264",
    "mpeg4",
    "h264_nvenc",
    "hevc_nvenc"
  };

public:
  LightFlowMod() = default;
  ~LightFlowMod();

  LightFlowMod(const LightFlowMod &) = delete;
  LightFlowMod(LightFlowMod &&) = delete;
  LightFlowMod &operator=(const LightFlowMod &) = delete;

  // Lifecycle.
  bool Initialize(HMODULE module, HWND wnd, GameProfile profile);
  void Terminate();

  // Called from HTModRenderGui().
  void Update();
  void BuildScene();

  // Called by the Compositor::Render hook.
  void OnCompositorPreRender(Compositor *compositor);
  void OnCompositorRender(Compositor *compositor, bool movieMode);

  // Called by the FindRenderTarget() hook once it has resolved "rtScreenshot".
  void OnRenderTargetsFound(const RenderOutline *barn, const RenderTarget *targets);

  // Hotkey handlers.
  void ToggleMenu();
  void RequestToggleCapture();
  void OnDisable();

  // Returns true when requests the game to turn on rtScreenshot.
  bool ShouldForceMovie() const;

  // Status.
  bool IsMenuOpen() const;
  inline bool IsInitialized() const { return m_initialized; }
  inline bool IsCapturing() const { return m_capturing; }
  inline bool IsCoreDisabled() const { return m_coreDisabled; }

  TgcString GetStatusString() const;
  // TgcString GetAvailCodecs() const; 
  inline GameProfile GetProfile() const { return m_profile; }
  inline LightFlowSettings &GetSettings() { return m_settings; }

  // Mark the settings for automatic persistence. The UI calls this after every
  // change; Update() flushes them once the user stops editing.
  void MarkSettingsDirty();

private:
  void m_StartCapture();
  void m_StopCapture(bool join);
  void m_ToggleCapture();

  void m_RequestGrab(u32 frameIndex, i64 ptsMs, bool swapRedBlue);
  void m_GrabberLoop();
  void m_GrabFrame(const GrabRequest &request);

  void m_StartAudioSession();
  void m_OnAudioSamples(const i16 *samples, i32 frames, i64 ptsMs);
  void m_OnAudioWorkerExit();

  void m_WorkerLoop();
  void m_ReapWorker();

  void m_DisableCore(cstring reason);

  TgcString m_ResolveOutputPath(TgcString &error);
  void m_SetStatusString(const char *format, ...);

private:
  bool m_initialized = false;
  HMODULE m_module = nullptr;
  HWND m_hWnd = nullptr;
  GameProfile m_profile = kGameProfile_Tgc;
  const CompositorLayout *m_compositorLayout = &kCompositorLayoutTgc;

  std::wstring m_modFolder;
  std::wstring m_capturesFolder;

  LightFlowSettings m_settings;

  LightFlowUi *m_lightFlowUi = nullptr;

  FrameGrabber m_grabber;
  bool m_capturing = false;
  std::atomic<i32> m_queueLimit{4};
  bool m_screenshotPendingThisFrame = false;
  u32 m_frameIndex = 0;

  // Capture session. Three helper threads run beside the game thread: the grab
  // worker, the audio capture worker and the encoder worker. Everything they
  // share is atomic or guarded by m_queueMutex / m_grabMutex.
  std::atomic<std::thread::id> m_grabThreadId{};
  std::thread m_grabWorker;
  std::mutex m_grabMutex;
  std::condition_variable m_grabCondition;
  GrabRequest m_grabRequest;
  bool m_grabPending = false;
  std::atomic<bool> m_stopGrabber{false};
  std::atomic<bool> m_grabWorkerDone{true};

  AudioCapturer m_audioCapture;
  std::atomic<bool> m_audioEnabled{false};
  i32 m_activeAudioBitrate = 128;
  i64 m_sessionStartQpc = 0;
  std::deque<QueuedAudio> m_audioQueue;
  std::vector<std::vector<i16>> m_audioFreeBuffers;
  std::atomic<bool> m_audioWorkerDone{true};

  std::thread m_worker;
  std::mutex m_queueMutex;
  std::condition_variable m_queueCondition;
  std::deque<QueuedFrame> m_queue;
  std::vector<std::vector<u08>> m_freeBuffers;
  std::atomic<bool> m_stopWorker{false};
  std::atomic<bool> m_workerDone{true};
  std::atomic<bool> m_failed{false};
  std::atomic<u64> m_encodedFrames{0};
  std::atomic<i32> m_encoderWidth{0};
  std::atomic<i32> m_encoderHeight{0};
  std::atomic<u64> m_capturedFrames{0};
  std::atomic<u64> m_droppedFrames{0};
  std::atomic<u64> m_audioDroppedBlocks{0};

  std::string m_activeOutput;
  std::string m_activeCodec;
  i32 m_activeBitrate = 12000;
  i32 m_activeFps = 30;

  std::chrono::steady_clock::time_point m_startTime;
  std::chrono::steady_clock::time_point m_lastGrabTime;
  u64 m_lastGrabFailLogMs = 0;

  // Settings are written back once editing has been idle for a moment.
  bool m_settingsDirty = false;
  std::chrono::steady_clock::time_point m_settingsDirtyTime;

  // Set when a required hook cannot be installed. The mod then stops
  // recording and refuses to start again.
  bool m_coreDisabled = false;

  // Hotkeys.
  HTHandle m_hotkeyMenu = HT_INVALID_HANDLE;
  HTHandle m_hotkeyCapture = HT_INVALID_HANDLE;

  bool m_toggleCaptureRequested = false;

  mutable std::mutex m_statusMutex;
  std::string m_status = "Idle.";
};

LightFlowMod *GetLightFlowMod();

#endif
