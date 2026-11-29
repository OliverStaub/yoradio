#ifndef myoptions_h
#define myoptions_h

/*******************************************************
  Board:  ESP32-S3-DevKitC-1 v1.1, module ESP32-S3-WROOM-2 N32R16V
  DAC:    Adafruit PCM5102 I2S DAC (#6250)
  Wiring and GPIO map: ../docs/HARDWARE.md (keep both in sync!)
********************************************************/

#define L10N_LANGUAGE     EN
#define DSP_MODEL         DSP_DUMMY         /*  no display yet */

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
