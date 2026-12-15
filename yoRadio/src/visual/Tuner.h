#ifndef visual_tuner_h
#define visual_tuner_h
#include <stdint.h>
#include "visualconfig.h"

namespace visual {

/*  The knob (KY-040 rotary encoder).
    Turn: every click shows the next/previous station name at once (TuneView overlay).
          When the knob rests TUNE_SETTLE_MS, the radio connects. The glass fills with real progress:
          connecting -> connected (player event) -> first decoded audio (AudioTap) -> full -> back to the view.
    Push: next animation view.
    loop() runs on the display task (core 0). It never blocks, so the screen keeps up even while
    core 1 hangs in connecttohost(). Stations are started via the player queue (thread-safe). */
class Tuner {
  public:
    void loop();
  private:
    enum State : uint8_t { ST_IDLE, ST_BROWSING, ST_CONNECTING, ST_CONNECTED };
    void        _begin();
    void        _wake();
    void        _onTurn(int32_t delta, uint32_t now);
    void        _onPress();
    void        _loadNames();
    const char* _name(uint16_t idx);
    bool     _begun = false;
    State    _state = ST_IDLE;
    uint16_t _pending = 0;                 // station shown on screen (1-based)
    uint32_t _turnMs = 0, _connMs = 0;
    int32_t  _lastDetents = 0;
    uint32_t _seenStarts = 0, _seenChanges = 0, _head = 0;
    uint8_t  _outstanding = 0;             // our PR_PLAY requests the player hasn't finished yet
    bool     _lastOk = false;
    bool     _btnRaw = false, _btnDown = false;
    uint32_t _btnMs = 0;
    uint32_t _saveMs = 0;                  // != 0: store the chosen view in NVS at this time
    char   (*_names)[48] = nullptr;        // station name cache (web playlist)
    uint16_t _nameCount = 0;
};

extern Tuner tuner;

// Finished play requests so far (any source, ok or failed). Cheap way to notice a new station.
uint32_t stationChanges();

}
#endif
