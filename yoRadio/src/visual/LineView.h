#ifndef visual_lineview_h
#define visual_lineview_h
#include "View.h"
#include "visualconfig.h"

namespace visual {

struct LineConfig {
  const char* label    = "line";
  ViewArea area        = { 0, 0, 2 * VIS_SCREEN_R, 2 * VIS_SCREEN_R };   // screen rectangle
  uint8_t  thickness   = 3;        // px
  int16_t  baseY       = VIS_SCREEN_R;   // screen y where the line rests in silence
  int16_t  amplitude   = 95;       // px the line moves at full level
  bool     roundMask   = false;    // amplitude never leaves the round glass (ends pinned at the edge)
  bool     taper       = false;    // amplitude fades to 0 at both ends (sine)
  bool     edgeFade    = false;    // Siri-style bell: amplitude AND color fade out towards the edges,
                                   // so no flat pinned line ends are visible
  bool     mirror      = true;     // darker copy bumping downwards
  float    blur        = 0.5f;     // 0..1, blends each band with its neighbours (smoother shape)
  uint8_t  blurPasses  = 1;        // repeat the blend (2-3 = wide, flat, rounded curve)
  float    gamma       = 1.0f;     // level^gamma. <1 lifts quiet parts, flattens peaks relative to the rest
  float    softLimit   = 0.0f;     // >0: peaks are squashed above this level (soft knee) -> flattened tops
  bool     spring      = false;    // spring-damper motion per point instead of attack/release
  float    springHz    = 3.0f;     // spring speed (higher = livelier)
  float    damping     = 0.6f;     // <1 overshoots a little (flowing), 1 = no overshoot
  float    attackTau   = 0.06f;    // s, rise smoothing (same feel as the bars)
  float    releaseRate = 0.4f;     // full heights per second, linear fall like the bars (0 = use releaseTau)
  float    releaseTau  = 0.35f;    // s, exponential fall when releaseRate = 0
  uint16_t bg          = VIS_BG_COLOR;
  uint16_t color       = VIS_BAR_TOP_COLOR;
  uint16_t mirrorColor = VIS_BAR_BOT_COLOR;
};

/*  A smooth line across the screen bumping up with the bands, optionally with a
    mirrored copy bumping down. The round glass does the masking. */
class LineView : public View {
  public:
    explicit LineView(const LineConfig& cfg = LineConfig()) : _cfg(cfg) {}
    const char* name() const override { return _cfg.label; }
    ViewArea area() const override { return _cfg.area; }
    void begin(const ViewArea& area) override;
    void update(const float* bands, uint8_t n, float dt) override;
    void draw(Canvas& c) override;
  private:
    LineConfig _cfg;
    ViewArea   _area {0, 0, 0, 0};
    uint8_t    _n = 0;
    float      _lvl[VIS_BANDS_MAX] = {};    // smoothed band levels 0..1
    float      _vel[VIS_BANDS_MAX] = {};    // spring velocity per point
    uint16_t   _colUp[2 * VIS_SCREEN_R];    // line color per column (edge fade)
    uint16_t   _colDn[2 * VIS_SCREEN_R];
    uint8_t    _amp[2 * VIS_SCREEN_R];      // max displacement per column
};

}
#endif
