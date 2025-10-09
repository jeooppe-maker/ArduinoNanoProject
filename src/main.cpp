#include <Adafruit_NeoPixel.h>
#ifdef __AVR__
  #include <avr/power.h>
#endif
#define PIN        6
#define NUMPIXELS 16

Adafruit_NeoPixel pixels(NUMPIXELS, PIN, NEO_GRB + NEO_KHZ800);
#define DELAYVAL 500

void setup() {
#if defined(__AVR_ATtiny85__) && (F_CPU == 16000000)
  clock_prescale_set(clock_div_1);
#endif

  pixels.begin();
}

void loop() {
  const uint8_t BRIGHT = 10;

  for (int i = 0; i < NUMPIXELS; i++) {
    // 1) Вмикання: i, i-2, i-4, ...
    pixels.clear();
    for (int j = i; j >= 0; j -= 2) {
      pixels.setPixelColor(j, pixels.Color(0, 150, 0));
    }
    pixels.setBrightness(BRIGHT);
    pixels.show();
    delay(DELAYVAL);

    // Вимикання твєї самої групи
    for (int j = i; j >= 0; j -= 2) {
      pixels.setPixelColor(j, pixels.Color(0, 0, 0));
    }
    pixels.show();
    delay(DELAYVAL);
  }
}

