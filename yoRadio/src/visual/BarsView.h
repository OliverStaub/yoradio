#ifndef visual_barsview_h
#define visual_barsview_h
#include "View.h"
#include "visualconfig.h"

namespace visual {

struct BarsConfig {
  const char* label    = "bars";   // name shown in the serial log
  uint8_t  bars        = VIS_BANDS;
  uint8_t  gap         = 2;        // px between towers
  uint8_t  spanW       = 216;      // px, total width used by all towers (screen is 240)
  uint8_t  capH        = 2;        // tip height
  uint8_t  capGap      = 2;        // px between tower top and resting tip
  uint8_t  maskMargin  = 3;        // keep away from the round edge
  float    attackTau   = 0.06f;    // s, how fast towers rise (smaller = snappier/nervous)
  float    releaseSpd  = 90.0f;    // px/s, how fast towers fall
  float    capHold     = 0.35f;    // s, tip hangs at its peak before dropping
  float    gravity     = 500.0f;   // px/s^2, tip fall
  float    kickVel     = 1800.0f;  // px/s, tower speed that throws the tip off (~140 px jump in one frame)
  float    kickGain    = 0.35f;    // launch speed = tower speed * kickGain
  float    kickCooldown= 4.0f;     // s, a tower can throw its tip at most once per this time
  uint16_t bg          = VIS_BG_COLOR;
  uint16_t barTop      = VIS_BAR_TOP_COLOR;
  uint16_t barBottom   = VIS_BAR_BOT_COLOR;
  uint16_t cap         = VIS_CAP_COLOR;
};

/*  Spectrum towers with tips that ride on top, get thrown up on hard hits,
    hang for a moment and fall back under gravity. */
class BarsView : public View {
  public:
    explicit BarsView(const BarsConfig& cfg = BarsConfig()) : _cfg(cfg) {}
    const char* name() const override { return _cfg.label; }
    // Whole screen: every tower stands on the circle's bottom edge and can reach its top edge.
    ViewArea area() const override { return { 0, 0, 2 * VIS_SCREEN_R, 2 * VIS_SCREEN_R }; }
    void begin(const ViewArea& area) override;
    void update(const float* bands, uint8_t n, float dt) override;
    void draw(Canvas& c) override;
  private:
    struct Bar { float h, prevH, capY, capV, hold, cool; int16_t x, floor, maxH; };   // floor = canvas y of the tower's bottom
    BarsConfig _cfg;
    ViewArea   _area {0, 0, 0, 0};
    uint8_t    _n = 0;
    uint8_t    _barW = 1;
    Bar        _bar[VIS_BANDS_MAX];
    uint16_t   _grad[256];              // color by height (px from bottom), clamped
};

}
#endif
