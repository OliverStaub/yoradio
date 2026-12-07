#include "visualconfig.h"
#if VISUAL_PLAYER
#include <math.h>
#include "Arduino.h"
#include "dsps_fft2r.h"
#include "dsps_wind_hann.h"
#include "Spectrum.h"
#include "AudioTap.h"
#include "../core/player.h"

namespace visual {

static constexpr int N = VIS_FFT_SIZE;
static int16_t s_samples[N];
static float   s_window[N];
static float   s_fft[2 * N] __attribute__((aligned(16)));   // complex interleaved re,im

bool Spectrum::begin() {
  if (dsps_fft2r_init_fc32(NULL, N) != ESP_OK) {
    Serial.println("[visual] FFT init failed");
    return false;
  }
  dsps_wind_hann_f32(s_window, N);
  _ready = true;
  return true;
}

void Spectrum::_buildBands(uint8_t n, uint32_t sr) {
  _nbands = n;
  _sr = sr;
  const float binHz = (float)sr / N;
  const int maxBin = N / 2;
  float fmax = fminf(VIS_FMAX, sr * 0.5f);
  for (int b = 0; b <= n; b++) {
    // log spacing: every band covers the same musical interval
    float f = VIS_FMIN * powf(fmax / VIS_FMIN, (float)b / n);
    int bin = (int)lroundf(f / binHz);
    if (bin < 1) bin = 1;                                    // skip DC
    if (b > 0 && bin <= _edge[b - 1]) bin = _edge[b - 1] + 1; // >= 1 bin per band
    if (bin > maxBin) bin = maxBin;
    _edge[b] = bin;
  }
  for (int b = 0; b < n; b++) {
    float fc = sqrtf((float)_edge[b] * _edge[b + 1]) * binHz;
    _tilt[b] = VIS_TILT_DB_OCT * log2f(fmaxf(fc, VIS_FMIN) / VIS_FMIN);
  }
}

bool Spectrum::compute(float* out, uint8_t n) {
  if (!_ready || n == 0 || n > VIS_BANDS_MAX) return false;
  if (!tap::readLatest(s_samples, N)) return false;

  for (int i = 0; i < N; i++) {
    s_fft[2 * i]     = s_samples[i] * (1.0f / 32768.0f) * s_window[i];
    s_fft[2 * i + 1] = 0.0f;
  }
  dsps_fft2r_fc32(s_fft, N);
  dsps_bit_rev_fc32(s_fft, N);

  uint32_t sr = player.getSampleRate();
  if (sr < 8000) sr = 44100;
  if (n != _nbands || sr != _sr) _buildBands(n, sr);

  // full-scale sine with Hann window -> |X| ~ N/4  -> 0 dB
  const float norm = 1.0f / ((N / 4.0f) * (N / 4.0f));
  float db[VIS_BANDS_MAX];
  float mean = 0.0f;
  for (int b = 0; b < n; b++) {
    float p = 0.0f;
    for (int k = _edge[b]; k < _edge[b + 1]; k++) {
      float re = s_fft[2 * k], im = s_fft[2 * k + 1];
      float q = re * re + im * im;
      if (q > p) p = q;                                      // peak bin = punchier towers
    }
    db[b] = 10.0f * log10f(p * norm + 1e-12f) + _tilt[b];
    mean += db[b];
  }
  mean /= n;

  // auto gain: slowly follow the average loudness and draw it at VIS_TARGET_LEVEL
  if (!_avgInit) { _avgDb = mean; _avgInit = true; }
  else           _avgDb += (mean - _avgDb) * VIS_AGC_SPEED;
  const float ref = _avgDb < VIS_MIN_AVG_DB ? VIS_MIN_AVG_DB : _avgDb;

  for (int b = 0; b < n; b++) {
    float v = VIS_TARGET_LEVEL + (db[b] - ref) / VIS_RANGE_DB;
    out[b] = v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v);
  }
  return true;
}

}
#endif
