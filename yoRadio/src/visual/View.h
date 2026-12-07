#ifndef visual_view_h
#define visual_view_h
#include <stdint.h>
#include "../displays/dspcore.h"   // Canvas (= GFXcanvas16)
#include "visualconfig.h"

namespace visual {

struct ViewArea { int16_t x, y, w, h; };   // canvas position/size on screen

/*  One screen. To add a new one: subclass View, then register it in ViewManager::begin(). */
class View {
  public:
    virtual ~View() {}
    virtual const char* name() const = 0;
    // Screen rectangle this view draws into (smaller = faster push). Default: VIS_AREA_*.
    virtual ViewArea area() const { return { VIS_AREA_X, VIS_AREA_Y, VIS_AREA_W, VIS_AREA_H }; }
    // Called when the view becomes visible. Precompute layout here.
    virtual void begin(const ViewArea& area) {}
    // Advance animation. bands: n levels 0..1 (all 0 when silent). dt in seconds.
    virtual void update(const float* bands, uint8_t n, float dt) = 0;
    // Render the full frame into the canvas.
    virtual void draw(Canvas& c) = 0;
};

}
#endif
