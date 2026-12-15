#include "visualconfig.h"
#if VISUAL_PLAYER
#include "Arduino.h"
#include <string.h>
#include "ViewManager.h"
#include "BarsView.h"
#include "LineView.h"
#include "PillsView.h"
#include "LiquidView.h"
#include "TuneView.h"
#include "../core/player.h"

namespace visual {

ViewManager views;

/*  View instances. Register new views below in begin(). */
static LineConfig waveCfg() {        // flowing: springs, wide rounded curve, ends fade out (no pinned tips)
  LineConfig c;
  c.label = "wave";                  // tuned in tools/visualizer-lab.html (2026-12-07)
  c.baseY = 117; c.amplitude = 105;
  c.edgeFade = true; c.roundMask = true;
  c.spring = true; c.springHz = 1.8f; c.damping = 0.55f;
  c.blur = 0.6f; c.blurPasses = 2; c.gamma = 0.8f; c.softLimit = 0.6f;
  c.color = 0xAFF6;                  // #A8FFB4 oscilloscope phosphor green (pale core)
  c.mirrorColor = 0x3F0D;            // #39E26A oscilloscope phosphor green
  return c;
}
static BarsConfig barsCfg() {        // same greens as wave and pills
  BarsConfig c;
  c.barTop = 0xAFF6;                 // #A8FFB4 (tops)
  c.barBottom = 0x3F0D;              // #39E26A (bottoms)
  c.cap = 0xAFF6;                    // #A8FFB4 (flying tips)
  return c;
}
static BarsView s_bars(barsCfg());
static LineView s_wave(waveCfg());
static PillsView s_pills;            // iOS-style 5 bars, defaults in PillsConfig (tuned in the lab)
static LiquidConfig nameCfg() {      // just the playing station's name, like the tune screen
  LiquidConfig c; c.label = "name"; c.showLiquid = false;
  return c;
}
static LiquidConfig nameLiquidCfg() {  // name + the tune screen's liquid, its surface moves with the music
  LiquidConfig c; c.label = "name+liquid";
  return c;
}
static LiquidConfig liquidCfg() {    // only the liquid, a bit fuller and livelier
  LiquidConfig c; c.label = "liquid"; c.showName = false; c.level = 0.4f; c.amplitude = 80.0f;
  return c;
}
static LiquidView s_name(nameCfg());
static LiquidView s_nameLiquid(nameLiquidCfg());
static LiquidView s_liquid(liquidCfg());
static TuneView s_tune;              // station-change overlay, not in the button cycle

void ViewManager::begin() {
  if (_begun) return;
  _begun = true;
  dsp.setSPISpeed(VIS_SPI_HZ);            // pushing frames is the bottleneck, not the CPU
  _spectrum.begin();
  // Order = knob button order. The first one shows after boot.
  add(&s_wave);
  add(&s_pills);
  add(&s_bars);
  add(&s_name);
  add(&s_nameLiquid);
  add(&s_liquid);
}

void ViewManager::tune(const char* stationName, uint16_t idx, uint16_t count, int8_t dir) {
  s_tune.setStation(stationName, idx, count, dir);
  if (!_tuning) {
    _tuning = true;
    _viewStarted = false;
    _fullRedraw = true;
  }
}

void ViewManager::tunePhase(TuneView::Phase p) { s_tune.setPhase(p); }

void ViewManager::endTune() {
  if (!_tuning) return;
  _tuning = false;
  _viewStarted = false;
  _fullRedraw = true;
  _shownMs = millis();
}

uint8_t ViewManager::add(View* v) {
  if (_count >= MAX_VIEWS) return _count - 1;
  _views[_count] = v;
  return _count++;
}

void ViewManager::show(uint8_t idx) {
  if (idx >= _count) return;
  _tuning = false;
  _cur = idx;
  _viewStarted = false;
  _fullRedraw = true;
  _shownMs = millis();
  Serial.printf("[visual] view -> %s\n", _views[idx]->name());
}

int ViewManager::find(const char* name) const {
  for (uint8_t i = 0; i < _count; i++) if (strcmp(_views[i]->name(), name) == 0) return i;
  return -1;
}

void ViewManager::next() { if (_count) show((_cur + 1) % _count); }

// Each view picks its own screen rectangle; the canvas is reallocated only when the size changes.
bool ViewManager::_startView(View* v) {
  _area = v->area();
  if (!_canvas || _canvas->width() != _area.w || _canvas->height() != _area.h) {
    delete _canvas;
    _canvas = new Canvas(_area.w, _area.h);   // up to 115 KB -> lands in PSRAM
    if (!_canvas->getBuffer()) { Serial.println("[visual] canvas alloc failed"); return false; }
  }
  v->begin(_area);
  return true;
}

void ViewManager::tick() {
  if (!_count) return;
  const uint32_t now = millis();
  const uint32_t dtMs = now - _lastFrameMs;
  if (!_fullRedraw && dtMs < 1000 / VISUAL_FPS) return;
  const uint32_t t0 = micros();

#if VISUAL_CYCLE_S > 0
  if (_shownMs == 0) _shownMs = now;
  if (_count > 1 && !_tuning && now - _shownMs >= VISUAL_CYCLE_S * 1000UL) next();
#endif

  if (_tuning && s_tune.done()) endTune();
  View* v = _tuning ? (View*)&s_tune : _views[_cur];
  if (!_viewStarted) { if (!_startView(v)) return; _viewStarted = true; }
  if (_fullRedraw) { dsp.fillScreen(VIS_BG_COLOR); _fullRedraw = false; }

  // New audio -> fresh bands. Silence or stopped -> zeros, so towers fall.
  if (_spectrum.compute(_bands, VIS_BANDS)) _lastAudioMs = now;
  else if (!player.isRunning() || now - _lastAudioMs > 150)
    for (int i = 0; i < VIS_BANDS; i++) _bands[i] = 0.0f;

  float dt = (_lastFrameMs == 0 || dtMs > 200) ? 1.0f / VISUAL_FPS : dtMs / 1000.0f;
  _lastFrameMs = now;
  v->update(_bands, VIS_BANDS, dt);
  v->draw(*_canvas);

  dsp.startWrite();
  dsp.setAddrWindow(_area.x, _area.y, _area.w, _area.h);
  dsp.writePixels((uint16_t*)_canvas->getBuffer(), (uint32_t)_area.w * _area.h);
  dsp.endWrite();

#if VISUAL_STATS_LOG
  _statBusyUs += micros() - t0;
  _statFrames++;
  if (_statStartMs == 0) _statStartMs = now;
  if (now - _statStartMs >= 5000) {
    Serial.printf("[visual] view=%s fps=%.1f ms/frame=%.1f\n", v->name(),
                  _statFrames * 1000.0f / (now - _statStartMs),
                  _statBusyUs / 1000.0f / _statFrames);
    _statFrames = _statBusyUs = 0;
    _statStartMs = now;
  }
#else
  (void)t0;
#endif
}

}
#endif
