// td-nx (2026-11-29, t49/t50): the on-demand clock boost (td_clock_impl.h, included once at the end of
// renut_engine/gpu/banjo_renut_tuning.cpp: no new .cpp, no CMake change) and the frame totals the FPS counter reads.
// Ported from LP3 (lp3_bench.h / lp3_bench_impl.h, without the in-game bench).
#pragma once
#include <cstdint>
// td-nx (2026-11-28, overlay): monotonic counters since the start, any thread.
namespace td::frame {
void Totals(uint64_t* swaps, uint64_t* gpu_ns, uint64_t* gpu_frames);
// td-nx (2026-12-07, t36): images the player saw (display_sync refreshes with a new image, FPS.cpp RenutCountShownFrame).
void NoteShown();
uint64_t Shown();
}
// td-nx (2026-11-29, t49): the on-demand clock boost (td_clock_impl.h; the XMOW 0.1.35d design).
// td-nx (2026-11-29, t50, like XMOW 0.1.35d): XMOW's xmow_cpu_clock / xmow_gpu_boost API.
namespace td::clock {
bool Available();  // td-nx: the SDK has the clkrst/apm functions the boost needs (else the boost is off, the menu hides its rows)
void OnSwap();    // game thread, every Swap: the demand average every frame; OFFICIAL GPU BOOST and the worker every 30
void Shutdown();  // OnShutdown / atexit: the base CPU and GPU rates back, the worker stopped
void Release();   // td-nx (2026-12-10, like LP3 2026-12-03): focus lost (HOME): the base rates back, the worker idle
void Resume();    // focus back: the worker decides again from a fresh need
bool CpuActive();  // the CPU is held at its boost ceiling now (the menu shows "(ACTIVE)")
bool CpuPaused();  // another clock tool sets the CPU: CPU BOOST paused until its row changes
bool GpuActive();
bool GpuPaused();
}
