#include "visualconfig.h"
#if VISUAL_PLAYER
#include <math.h>
#include "BarsView.h"

namespace visual {

// Blend two RGB565 colors, t = 0..255 (0 = a, 255 = b).
static uint16_t lerp565(uint16_t a, uint16_t b, uint8_t t) {
  int ar = a >> 11, ag = (a >> 5) & 0x3F, ab = a & 0x1F;
  int br = b >> 11, bg = (b >> 5) & 0x3F, bb = b & 0x1F;
  int r = ar + (((br - ar) * t) >> 8);
  int g = ag + (((bg - ag) * t) >> 8);
  int l = ab + (((bb - ab) * t) >> 8);
  return (uint16_t)((r << 11) | (g << 5) | l);
}

void BarsView::begin(const ViewArea& area) {
  _area = area;
  _n = _cfg.bars > VIS_BANDS_MAX ? VIS_BANDS_MAX : _cfg.bars;
  int span = _cfg.spanW < area.w ? _cfg.spanW : area.w;
  int w = (span - _cfg.gap * (_n - 1)) / _n;
  _barW = w < 1 ? 1 : w;
  int total = _n * _barW + (_n - 1) * _cfg.gap;
  int x0 = (area.w - total) / 2;

  // Round mask: each tower lives inside the circle's vertical chord at its x,
  // standing on the bottom edge and reaching up to the top edge.
  const float R = VIS_SCREEN_R - _cfg.maskMargin;
  int tallest = 1;
  for (int i = 0; i < _n; i++) {
    Bar& b = _bar[i];
    b = Bar{0, 0, 0, 0, 0, 0, (int16_t)(x0 + i * (_barW + _cfg.gap)), 0, 0};
    float left  = area.x + b.x - VIS_SCREEN_R;
    float right = left + _barW;
    float dx = fmaxf(fabsf(left), fabsf(right));       // edge farther from center
    float half = dx < R ? sqrtf(R * R - dx * dx) : 0;
    int floorY = (int)floorf(VIS_SCREEN_R + half) - area.y;
    int topY   = (int)ceilf(VIS_SCREEN_R - half) - area.y;
    if (floorY > area.h) floorY = area.h;
    if (topY < 0) topY = 0;
    b.floor = floorY;
    int maxH = floorY - topY - _cfg.capH - _cfg.capGap;
    b.maxH = maxH < 0 ? 0 : maxH;
    if (b.maxH > tallest) tallest = b.maxH;
  }
  for (int y = 0; y < 256; y++) {
    int t = y * 255 / tallest;
    _grad[y] = lerp565(_cfg.barBottom, _cfg.barTop, t > 255 ? 255 : t);
  }
}

void BarsView::update(const float* bands, uint8_t n, float dt) {
  if (dt <= 0) return;
  const float attack = 1.0f - expf(-dt / _cfg.attackTau);
  for (int i = 0; i < _n; i++) {
    Bar& b = _bar[i];
    // spread bands over bars if counts differ
    float level = (n > 0) ? bands[(i * n) / _n] : 0.0f;
    float target = level * b.maxH;

    b.prevH = b.h;
    if (target > b.h) b.h += (target - b.h) * attack;
    else              b.h = fmaxf(target, b.h - _cfg.releaseSpd * dt);
    float vel = (b.h - b.prevH) / dt;
    if (b.cool > 0) b.cool -= dt;

    if (b.capY <= b.h) {                                // tower reached the tip
      if (vel > _cfg.kickVel && b.cool <= 0) {          // rare extreme hit: throw it
        b.capV = vel * _cfg.kickGain;
        b.cool = _cfg.kickCooldown;
      } else {
        b.capV = 0;
      }
      b.capY = b.h;
      b.hold = _cfg.capHold;
    } else if (b.capV <= 0 && b.hold > 0) {             // hanging at the peak
      b.hold -= dt;
    } else {                                            // flying / falling
      b.capV -= _cfg.gravity * dt;
      b.capY += b.capV * dt;
      if (b.capY > b.maxH) { b.capY = b.maxH; if (b.capV > 0) b.capV = 0; }
      if (b.capY <= b.h)   { b.capY = b.h; b.capV = 0; }
    }
  }
}

void BarsView::draw(Canvas& c) {
  c.fillScreen(_cfg.bg);
  for (int i = 0; i < _n; i++) {
    const Bar& b = _bar[i];
    int h = (int)(b.h + 0.5f);
    for (int y0 = 0; y0 < h; y0++)
      c.drawFastHLine(b.x, b.floor - 1 - y0, _barW, _grad[y0 > 255 ? 255 : y0]);
    int capBottom = (int)(b.capY + 0.5f) + _cfg.capGap;
    c.fillRect(b.x, b.floor - capBottom - _cfg.capH, _barW, _cfg.capH, _cfg.cap);
  }
}

}
#endif
