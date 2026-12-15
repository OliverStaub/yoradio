#include "visualconfig.h"
#if VISUAL_PLAYER
#include <math.h>
#include "PillsView.h"

namespace visual {

static uint16_t mix565(uint16_t a, uint16_t b, float t /*0..1*/) {
  int k = (int)(t * 256.0f); if (k < 0) k = 0; if (k > 256) k = 256;
  int ar = a >> 11, ag = (a >> 5) & 0x3F, ab = a & 0x1F;
  int br = b >> 11, bg = (b >> 5) & 0x3F, bb = b & 0x1F;
  return (uint16_t)(((ar + (((br - ar) * k) >> 8)) << 11) |
                    ((ag + (((bg - ag) * k) >> 8)) << 5) |
                     (ab + (((bb - ab) * k) >> 8)));
}

uint8_t PillsView::_count() const {
  uint8_t n = _cfg.count | 1;                              // 4 -> 5, 6 -> 7
  return n > MAXP ? MAXP : n;
}

// Groups are bass .. treble. Left to right, or bass in the middle and the rest alternating
// left/right outwards: group 0 -> centre, 1 -> left of it, 2 -> right of it, 3 -> further left ...
uint8_t PillsView::_slot(uint8_t g) const {
  if (!_cfg.bassCenter) return g;
  const int c = _count() / 2, k = (g + 1) / 2;
  return (uint8_t)(g == 0 ? c : (g & 1) ? c - k : c + k);
}

ViewArea PillsView::area() const {
  const uint8_t n = _count();
  const int16_t w = n * _cfg.width + (n - 1) * _cfg.gap;
  const int16_t h = _cfg.maxH + 2;
  return { (int16_t)(VIS_SCREEN_R - w / 2), (int16_t)(_cfg.centerY - h / 2), w, h };
}

void PillsView::begin(const ViewArea& area) {
  _area = area;
  for (int i = 0; i < MAXP; i++) _lvl[i] = _vel[i] = 0;
}

void PillsView::update(const float* bands, uint8_t n, float dt) {
  if (dt <= 0 || n == 0) return;
  const uint8_t np = _count();
  const float w = 2.0f * (float)M_PI * _cfg.springHz;
  for (int g = 0; g < np; g++) {
    // loudest band of this group (bands are already log-spaced, so equal counts = equal octaves)
    int from = g * n / np, to = (g + 1) * n / np;
    if (to <= from) to = from + 1;
    float v = 0;
    for (int b = from; b < to && b < n; b++) if (bands[b] > v) v = bands[b];
    if (_cfg.gamma != 1.0f) v = powf(v, _cfg.gamma);
    if (_cfg.softLimit > 0 && v > _cfg.softLimit) {
      float room = 1.0f - _cfg.softLimit;
      v = _cfg.softLimit + room * tanhf((v - _cfg.softLimit) / room);
    }
    _vel[g] += (w * w * (v - _lvl[g]) - 2.0f * _cfg.damping * w * _vel[g]) * dt;
    _lvl[g] += _vel[g] * dt;
    if (_lvl[g] < 0) { _lvl[g] = 0; if (_vel[g] < 0) _vel[g] = 0; }
    if (_lvl[g] > 1) { _lvl[g] = 1; if (_vel[g] > 0) _vel[g] = 0; }
  }
}

void PillsView::draw(Canvas& c) {
  uint16_t* buf = c.getBuffer();
  const int W = _area.w, H = _area.h;
  for (int i = 0; i < W * H; i++) buf[i] = _cfg.bg;
  const uint8_t np = _count();
  const float cy = _cfg.centerY - _area.y;
  const float r = _cfg.width * 0.5f, halfMax = _cfg.maxH * 0.5f;

  for (int g = 0; g < np; g++) {
    const float h = _cfg.minH + _lvl[g] * (_cfg.maxH - _cfg.minH);
    const float hh = h * 0.5f, straight = hh - r;          // straight middle part, round caps above/below
    const int x0 = _slot(g) * (_cfg.width + _cfg.gap);
    const float px = x0 + r;
    int yTop = (int)floorf(cy - hh), yBot = (int)ceilf(cy + hh);
    if (yTop < 0) yTop = 0; if (yBot > H) yBot = H;
    for (int y = yTop; y < yBot; y++) {
      const float dy = fabsf(y + 0.5f - cy);
      float hw;                                              // half width of the pill on this row
      if (dy <= straight) hw = r;
      else { float d = dy - (straight > 0 ? straight : 0); hw = d < r ? sqrtf(r * r - d * d) : 0; }
      if (hw <= 0) continue;
      const uint16_t col = _cfg.gradient ? mix565(_cfg.color, _cfg.tip, dy / halfMax) : _cfg.color;
      uint16_t* row = buf + y * W;
      for (int x = x0; x < x0 + _cfg.width && x < W; x++) {
        float cov = hw - fabsf(x + 0.5f - px) + 0.5f;      // anti-aliased round edge
        if (cov <= 0) continue;
        row[x] = cov >= 1 ? col : mix565(_cfg.bg, col, cov);
      }
    }
  }
}

}
#endif

//todo kata: _slot() is recomputed for every pill every frame. Fill a uint8_t _slots[MAXP] once in begin()
//           and use that in draw().
