#include "visualconfig.h"
#if VISUAL_PLAYER
#include <atomic>
#include "AudioTap.h"
#include "../core/player.h"

static_assert((VIS_RING_SIZE & (VIS_RING_SIZE - 1)) == 0, "VIS_RING_SIZE must be a power of two");
static_assert(VIS_RING_SIZE >= VIS_FFT_SIZE, "VIS_RING_SIZE must be >= VIS_FFT_SIZE");

static constexpr uint32_t MASK = VIS_RING_SIZE - 1;
static int16_t s_ring[VIS_RING_SIZE];
static std::atomic<uint32_t> s_head{0};   // total samples written (wraps naturally)
static uint32_t s_lastRead = 0;           // consumer only

/*  Called by Audio::decodeFrame on the audio task after every decoded frame.
    buff = 16-bit PCM, interleaved if stereo; len = frames.
    Keep this cheap: no locks, no allocation, no logging. */
void audio_process_extern(int16_t* buff, uint16_t len, bool* continueI2S) {
  *continueI2S = true;                    // false would swallow the audio
  if (player.getBitsPerSample() != 16) return;
  uint32_t head = s_head.load(std::memory_order_relaxed);
  if (player.getChannels() == 2) {
    for (uint16_t i = 0; i < len; i++)
      s_ring[(head + i) & MASK] = (int16_t)(((int32_t)buff[2 * i] + buff[2 * i + 1]) >> 1);
  } else {
    for (uint16_t i = 0; i < len; i++)
      s_ring[(head + i) & MASK] = buff[i];
  }
  s_head.store(head + len, std::memory_order_release);
}

namespace visual {
namespace tap {
  bool readLatest(int16_t* out, size_t n) {
    uint32_t head = s_head.load(std::memory_order_acquire);
    if (head == s_lastRead || head < n) return false;
    s_lastRead = head;
    uint32_t start = head - n;
    for (size_t i = 0; i < n; i++) out[i] = s_ring[(start + i) & MASK];
    return true;
  }
  uint32_t samplesWritten() { return s_head.load(std::memory_order_acquire); }
}
}

#endif
