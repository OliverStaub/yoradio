#include "visualconfig.h"
#if VISUAL_PLAYER
#include <math.h>
#include <string.h>
#include "LiquidView.h"
#include "Arduino.h"
#include "Tuner.h"
#include "../core/config.h"

namespace visual {

static constexpr int SW = 2 * VIS_SCREEN_R;

void LiquidView::begin(const ViewArea& area) {
  (void)area;
  for (int i = 0; i < VIS_BANDS_MAX; i++) _lvl[i] = _vel[i] = 0;
  _base = SW - fillHeight(_cfg.level, _cfg.areaFill);       // fixed level: compute once
  for (int x = 0; x < SW; x++) {                             // Siri bell, same as LineView's edgeFade
    float a = 1.0f;
    if (_cfg.edgeFade) { const float K = 4.0f, u = 4.0f * (x + 0.5f) / SW - 2.0f; a = powf(K / (K + u * u * u * u), K); }
    _att[x] = (uint8_t)(a * 255.0f);
  }
  _shown[0] = 0;                                             // re-layout the name
  _seenChanges = stationChanges() - 1;                       // force a name check on the first frame
  _loud = VIS_TARGET_LEVEL;
}

void LiquidView::update(const float* bands, uint8_t n, float dt) {
  if (dt <= 0) return;
  // Station name: config.station.name is written by the player (core 1) when a station loads.
  // Compare only after a station change (counter from Tuner's player hook), plus once a second for
  // renames without one (MQTT remote URL / ICY station name). A torn read is fixed by the next check.
  if (_cfg.showName) {
    const uint32_t ch = stationChanges(), now = millis();
    if (ch != _seenChanges || now - _nameCheckMs >= 1000) {
      _nameCheckMs = now;
      if (strncmp(_shown, config.station.name, sizeof(_shown) - 1) != 0) {
        strlcpy(_shown, config.station.name, sizeof(_shown));
        _mask.layout(_shown, _cfg.margin, _cfg.textY);
      } else _seenChanges = ch;                              // same name twice in a row = settled
    }
  }
  _wave += dt * _cfg.waveSpeed * 2.0f * (float)M_PI;
  if (_wave > 1000.0f) _wave -= 2.0f * (float)M_PI * 159.0f;
  if (!_cfg.showLiquid) return;

  // Same shaping and spring as LineView ("wave"): gamma, soft knee, neighbour blur, damped spring.
  _n = n > VIS_BANDS_MAX ? VIS_BANDS_MAX : n;
  if (_cfg.breathe != 0 && _n) {                             // smoothed loudness around the auto-gain target
    float m = 0; for (int i = 0; i < _n; i++) m += bands[i];
    _loud += (m / _n - _loud) * (1.0f - expf(-dt / _cfg.breatheTau));
  }
  float tgt[VIS_BANDS_MAX], tmp[VIS_BANDS_MAX];
  for (int i = 0; i < _n; i++) {
    float v = _cfg.gamma != 1.0f ? powf(bands[i], _cfg.gamma) : bands[i];
    if (_cfg.softLimit > 0 && v > _cfg.softLimit) {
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
  const float w = 2.0f * (float)M_PI * _cfg.springHz;
  for (int i = 0; i < _n; i++) {
    _vel[i] += (w * w * (tgt[i] - _lvl[i]) - 2.0f * _cfg.damping * w * _vel[i]) * dt;
    _lvl[i] += _vel[i] * dt;
    if (_lvl[i] < -0.1f) { _lvl[i] = -0.1f; _vel[i] = 0; }
    if (_lvl[i] > 1.1f)  { _lvl[i] = 1.1f;  _vel[i] = 0; }
  }
}

void LiquidView::draw(Canvas& c) {
  int16_t ys[SW];
  if (!_cfg.showLiquid) {
    for (int x = 0; x < SW; x++) ys[x] = SW + _cfg.surfaceH;          // no liquid anywhere
  } else {
    const float a = _cfg.waveAmp, k = 2.0f * (float)M_PI / _cfg.waveLen;
    const float base = _base - (_loud - VIS_TARGET_LEVEL) * _cfg.breathe;   // auto gain keeps the long-term mean at the target
    for (int x = 0; x < SW; x++) {
      float lvl = 0;
      if (_n >= 2) {                                                   // cosine-smoothed between band points
        float pos = (float)x * (_n - 1) / (SW - 1);
        int i = (int)pos; if (i >= _n - 1) i = _n - 2;
        float f = (1.0f - cosf((pos - i) * (float)M_PI)) * 0.5f;
        lvl = _lvl[i] * (1.0f - f) + _lvl[i + 1] * f;
      }
      float bump = lvl * _cfg.amplitude * _att[x] / 255.0f;
      ys[x] = (int16_t)lroundf(base - bump + a * sinf(k * x + _wave) + 0.5f * a * sinf(1.9f * k * x - 1.7f * _wave));
    }
  }
  drawGlass(c.getBuffer(), _cfg.showName ? _mask.bits() : nullptr, ys,
            { _cfg.bg, _cfg.text, _cfg.liquid, _cfg.surface, _cfg.surfaceH });
}

}
#endif

//todo kata: breathe only looks at the mean level. Try the bass bands only (first quarter of `bands`)
//           so the liquid lifts on the kick drum, and compare in the lab (drawLiquid in visualizer-lab.html).
