#ifndef visual_visualwidget_h
#define visual_visualwidget_h
#include "visualconfig.h"
#if VISUAL_PLAYER
#include "../displays/dspcore.h"
#include "../displays/widgets/widgets.h"
#include "ViewManager.h"

/*  Adapter so the view system lives inside yoRadio's Pager/Page/Widget loop. */
class VisualWidget : public Widget {
  public:
    VisualWidget() { _active = false; _locked = false; visual::views.begin(); }
    void loop() override { if (_active && !_locked) visual::views.tick(); }
  protected:
    void _draw() override { visual::views.invalidate(); }   // page became visible
    void _clear() override {}
};

#endif
#endif
