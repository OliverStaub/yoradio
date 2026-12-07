#ifndef visual_spectrum_h
#define visual_spectrum_h
#include <stdint.h>
#include "visualconfig.h"

namespace visual {

/*  Turns the newest VIS_FFT_SIZE tapped samples into n log-spaced band levels (0..1).
    Runs on the display task (core 0). */
class Spectrum {
  public:
    bool begin();
    // Returns false when no new audio arrived (caller keeps/decays the old values).
    bool compute(float* out, uint8_t n);
  private:
    bool     _ready = false;
    uint8_t  _nbands = 0;
    uint32_t _sr = 0;
    float    _avgDb = 0;
    bool     _avgInit = false;
    uint16_t _edge[VIS_BANDS_MAX + 1];    // FFT bin index where each band starts
    float    _tilt[VIS_BANDS_MAX];        // dB added per band
    void _buildBands(uint8_t n, uint32_t sr);
};

}
#endif
