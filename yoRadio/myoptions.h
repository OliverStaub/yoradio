#ifndef myoptions_h
#define myoptions_h

/*******************************************************
  Board:  ESP32-S3-DevKitC-1 v1.1, module ESP32-S3-WROOM-2 N32R16V
  DAC:    Adafruit PCM5102 I2S DAC (#6250)
  Display: 1.28" round 240x240 IPS, GC9A01, 4-wire SPI (AliExpress "1.28"TFT VER1.0")
  Wiring and GPIO map: ../docs/HARDWARE.md (keep both in sync!)
********************************************************/

#define L10N_LANGUAGE     EN

/*  Display (GC9A01). SCK/MOSI are the S3 default SPI pins (variant pins_arduino.h):
    SCK=GPIO12 (-> SCL, J1-18), MOSI=GPIO11 (-> SDA, J1-17). MISO=GPIO13 is claimed by SPI.begin(), leave unused. */
#define DSP_MODEL         DSP_GC9A01A
#define TFT_CS            10                /*  -> CS  (J1-16) */
#define TFT_DC            9                 /*  -> DC  (J1-15) */
#define TFT_RST           14                /*  -> RST (J1-20) */

/*  Custom views (src/visual, defaults + all tunables in src/visual/visualconfig.h).
    true = our full-screen spectrum bars replace yoRadio's player page. */
#define VISUAL_PLAYER     true
#define VIS_AGC_SPEED     0.016f            /*  tuned in tools/visualizer-lab.html */
#define VISUAL_CYCLE_S    0                 /*  views change only with the knob button */

/*  Knob: KY-040 rotary encoder (src/visual/Tuner.cpp). Turn = station, push = next view.
    Not yoRadio's ENC_BTNL/BTNR (that would turn the volume, read on the blocked core 1). */
#define TUNE_ENC_CLK      15                /*  -> CLK (J1-8)  */
#define TUNE_ENC_DT       16                /*  -> DT  (J1-9)  */
#define TUNE_ENC_SW       17                /*  -> SW  (J1-10) */
#define TUNE_ENC_PWR      18                /*  -> +   (J1-11), driven HIGH: both 3V3 pins are taken */

/*  I2S DAC (PCM5102)  */
#define I2S_DOUT          6                 /*  -> DAC DIN  (J1-6) */
#define I2S_BCLK          4                 /*  -> DAC BCK  (J1-4) */
#define I2S_LRC           5                 /*  -> DAC WSEL (J1-5) */
#define VS1053_CS         255               /*  no VS1053 */

/*  Onboard RGB LED: core variant says GPIO48, but v1.1 boards use GPIO38 (WS2812, not a plain LED).
    GPIO48 is 1.8V on the R16V module, so don't let yoRadio drive anything. */
#define USE_BUILTIN_LED   false
#define LED_BUILTIN_S3    255

/*  DAC mute. player.cpp writes MUTE_VAL while stopped and !MUTE_VAL while playing.
    PCM5102 MU low = muted, so MUTE_VAL must be LOW. */
#define MUTE_PIN          7                 /*  -> DAC MU   (J1-7) */
#define MUTE_VAL          LOW

#endif
