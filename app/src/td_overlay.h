// td-nx (2026-11-28, the user: an FPS counter from the quick menu and a notice while the game compiles shaders it did
// not know): a small ImGui window in a corner while the game menu is closed, with no
// background (text with a black outline, as X-Men's). Header only, included once by renut_app.h (no new .cpp: a CMake
// change would run the 50-minute code generation again). Drawn by the SDK's ImGuiDrawer on the UI thread (Renut's
// OverlayPump, ~60 Hz); it takes no input (NoInputs, NoNav) and the game's pads are gated only by GameInputBlocked() and
// the SDK's own overlays (rex_app.cpp, SetActiveCallback), so it never holds the game's buttons. Its numbers are sampled
// twice a second from atomics the game thread keeps (td::frame::Totals; td_clock_impl.h); the
// notice's count (plume's g_deko3dCompilesInFlight, via deko3d::CompilesInFlight) four times a second.
#pragma once

#include <algorithm>
#include <atomic>
#include <vector>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <string>
#include <utility>

#include <rex/cvar.h>
#include <rex/logging.h>
#include <rex/ui/imgui_dialog.h>

#include "imgui.h"
#include "td_clock.h"
#include "renut_engine/gpu/banjo_renut_deko3d.h"  // CompilesInFlight (td-nx, the shader notice)
#include "renut_engine/overlays/app_imgui.h"       // AppImGuiReady (port 66)

REXCVAR_DECLARE(bool, td_show_fps);           // game_menu.cpp
REXCVAR_DECLARE(int32_t, td_overlay_corner);  // game_menu.cpp
REXCVAR_DECLARE(bool, td_shader_notice);      // game_menu.cpp
REXCVAR_DECLARE(bool, td_black_frame_count);  // present.cpp (the flicker bench)
REXCVAR_DECLARE(std::string, banjo_renut_ab_targets);  // banjo_renut_tuning.cpp
REXCVAR_DECLARE(int32_t, banjo_renut_ab_s);            // banjo_renut_tuning.cpp

// td-nx (2026-12-13): the flicker bench's state (present.cpp, td_black_frame_count).
namespace td::black {
extern std::atomic<int> g_target, g_off;
extern std::atomic<uint64_t> g_frames, g_bad;
}  // namespace td::black

namespace td::overlay {

class OverlayDialog final : public rex::ui::ImGuiDialog {
 public:
  static constexpr double kNoticeDoneS = 3.0;     // "NEW SHADERS: DONE" stays this long
  static constexpr double kNoticeRefreshS = 0.25; // the count shown, refreshed 4x a second

  OverlayDialog(rex::ui::ImGuiDrawer* drawer, std::function<bool()> menu_open)
      : rex::ui::ImGuiDialog(drawer), menu_open_(std::move(menu_open)) {}

  // Cheap: called by the drawer at every pump tick (not always: the drawer stops at the first dialog that wants one, so
  // OnDraw updates the notice too). While false the drawer builds no ImGui frame at all.
  bool WantsFrame() const override {
    return REXCVAR_GET(td_show_fps) || UpdateNotice() || BenchOn();
  }

