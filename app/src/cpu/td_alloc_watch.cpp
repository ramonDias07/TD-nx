// td-nx (2026-12-12): The Darkness's general allocator, watched.
//
// sub_82215978(heap, size, align) is the game's general allocator (sub_82216270 frees); its heap is sized from the
// first MmQueryStatistics answer. Test 0.1.1 died on a NULL from it (sub_8211AB40 asked 10464 bytes and used the
// NULL); test 0.1.2 got further and died on a model the game looked for as a loose file (its XDF index is in memory).
// Each NULL it returns is logged (the first 32, then every 256th) with the size, the alignment and the caller, so a
// console log says whether the game's heap still runs out. td_alloc_watch = false: the call is passed on untouched.

#include <rex/cvar.h>
#include <rex/hook.h>
#include <rex/logging.h>
#include <rex/ppc.h>

#include <atomic>
#include <cstdint>

REXCVAR_DEFINE_BOOL(td_alloc_watch, true, "TD",
                    "Log each NULL the game's general allocator (sub_82215978) returns: size, alignment, caller")
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);

REX_EXTERN(__imp__sub_82215978);
REX_HOOK_RAW(sub_82215978) {
  if (!REXCVAR_GET(td_alloc_watch)) {
    __imp__sub_82215978(ctx, base);
    return;
  }
  const uint32_t heap = ctx.r3.u32, size = ctx.r4.u32, align = ctx.r5.u32, lr = uint32_t(ctx.lr);
  __imp__sub_82215978(ctx, base);
  if (ctx.r3.u32 == 0) {
    static std::atomic<uint32_t> failures{0};
    static std::atomic<uint64_t> bytes{0};
    const uint32_t n = failures.fetch_add(1, std::memory_order_relaxed) + 1;
    const uint64_t total = bytes.fetch_add(size, std::memory_order_relaxed) + size;
    if (n <= 32 || (n % 256) == 0)
      REXLOG_WARN("[td alloc] NULL #{}: heap {:08X} size {} align {} caller {:08X} ({} bytes refused so far)", n,
                  heap, size, align, lr, total);
  }
}
