#ifndef visual_audiotap_h
#define visual_audiotap_h
/*  Taps decoded PCM via the audio library's weak hook audio_process_extern() (AudioEx.h).
    Producer = audio task (core 1), consumer = display task (core 0).
    The producer never blocks: it overwrites the oldest samples in a ring buffer. */
#include <stdint.h>
#include <stddef.h>

namespace visual {
namespace tap {
  // Copies the newest n mono samples (oldest first) into out.
  // Returns false if no new audio arrived since the last call.
  bool readLatest(int16_t* out, size_t n);
  // Total mono samples written so far (wraps). Changes as soon as decoded audio flows.
  uint32_t samplesWritten();
}
}

#endif
