#ifndef visual_glass_h
#define visual_glass_h
#include <stdint.h>
#include "View.h"
#include "visualconfig.h"

/*  Shared by the "glass" screens (TuneView, LiquidView): station name as a 1-bit mask,
    and a liquid that covers the round screen from the bottom. Text inside the liquid turns
    background-colored, so it stays readable. */
namespace visual {

// Station name laid out for the round 240x240 screen: FreeSansBold 18pt on up to 2 lines,
// else 12pt on up to 3; ä/ö/ü get hand-drawn dots. Optional small "idx / count" line below.
class NameMask {
  public:
    void layout(const char* utf8, uint8_t margin, int8_t textY, uint16_t idx = 0, uint16_t count = 0);
    const uint8_t* bits() const;           // row-major, 1 bit per pixel, MSB first. nullptr = no text
  private:
    GFXcanvas1* _mask = nullptr;
    bool        _empty = true;
};

// Liquid height (px from the bottom) for a level 0..1. area = level is the share of the circle's
// area (so 10 % isn't a thin sliver at the round bottom), else the share of its height.
float fillHeight(float level, bool area);

struct GlassStyle { uint16_t bg, text, liquid, surface; uint8_t surfaceH; };

// One pass over the full screen. ys[x] = liquid surface y per column (>= 240 + surfaceH: no liquid).
void drawGlass(uint16_t* buf, const uint8_t* mask, const int16_t* ys, const GlassStyle& st);

}
#endif
