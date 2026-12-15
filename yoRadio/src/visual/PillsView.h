#ifndef visual_pillsview_h
#define visual_pillsview_h
#include "View.h"
#include "visualconfig.h"

namespace visual {

struct PillsConfig {
  const char* label  = "pills";
  uint8_t  count     = 5;          // pills, odd only (even counts round up, max 15): one pill sits on the centre line
  uint8_t  width     = 14;         // px per pill (round caps = width / 2)
  uint8_t  gap       = 10;         // px between pills
  uint8_t  minH      = 14;         // px in silence (= width: a round dot)
  uint8_t  maxH      = 110;        // px at full level
  int16_t  centerY   = VIS_SCREEN_R;   // screen y the pills grow from (up and down)
  float    gamma     = 0.9f;       // level^gamma
  float    softLimit = 0.0f;       // >0: squash peaks above this level
  float    springHz  = 3.5f;       // motion speed
  float    damping   = 0.45f;      // <1 bounces a little, like the iOS bars
  bool     gradient  = false;      // true: tips fade to `tip`, centre stays `color`
  bool     bassCenter = false;     // true: bass pill in the middle, higher groups alternate outwards (3-1-0-2-4)
  uint16_t bg        = VIS_BG_COLOR;
  uint16_t color     = 0xAFF6;     // #A8FFB4 (wave line color)
  uint16_t tip       = 0x3F0D;     // #39E26A (wave mirror color), only with gradient
};

/*  iOS "Now Playing" style: a few rounded bars, centred, growing up and down with the music.
    The 24 spectrum bands are grouped into `count` groups (loudest band of each group). */
class PillsView : public View {
  public:
    explicit PillsView(const PillsConfig& cfg = PillsConfig()) : _cfg(cfg) {}
    const char* name() const override { return _cfg.label; }
    ViewArea area() const override;      // just the pills' bounding box: small push, high fps
    void begin(const ViewArea& area) override;
    void update(const float* bands, uint8_t n, float dt) override;
    void draw(Canvas& c) override;
  private:
    static constexpr uint8_t MAXP = 15;
    uint8_t _count() const;              // count rounded up to odd, capped at MAXP
    uint8_t _slot(uint8_t group) const;  // screen position (0 = left) of a band group
    PillsConfig _cfg;
    ViewArea    _area {0, 0, 0, 0};
    float       _lvl[MAXP] = {}, _vel[MAXP] = {};
    uint8_t     _slots[MAXP] = {};       // screen slot per group, filled in begin()
};

}
#endif
