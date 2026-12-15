#ifndef visualconfig_h
#define visualconfig_h
/*************************************************************************************
    Custom views ("visual" module). Every value can be overridden in myoptions.h.
    Data flow:  Audio decode (core 1) -> AudioTap ring -> Spectrum (FFT) -> ViewManager -> View -> Canvas -> SPI
*************************************************************************************/
#include "../core/options.h"

#ifndef VISUAL_PLAYER
  #define VISUAL_PLAYER       false     // true = our views replace yoRadio's player page
#endif
#ifndef VISUAL_FPS
  #define VISUAL_FPS          30        // frame cap. Lower it first if audio ever stutters
#endif
#ifndef VIS_SPI_HZ
  #define VIS_SPI_HZ          80000000  // display SPI clock. A full frame needs ~38 ms at 40 MHz. Drop to 40000000 if the picture glitches
#endif
#ifndef VISUAL_STATS_LOG
  #define VISUAL_STATS_LOG    true      // print "[visual] fps=.. ms/frame=.." every 5 s
#endif

/*  Canvas area on screen (only this rectangle is pushed each frame) */
#ifndef VIS_AREA_X
  #define VIS_AREA_X          20
#endif
#ifndef VIS_AREA_Y
  #define VIS_AREA_Y          10
#endif
#ifndef VIS_AREA_W
  #define VIS_AREA_W          200
#endif
#ifndef VIS_AREA_H
  #define VIS_AREA_H          176       // bars stand on the bottom edge (y = 186)
#endif
#ifndef VIS_SCREEN_R
  #define VIS_SCREEN_R        120       // round glass: center (R,R), radius R
#endif

/*  Audio tap + FFT */
#ifndef VIS_RING_SIZE
  #define VIS_RING_SIZE       2048      // mono samples, power of two, >= VIS_FFT_SIZE
#endif
#ifndef VIS_FFT_SIZE
  #define VIS_FFT_SIZE        512       // power of two. 512 @ 44.1 kHz = 86 Hz per bin
#endif
#ifndef VIS_BANDS
  #define VIS_BANDS           24        // number of towers
#endif
#define VIS_BANDS_MAX         64
#ifndef VIS_FMIN
  #define VIS_FMIN            40.0f     // Hz, lowest band edge
#endif
#ifndef VIS_FMAX
  #define VIS_FMAX            16000.0f  // Hz, highest band edge
#endif
#ifndef VIS_TILT_DB_OCT
  #define VIS_TILT_DB_OCT     3.0f      // boost highs (music has less energy up there)
#endif
/*  Auto gain: the long-term average loudness is always drawn at VIS_TARGET_LEVEL,
    so the picture looks the same for loud and quiet stations (tap is before the volume anyway). */
#ifndef VIS_TARGET_LEVEL
  #define VIS_TARGET_LEVEL    0.40f     // 0..1, where an "average" band sits (0.5 = middle)
#endif
#ifndef VIS_RANGE_DB
  #define VIS_RANGE_DB        30.0f     // dB above/below average that spans the full height
#endif
#ifndef VIS_AGC_SPEED
  #define VIS_AGC_SPEED       0.02f     // 0..1 per FFT frame, how fast the average follows (~2 s)
#endif
#ifndef VIS_MIN_AVG_DB
  #define VIS_MIN_AVG_DB      -60.0f    // don't blow up near-silence into full towers
#endif

/*  View switching */
#ifndef VISUAL_CYCLE_S
  #define VISUAL_CYCLE_S      20        // auto-switch to the next view every N s (0 = off)
#endif

/*  Knob (KY-040 rotary encoder, src/visual/Tuner.cpp). 255 = not connected.
    Read on the display task (core 0), so the screen keeps reacting while a station connects. */
#ifndef TUNE_ENC_CLK
  #define TUNE_ENC_CLK        255       // encoder A (CLK)
#endif
#ifndef TUNE_ENC_DT
  #define TUNE_ENC_DT         255       // encoder B (DT)
#endif
#ifndef TUNE_ENC_SW
  #define TUNE_ENC_SW         255       // push button, active low: next animation view
#endif
#ifndef TUNE_ENC_PWR
  #define TUNE_ENC_PWR        255       // GPIO driven HIGH as the module's "+" supply (255 = + is on 3V3)
#endif
#ifndef TUNE_ENC_STEPS
  #define TUNE_ENC_STEPS      4         // quadrature edges per detent. 2 if it takes two clicks per station
#endif
#ifndef TUNE_REVERSE
  #define TUNE_REVERSE        false     // true flips the turn direction
#endif
#ifndef TUNE_SETTLE_MS
  #define TUNE_SETTLE_MS      400       // knob must rest this long before the radio connects
#endif
#ifndef TUNE_HOLD_MS
  #define TUNE_HOLD_MS        500       // full glass stays this long before the animation comes back
#endif

/*  Colors (RGB565) */
#ifndef VIS_BG_COLOR
  #define VIS_BG_COLOR        0x0000    // black
#endif
#ifndef VIS_BAR_TOP_COLOR
  #define VIS_BAR_TOP_COLOR   0x7E9F    // light blue #7FD0FF (older: 0x2DBE blue-turquoise, 0x471A turquoise)
#endif
#ifndef VIS_BAR_BOT_COLOR
  #define VIS_BAR_BOT_COLOR   0x2BF7    // mid blue #2A7FB8 (bar bottoms, mirrored line)
#endif
#ifndef VIS_CAP_COLOR
  #define VIS_CAP_COLOR       0xDF9F    // almost white blue #D8F2FF
#endif

#endif
