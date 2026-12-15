#include <dolphin/os/OSCache.h>

#include <atomic>
#include <cstddef>
#include <cstring>

namespace {
alignas(32) u8 s_lcData[16 * 1024];
std::atomic<OSCacheRangeCallback> s_rangeCallback{nullptr};

void note_range(const void* addr, u32 nBytes) {
  if (const auto callback = s_rangeCallback.load(std::memory_order_acquire); callback != nullptr && nBytes != 0) {
    callback(addr, nBytes);
  }
}

u32 copy_data(void* dest, const void* src, u32 nBytes) {
  const size_t numBlocks = (static_cast<size_t>(nBytes) + 31) / 32;
  if (numBlocks != 0) {
    std::memcpy(dest, src, numBlocks * 32);
  }
  return static_cast<u32>((numBlocks + 127) / 128);
}
} // namespace

extern "C" {
OSCacheRangeCallback OSSetCacheRangeCallback(OSCacheRangeCallback callback) {
  return s_rangeCallback.exchange(callback, std::memory_order_acq_rel);
}

void DCInvalidateRange(void* addr, u32 nBytes) { note_range(addr, nBytes); }
void DCFlushRange(void* addr, u32 nBytes) { note_range(addr, nBytes); }
void DCStoreRange(void* addr, u32 nBytes) { note_range(addr, nBytes); }
void DCFlushRangeNoSync(void* addr, u32 nBytes) { note_range(addr, nBytes); }
void DCStoreRangeNoSync(void* addr, u32 nBytes) { note_range(addr, nBytes); }
void DCZeroRange(void* addr, u32 nBytes) {
  if (nBytes != 0) {
    std::memset(addr, 0, nBytes);
    note_range(addr, nBytes);
  }
}
void DCTouchRange(void*, u32) {}
void ICInvalidateRange(void*, u32) {}

void* LCGetBase() { return s_lcData; }
void LCEnable() {}
void LCDisable() {}

void LCLoadBlocks(void* destTag, void* srcAddr, u32 numBlocks) {
  std::memcpy(destTag, srcAddr, (numBlocks != 0 ? static_cast<size_t>(numBlocks) : 128) * 32);
}
void LCStoreBlocks(void* destAddr, void* srcTag, u32 numBlocks) {
  const size_t size = (numBlocks != 0 ? static_cast<size_t>(numBlocks) : 128) * 32;
  std::memcpy(destAddr, srcTag, size);
  note_range(destAddr, static_cast<u32>(size));
}
u32 LCLoadData(void* destAddr, void* srcAddr, u32 nBytes) { return copy_data(destAddr, srcAddr, nBytes); }
u32 LCStoreData(void* destAddr, void* srcAddr, u32 nBytes) {
  const u32 result = copy_data(destAddr, srcAddr, nBytes);
  note_range(destAddr, (nBytes + 31) & ~31u);
  return result;
}

u32 LCQueueLength(void) { return 0; }
void LCQueueWait(u32) {}
void LCFlushQueue(void) {}
void __OSCacheInit(void) {}
}
