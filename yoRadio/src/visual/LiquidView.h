#ifndef visual_liquidview_h
#define visual_liquidview_h
#include "View.h"
#include "Glass.h"
#include "visualconfig.h"

namespace visual {

/*  The tune screen's glass, but the liquid surface moves with the music, and the playing
    station's name is shown. One class, three looks: name only, name + liquid, liquid only.
    Tuned in tools/visualizer-lab.html (type "Liquid"). */
struct LiquidConfig {
  const char* label    = "liquid";
  bool     showName    = true;
  bool     showLiquid  = true;
  float    level       = 0.25f;    // resting liquid level 0..1
  bool     areaFill    = true;     // level = share of the round glass's area (else of its height)
  float    amplitude   = 60.0f;    // px the surface rises at full band level
  bool     edgeFade    = true;     // bumps fade out towards the sides (bell, like wave)
  float    breathe     = 0.0f;     // px: loud passages lift the whole level, quiet ones lower it (0 = off)
  float    breatheTau  = 1.5f;     // s, how slowly the level follows the loudness
  // band shaping + motion: the values tuned for "wave"
  float    gamma       = 0.8f;
  float    softLimit   = 0.6f;
  float    blur        = 0.6f;
  uint8_t  blurPasses  = 2;
  float    springHz    = 1.8f;
  float    damping     = 0.55f;
  // gentle surface wobble, always on (same as the tune screen)
  float    waveAmp     = 4.0f;
  float    waveLen     = 90.0f;
  float    waveSpeed   = 0.8f;
  uint8_t  surfaceH    = 2;
  uint8_t  margin      = 18;       // text: px to the glass edge
  int8_t   textY       = 0;        // text: offset from the centre
  uint16_t bg          = VIS_BG_COLOR;
  uint16_t text        = 0xAFF6;   // #A8FFB4
  uint16_t liquid      = 0x3F0D;   // #39E26A
  uint16_t surface     = 0xAFF6;   // #A8FFB4
};

class LiquidView : public View {
  public:
    explicit LiquidView(const LiquidConfig& cfg = LiquidConfig()) : _cfg(cfg) {}
    const char* name() const override { return _cfg.label; }
    ViewArea area() const override { return { 0, 0, 2 * VIS_SCREEN_R, 2 * VIS_SCREEN_R }; }
    void begin(const ViewArea& area) override;
    void update(const float* bands, uint8_t n, float dt) override;
    void draw(Canvas& c) override;
  private:
    LiquidConfig _cfg;
    NameMask     _mask;
    char         _shown[64] = {};            // station name currently laid out
    uint8_t      _n = 0;
    float        _lvl[VIS_BANDS_MAX] = {}, _vel[VIS_BANDS_MAX] = {};
    float        _wave = 0, _base = 0, _loud = VIS_TARGET_LEVEL;   // _loud: smoothed mean band level
    uint32_t     _seenChanges = 0, _nameCheckMs = 0;
    uint8_t      _att[2 * VIS_SCREEN_R];      // edge fade per column, 0..255
};

}
#endif
