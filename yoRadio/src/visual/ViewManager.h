#ifndef visual_viewmanager_h
#define visual_viewmanager_h
#include "View.h"
#include "TuneView.h"
#include "Spectrum.h"
#include "visualconfig.h"

namespace visual {

/*  Owns the canvas, the spectrum and the registered views.
    tick() runs on the display task; everything here is core 0 only. */
class ViewManager {
  public:
    static constexpr uint8_t MAX_VIEWS = 8;
    void begin();
    uint8_t add(View* v);                 // returns the view index
    void show(uint8_t idx);
    void next();
    uint8_t current() const { return _cur; }
    const char* name(uint8_t idx) const { return idx < _count ? _views[idx]->name() : ""; }
    uint8_t count() const { return _count; }
    int find(const char* name) const;     // view index by name(), -1 if not registered
    void invalidate() { _fullRedraw = true; }   // repaint the whole screen next tick
    // Station-change overlay (driven by Tuner). Shows on top of the current view, which resumes when done.
    void tune(const char* stationName, uint16_t idx = 0, uint16_t count = 0, int8_t dir = 0);
    void tunePhase(TuneView::Phase p);
    void endTune();
    bool tuning() const { return _tuning; }
    void tick();
  private:
    View*    _views[MAX_VIEWS] = {};
    uint8_t  _count = 0, _cur = 0;
    bool     _begun = false, _fullRedraw = true, _viewStarted = false, _tuning = false;
    Canvas*  _canvas = nullptr;
    ViewArea _area {0, 0, 0, 0};
    bool     _startView(View* v);
    Spectrum _spectrum;
    float    _bands[VIS_BANDS_MAX] = {};
    uint32_t _lastFrameMs = 0, _lastAudioMs = 0, _shownMs = 0;
    uint32_t _statFrames = 0, _statBusyUs = 0, _statStartMs = 0;
};

extern ViewManager views;

}
#endif
