#include "visualconfig.h"
#if VISUAL_PLAYER
#include <math.h>
#include "TuneView.h"

namespace visual {

static constexpr int SW = 2 * VIS_SCREEN_R;   // screen width = height

/* ---------- state ---------- */
void TuneView::setStation(const char* name, uint16_t idx, uint16_t count, int8_t dir) {
  _mask.layout(name, _cfg.margin, _cfg.textY, _cfg.showCount ? idx : 0, count);
  if (dir) _tiltV += dir * _cfg.slosh * 2.0f * (float)M_PI * _cfg.sloshHz;   // kick: swings to about ±slosh
  _phase = BROWSING; _t = 0; _hold = 0; _done = false;               // level keeps its value: drains smoothly
}

void TuneView::setPhase(Phase p) {
  if (p == _phase) return;
  _phase = p; _t = 0; _hold = 0;
}

void TuneView::begin(const ViewArea& area) { (void)area; _done = false; }

void TuneView::update(const float* bands, uint8_t n, float dt) {
  (void)bands; (void)n;
  if (dt <= 0) return;
  _t += dt;
  _wave += dt * _cfg.waveSpeed * 2.0f * (float)M_PI;
  if (_wave > 1000.0f) _wave -= 2.0f * (float)M_PI * 159.0f;

  float target = 0;
  switch (_phase) {
    case BROWSING:   target = 0; break;
    case CONNECTING: target = _cfg.connectMax * (1.0f - expf(-_t / _cfg.connectTau)); break;
    case CONNECTED:  target = _cfg.connectedLvl; break;
    case PLAYING:    target = 1.03f; break;                           // a bit over, so it really reaches the top
    case FAILED:     target = 0; break;
  }
  if (_phase == CONNECTED && _level > target) target = _level;        // never sink while waiting for audio
  // critically damped spring: smooth, no overshoot
  const float w = 2.0f * (float)M_PI * _cfg.fillHz;
  _vel += (w * w * (target - _level) - 2.0f * w * _vel) * dt;
  _level += _vel * dt;
  if (_level < 0) { _level = 0; if (_vel < 0) _vel = 0; }
  if (_level > 1) { _level = 1; if (_vel > 0) _vel = 0; }
  // slosh: damped spring pulling the tilt back to flat
  const float ws = 2.0f * (float)M_PI * _cfg.sloshHz;
  _tiltV += (-ws * ws * _tilt - 2.0f * _cfg.sloshDamp * ws * _tiltV) * dt;
  _tilt += _tiltV * dt;
  if (_tilt > 3 * _cfg.slosh) _tilt = 3 * _cfg.slosh;
  if (_tilt < -3 * _cfg.slosh) _tilt = -3 * _cfg.slosh;

  if (_phase == PLAYING && _level >= 0.995f) { _hold += dt; if (_hold * 1000.0f >= _cfg.holdMs) _done = true; }
  if (_phase == FAILED && _t * 1000.0f >= _cfg.failMs) _done = true;
}

void TuneView::draw(Canvas& c) {
  // Liquid surface per column. The wobble fades out when the glass is empty or full.
  int16_t ys[SW];
  const float base = SW - fillHeight(_level, _cfg.areaFill);
  float s = fminf(_level, 1.0f - _level) * 6.0f; if (s > 1) s = 1;
  const float a = _cfg.waveAmp * s, k = 2.0f * (float)M_PI / _cfg.waveLen;
  for (int x = 0; x < SW; x++)
    ys[x] = (int16_t)lroundf(base + a * sinf(k * x + _wave) + 0.5f * a * sinf(1.9f * k * x - 1.7f * _wave)
                             - s * _tilt * (x - VIS_SCREEN_R) / (float)VIS_SCREEN_R);   // turn right: right side rises
  if (_level <= 0.001f) for (int x = 0; x < SW; x++) ys[x] = SW + _cfg.surfaceH;   // empty: no surface line
  drawGlass(c.getBuffer(), _mask.bits(), ys, { _cfg.bg, _cfg.text, _cfg.liquid, _cfg.surface, _cfg.surfaceH });
}

}
#endif
