#include "visualconfig.h"
#if VISUAL_PLAYER
#include <math.h>
#include "LineView.h"

namespace visual {

static uint16_t lerp565(uint16_t a, uint16_t b, int t /*0..255*/) {
  int ar = a >> 11, ag = (a >> 5) & 0x3F, ab = a & 0x1F;
  int br = b >> 11, bg = (b >> 5) & 0x3F, bb = b & 0x1F;
  return (uint16_t)(((ar + (((br - ar) * t) >> 8)) << 11) |
                    ((ag + (((bg - ag) * t) >> 8)) << 5) |
                     (ab + (((bb - ab) * t) >> 8)));
}

void LineView::begin(const ViewArea& area) {
  _area = area;
  // amplitude per column: constant, optionally limited by the round glass / faded at the ends
  const int W = area.w > 2 * VIS_SCREEN_R ? 2 * VIS_SCREEN_R : area.w;
  const float R = VIS_SCREEN_R - 6;
  for (int x = 0; x < W; x++) {
    float a = _cfg.amplitude;
    if (_cfg.roundMask) {
      float dx = (area.x + x + 0.5f) - VIS_SCREEN_R;
      float half = fabsf(dx) < R ? sqrtf(R * R - dx * dx) : 0;
      a = fminf(a, half - _cfg.thickness);
    }
    if (_cfg.taper) a *= sinf((float)M_PI * (x + 0.5f) / W);
    int shade = 255;
    if (_cfg.edgeFade) {
      // Siri-wave attenuation (K/(K+u^4))^K, u in [-2,2] across the screen: a smooth bell
      const float K = 4.0f;
      float u = 4.0f * (x + 0.5f) / W - 2.0f;
      float att = powf(K / (K + u * u * u * u), K);
      a *= att;
      float s = att * 3.0f;                         // full color in the middle, fade at the ends
      shade = (int)((s > 1.0f ? 1.0f : s) * 255.0f);
    }
    _amp[x] = a < 0 ? 0 : (a > 255 ? 255 : (uint8_t)a);
    _colUp[x] = lerp565(_cfg.bg, _cfg.color, shade);
    _colDn[x] = lerp565(_cfg.bg, _cfg.mirrorColor, shade);
  }
  for (int i = 0; i < VIS_BANDS_MAX; i++) _lvl[i] = _vel[i] = 0;
}

void LineView::update(const float* bands, uint8_t n, float dt) {
  if (dt <= 0) return;
  _n = n > VIS_BANDS_MAX ? VIS_BANDS_MAX : n;
  const float up = 1.0f - expf(-dt / _cfg.attackTau);
  const float dn = 1.0f - expf(-dt / _cfg.releaseTau);
  // 1. shape the targets: compression, soft knee, neighbour blur
  float tgt[VIS_BANDS_MAX], tmp[VIS_BANDS_MAX];
  for (int i = 0; i < _n; i++) {
    float v = _cfg.gamma != 1.0f ? powf(bands[i], _cfg.gamma) : bands[i];
    if (_cfg.softLimit > 0 && v > _cfg.softLimit) {          // squash peaks -> flatter tops
      float room = 1.0f - _cfg.softLimit;
      v = _cfg.softLimit + room * tanhf((v - _cfg.softLimit) / room);
    }
    tgt[i] = v;
  }
  const float k = _cfg.blur * 0.5f;
  for (int p = 0; p < _cfg.blurPasses; p++) {
    for (int i = 0; i < _n; i++) {
      float l = tgt[i > 0 ? i - 1 : i], r = tgt[i < _n - 1 ? i + 1 : i];
      tmp[i] = tgt[i] * (1.0f - 2 * k) + (l + r) * k;
    }
    for (int i = 0; i < _n; i++) tgt[i] = tmp[i];
  }

  // 2. move the points towards the targets
  const float w = 2.0f * (float)M_PI * _cfg.springHz;
  for (int i = 0; i < _n; i++) {
    float& v = _lvl[i];
    if (_cfg.spring) {                                       // damped spring: flows, never jumps
      float acc = w * w * (tgt[i] - v) - 2.0f * _cfg.damping * w * _vel[i];
      _vel[i] += acc * dt;
      v += _vel[i] * dt;
      if (v < -0.1f) { v = -0.1f; _vel[i] = 0; }
      if (v > 1.1f)  { v = 1.1f;  _vel[i] = 0; }
    }
    else if (tgt[i] > v)            v += (tgt[i] - v) * up;                        // rise
    else if (_cfg.releaseRate > 0)  v = fmaxf(tgt[i], v - _cfg.releaseRate * dt);  // steady fall, like the bars
    else                            v += (tgt[i] - v) * dn;
  }
}

void LineView::draw(Canvas& c) {
  uint16_t* buf = c.getBuffer();
  const int W = _area.w > 2 * VIS_SCREEN_R ? 2 * VIS_SCREEN_R : _area.w, H = _area.h;
  const int t = _cfg.thickness;
  const int base = _cfg.baseY - _area.y;
  int prevUp = base, prevDn = base;

  // Column by column straight into the buffer.
  for (int x = 0; x < W; x++) {
    float lvl = 0;
    if (_n >= 2) {
      // position between band points, cosine-smoothed so the line has no corners
      float pos = (float)x * (_n - 1) / (W - 1);
      int i = (int)pos;
      if (i >= _n - 1) i = _n - 2;
      float f = (1.0f - cosf((pos - i) * (float)M_PI)) * 0.5f;
      lvl = _lvl[i] * (1.0f - f) + _lvl[i + 1] * f;
    }
    int d = (int)(lvl * _amp[x] + 0.5f);
    int yUp = base - d, yDn = base + d;
    if (x == 0) { prevUp = yUp; prevDn = yDn; }
    // spans to the previous column keep steep slopes connected
    int upTop = (yUp < prevUp ? yUp : prevUp) - t / 2;
    int upBot = (yUp > prevUp ? yUp : prevUp) + (t - t / 2) - 1;
    int dnTop = (yDn < prevDn ? yDn : prevDn) - t / 2;
    int dnBot = (yDn > prevDn ? yDn : prevDn) + (t - t / 2) - 1;
    prevUp = yUp; prevDn = yDn;

    uint16_t* p = buf + x;
    for (int row = 0; row < H; row++, p += W) {
      uint16_t col = _cfg.bg;
      if (_cfg.mirror && row >= dnTop && row <= dnBot) col = _colDn[x];
      if (row >= upTop && row <= upBot) col = _colUp[x];
      *p = col;
    }
  }
}

}
#endif