 protected:
  void OnDraw(ImGuiIO& io) override {
    const bool fps_on = REXCVAR_GET(td_show_fps);
    const bool notice = UpdateNotice();
    const bool bench = BenchOn();
    if (!fps_on && !notice && !bench) {
      have_ = false;  // a new baseline next time
      return;
    }
    if (!AppImGuiReady()) return;
    if (menu_open_ && menu_open_()) return;  // the game menu is up (or closing): nothing in the corner
    if (!fps_on && !notice && !bench) return;
    Sample();
    if (!logged_) {
      logged_ = true;
      REXLOG_INFO("[TD overlay] first drawn: fps counter {}, shader notice {}, corner {}", fps_on ? "on" : "off",
                  REXCVAR_GET(td_shader_notice) ? "on" : "off", int(REXCVAR_GET(td_overlay_corner)));
    }

    const float scale = std::max(1.0f, io.DisplaySize.y / 720.0f);
    const float margin = 8.0f * scale;
    const int corner = std::clamp(int(REXCVAR_GET(td_overlay_corner)), 0, 3);
    const bool right = (corner & 1) != 0, bottom = (corner & 2) != 0;
    ImGui::SetNextWindowPos(ImVec2(right ? io.DisplaySize.x - margin : margin,
                                   bottom ? io.DisplaySize.y - margin : margin),
                            ImGuiCond_Always, ImVec2(right ? 1.0f : 0.0f, bottom ? 1.0f : 0.0f));
    ImGui::PushFont(nullptr, 17.0f * scale);  // ImGui 1.92.5: nullptr keeps the current font, changes the size
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(6.0f * scale, 4.0f * scale));  // room for the outline
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, 2.0f * scale));
    // td-nx (2026-11-28, the user: no background, as X-Men's): NoBackground; the outline keeps the text readable.
    const ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoMove |
                                   ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing |
                                   ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoBringToFrontOnFocus |
                                   ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoBackground;
    const float o = std::max(1.0f, std::floor(scale + 0.5f));  // the outline's offset in pixels
    char line[128];
    if (ImGui::Begin("##td_overlay", nullptr, flags)) {
      if (fps_on) {
        if (!valid_) {
          OutlinedText(ImVec4(0.85f, 0.85f, 0.85f, 1.0f), "-- FPS", o);
        } else {
          const ImVec4 col = fps_ >= 29.0   ? ImVec4(0.3f, 1.0f, 0.3f, 1.0f)
                             : fps_ >= 20.0 ? ImVec4(1.0f, 0.9f, 0.2f, 1.0f)
                                            : ImVec4(1.0f, 0.3f, 0.3f, 1.0f);
          if (gpu_ms_ >= 0.0)
            std::snprintf(line, sizeof(line), "%.0f FPS  GPU %.1f ms", fps_, gpu_ms_);
          else
            std::snprintf(line, sizeof(line), "%.0f FPS", fps_);
          OutlinedText(col, line, o);
        }
      }
      if (bench) {  // td-nx (2026-12-13): the flicker bench's progress (td_black_frame_count)
        BenchLine(line, sizeof(line));
        OutlinedText(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), line, o);
      }
      if (notice) {  // under the FPS line when both are on; alone, in the same corner
        if (notice_ == Notice::kCompiling) {
          std::snprintf(line, sizeof(line), "NEW SHADERS: COMPILING %d - PRESS START (PAUSE) TO LET THEM FINISH",
                        notice_n_);
          OutlinedText(ImVec4(1.0f, 0.7f, 0.2f, 1.0f), line, o);
        } else {
          OutlinedText(ImVec4(0.3f, 1.0f, 0.3f, 1.0f), "NEW SHADERS: DONE", o);
        }
      }
    }
    ImGui::End();
    ImGui::PopStyleVar(4);
    ImGui::PopFont();
  }

 private:
  using Clock = std::chrono::steady_clock;
  enum class Notice { kOff, kCompiling, kDone };

  static double Seconds(Clock::duration d) { return std::chrono::duration<double>(d).count(); }


  // td-nx (2026-11-28, the user: no background): the text in black at four offsets, then in its colour, at the
  // cursor; the cursor then moves on as after ImGui::Text. Uses the window's current font and size (PushFont above).
  static void OutlinedText(const ImVec4& colour, const char* text, float o) {
    const ImVec2 p = ImGui::GetCursorScreenPos();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImU32 shadow = IM_COL32(0, 0, 0, 220);
    dl->AddText(ImVec2(p.x - o, p.y), shadow, text);
    dl->AddText(ImVec2(p.x + o, p.y), shadow, text);
    dl->AddText(ImVec2(p.x, p.y - o), shadow, text);
    dl->AddText(ImVec2(p.x, p.y + o), shadow, text);
    dl->AddText(p, ImGui::ColorConvertFloat4ToU32(colour), text);
    ImGui::Dummy(ImGui::CalcTextSize(text));
  }

  // td-nx (2026-11-28, the shader notice): UI thread only (WantsFrame and OnDraw). True while the notice has something
  // to show: compiles in flight, or DONE for kNoticeDoneS after the last one. Off: one cvar read and one relaxed load.
  bool UpdateNotice() const {
    if (!REXCVAR_GET(td_shader_notice)) {
      notice_ = Notice::kOff;
      return false;
    }
    const int n = banjo::renut_gpu::deko3d::CompilesInFlight();
    if (n > 0) {
      const Clock::time_point now = Clock::now();
      if (notice_ != Notice::kCompiling) {
        notice_ = Notice::kCompiling;
        notice_since_ = notice_n_at_ = now;
        notice_n_ = notice_peak_ = n;
        if (notice_logs_ < 200) {
          ++notice_logs_;
          REXLOG_INFO("[TD overlay] shader notice: compiling ({} in flight)", n);
        }
      } else {
        notice_peak_ = std::max(notice_peak_, n);
        if (Seconds(now - notice_n_at_) >= kNoticeRefreshS) {
          notice_n_ = n;
          notice_n_at_ = now;
        }
      }
      return true;
    }
    if (notice_ == Notice::kCompiling) {
      const Clock::time_point now = Clock::now();
      notice_ = Notice::kDone;
      notice_done_at_ = now;
      if (notice_logs_ < 200) {
        ++notice_logs_;
        REXLOG_INFO("[TD overlay] shader notice: done after {:.1f} s (at most {} in flight)",
                    Seconds(now - notice_since_), notice_peak_);
      }
      return true;
    }
    if (notice_ == Notice::kDone) {
      if (Seconds(Clock::now() - notice_done_at_) < kNoticeDoneS) return true;
      notice_ = Notice::kOff;
    }
    return false;
  }

  static bool BenchOn() { return REXCVAR_GET(td_black_frame_count); }

  // "FLICKER BENCH 7/25: PART 182 OFF - 3:20 OF ~5:00 - 12 BLACK" (the list is banjo_renut_ab_targets; a full round is
  // two halves of banjo_renut_ab_s for each part; ~5:00 = the time asked of the user).
  void BenchLine(char* line, size_t size) {
    if (bench_list_.empty() && !bench_parsed_) {
      bench_parsed_ = true;
      int n = 0;
      bool digit = false;
      for (const char c : REXCVAR_GET(banjo_renut_ab_targets) + ",") {
        if (c >= '0' && c <= '9') {
          n = n * 10 + (c - '0');
          digit = true;
        } else {
          if (digit && n > 0 && n < 1024) bench_list_.push_back(n);
          n = 0;
          digit = false;
        }
      }
    }
    const uint64_t frames = td::black::g_frames.load(std::memory_order_relaxed);
    if (!frames) {
      std::snprintf(line, size, "FLICKER BENCH: WAITING FOR THE FIRST FRAMES");
      return;
    }
    const Clock::time_point now = Clock::now();
    if (bench_start_ == Clock::time_point{}) bench_start_ = now;
    const int elapsed = int(Seconds(now - bench_start_));
    const int target = td::black::g_target.load(std::memory_order_relaxed);
    const bool off = td::black::g_off.load(std::memory_order_relaxed) != 0;
    size_t index = 0;
    while (index < bench_list_.size() && bench_list_[index] != target) ++index;
    const int round_s = int(bench_list_.size()) * 2 * std::max(1, int(REXCVAR_GET(banjo_renut_ab_s)));
    const int total_s = std::max(300, round_s);
    const unsigned long long bad = (unsigned long long)td::black::g_bad.load(std::memory_order_relaxed);
    if (elapsed >= total_s)
      std::snprintf(line, size, "FLICKER BENCH: DONE (%d:%02d) - %llu BLACK - YOU CAN CLOSE THE GAME", elapsed / 60,
                    elapsed % 60, bad);
    else if (target && index < bench_list_.size())
      std::snprintf(line, size, "FLICKER BENCH %zu/%zu: PART %d %s - %d:%02d OF %d:%02d - %llu BLACK", index + 1,
                    bench_list_.size(), target, off ? "OFF" : "ON", elapsed / 60, elapsed % 60, total_s / 60,
                    total_s % 60, bad);
    else
      std::snprintf(line, size, "FLICKER BENCH - %d:%02d OF %d:%02d - %llu BLACK", elapsed / 60, elapsed % 60,
                    total_s / 60, total_s % 60, bad);
  }

  // The figures twice a second.
  void Sample() {
    const Clock::time_point now = Clock::now();
    const double since = have_ ? Seconds(now - last_) : 1e9;
    const bool figures = !have_ || since >= 0.5;
    if (!figures) return;
    uint64_t swaps = 0, gpu_ns = 0, gpu_frames = 0;
    td::frame::Totals(&swaps, &gpu_ns, &gpu_frames);
    // td-nx (2026-12-07, t36, the user: an absurd FPS at the opening): the count is the images shown (at most one a
    // display refresh), not the game's Swaps, which the opening can issue faster than the display shows them.
    const uint64_t shown = td::frame::Shown();
    if (have_ && since < 1.5) {
      fps_ = double(shown - shown0_) / since;
      const double swap_fps = double(swaps - swaps0_) / since;
      if (swap_fps > 65.0 && swap_logs_ < 20) {
        ++swap_logs_;
        REXLOG_INFO("[TD overlay] game Swaps faster than the display: {:.0f} Swaps/s, {:.0f} images shown/s ({} Swaps, "
                    "{} images in {:.2f} s)", swap_fps, fps_, swaps - swaps0_, shown - shown0_, since);
      }
      const uint64_t frames = gpu_frames - gpu_frames0_;
      gpu_ms_ = frames ? double(gpu_ns - gpu_ns0_) / 1e6 / double(frames) : -1.0;
      valid_ = true;
    } else {
      valid_ = false;  // the first sample, or not drawn for a while (menu open, HOME): a new baseline
    }
    have_ = true;
    last_ = now;
    swaps0_ = swaps;
    shown0_ = shown;
    gpu_ns0_ = gpu_ns;
    gpu_frames0_ = gpu_frames;
  }

  std::function<bool()> menu_open_;
  std::vector<int> bench_list_;
  bool bench_parsed_ = false;
  Clock::time_point bench_start_{};
  bool have_ = false, valid_ = false, logged_ = false;
  Clock::time_point last_{};
  uint64_t swaps0_ = 0, shown0_ = 0, gpu_ns0_ = 0, gpu_frames0_ = 0;
  int swap_logs_ = 0;  // td-nx t36: at most 20 "Swaps faster than the display" lines
  double fps_ = 0.0, gpu_ms_ = -1.0;
  // The notice (mutable: WantsFrame is const; UI thread only).
  mutable Notice notice_ = Notice::kOff;
  mutable Clock::time_point notice_since_{}, notice_n_at_{}, notice_done_at_{};
  mutable int notice_n_ = 0, notice_peak_ = 0, notice_logs_ = 0;
};

}  // namespace td::overlay
