// banjo-nx - PC build only: the Switch profiler counters the renderer reports to (sdk/src/ui/switch_perf.cpp on the
// Switch) have nothing to feed on PC.
#include <cstdint>

extern "C" void RexSwitchPerfCount(unsigned) {}
extern "C" void RexSwitchPerfHitch(uint64_t, uint64_t) {}
extern "C" bool RexSwitchPerfStacksActive(void) { return false; }

// td-nx (2026-12-12): the menu's clock and shader-notice calls (td_clock_impl.h, td_overlay.h; sdk/src/ui/switch_apm.cpp
// and banjo_renut_deko3d.cpp on the Switch) have nothing to drive on PC: no clocks read or set, no deko3d compiles.
extern "C" int RexSwitchClkRead(uint32_t *cpu_hz, uint32_t *gpu_hz, uint32_t *emc_hz) {
  if (cpu_hz) *cpu_hz = 0;
  if (gpu_hz) *gpu_hz = 0;
  if (emc_hz) *emc_hz = 0;
  return 0;
}
extern "C" int RexSwitchClkSet(int, uint32_t) { return 0; }
extern "C" void RexSwitchApmRequestGpuMhz(int) {}
extern "C" void RexSwitchApmAllowRam1600(int) {}
extern "C" void RexSwitchApmApply(void) {}
extern "C" int RexSwitchApmRestore(void) { return 0; }
extern "C" int RexSwitchApmActive(void) { return 0; }
extern "C" int RexSwitchDockedEffective(void) { return 0; }
namespace banjo::renut_gpu::deko3d {
int CompilesInFlight() { return 0; }
}  // namespace banjo::renut_gpu::deko3d
