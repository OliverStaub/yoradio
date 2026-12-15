#ifndef visual_tuneview_h
#define visual_tuneview_h
#include "View.h"
#include "visualconfig.h"

namespace visual {

/*  Station-change screen: the station name, and a glass that fills from the bottom while the
    stream connects. Text inside the liquid flips to the background color so it stays readable.
    Tuned in tools/visualizer-lab.html (type "Tune"). */
struct TuneConfig {
  const char* label     = "tune";
  uint8_t  margin       = 18;       // px between text and the round glass edge
  int8_t   textY        = 0;        // px, moves the text block up (<0) or down (>0) from the centre
  float    waveAmp      = 4.0f;     // px, liquid surface wobble (0 = flat)
  float    waveLen      = 90.0f;    // px, wavelength of the surface
  float    waveSpeed    = 0.8f;     // Hz, how fast the surface moves
  uint8_t  surfaceH     = 2;        // px, bright line on top of the liquid
  bool     areaFill     = true;     // level = share of the round glass's AREA (false: share of its height)
  float    slosh        = 10.0f;    // px at the glass edge: the surface tilts in the turn direction (0 = off)
  float    sloshHz      = 1.0f;     // slosh swing speed
  float    sloshDamp    = 0.15f;    // <1: swings a few times before it settles
  bool     showCount    = true;     // small "3 / 26" under the name
  float    fillHz       = 1.6f;     // speed of the liquid level (critically damped spring)
  float    connectTau   = 1.2f;     // s, rise while connecting: connectMax * (1 - e^(-t/tau))
  float    connectMax   = 0.70f;    // level the connect phase creeps towards
  float    connectedLvl = 0.85f;    // level once the stream is connected (waiting for audio)
  uint16_t holdMs       = TUNE_HOLD_MS;   // full glass stays this long, then the animation returns
  uint16_t failMs       = 1500;     // a failed station: drain, show the name this long, return
  uint16_t bg           = VIS_BG_COLOR;
  uint16_t text         = 0xAFF6;   // #A8FFB4 (wave line color)
  uint16_t liquid       = 0x3F0D;   // #39E26A (wave mirror color)
  uint16_t surface      = 0xAFF6;   // #A8FFB4
};

class TuneView : public View {
  public:
    enum Phase : uint8_t { BROWSING, CONNECTING, CONNECTED, PLAYING, FAILED };
    explicit TuneView(const TuneConfig& cfg = TuneConfig()) : _cfg(cfg) {}
    const char* name() const override { return _cfg.label; }
    ViewArea area() const override { return { 0, 0, 2 * VIS_SCREEN_R, 2 * VIS_SCREEN_R }; }
    void begin(const ViewArea& area) override;
    void update(const float* bands, uint8_t n, float dt) override;
    void draw(Canvas& c) override;

    // New click: new name, glass drains and starts over. dir = +1/-1 turn direction (slosh).
    void setStation(const char* name, uint16_t idx = 0, uint16_t count = 0, int8_t dir = 0);
    void setPhase(Phase p);
    Phase phase() const { return _phase; }
    bool done() const { return _done; }
  private:
    void _layout(const char* utf8, uint16_t idx, uint16_t count);
    TuneConfig  _cfg;
    GFXcanvas1* _mask = nullptr;         // 1 bit per pixel: station name
    Phase       _phase = BROWSING;
    float       _t = 0, _level = 0, _vel = 0, _wave = 0, _hold = 0;
    float       _tilt = 0, _tiltV = 0;   // slosh: surface tilt in px at the glass edge
    bool        _done = false;
};

}
#endif
