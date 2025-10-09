#include <Adafruit_NeoPixel.h>

#define PIN 6
#define NUMPIXELS 16
#define BUTTON_PIN 2

Adafruit_NeoPixel strip(NUMPIXELS, PIN, NEO_GRB + NEO_KHZ800);

// Базовий колір для простих ефектів
uint32_t color = strip.Color(250, 0, 0);

bool lastButtonState = HIGH;
int mode = 0;

unsigned long previousMillis = 0;
const unsigned long interval = 200;

int runnerIndex = 0;
bool evenPhase = true;
uint16_t rainbowHue = 0; // для ефекту "радуга"

// --- налаштування комети з накопиченням ---
const uint8_t HEAD_BRIGHT = 200;
const uint8_t BODY_BRIGHT = 150;
const uint8_t TAIL_BRIGHT = 80;

uint32_t headColor, bodyColor, tailColor;
uint8_t accumR[NUMPIXELS];          // накопичена яскравість правої частини
int cometStopIndex = NUMPIXELS - 1; // поточний "стоп" праворуч
int cometPos = 0;                   // позиція голови всередині [0..cometStopIndex]

inline uint8_t addClamp(uint8_t a, uint8_t b) {
  uint16_t s = (uint16_t)a + (uint16_t)b;
  return (s > 255) ? 255 : (uint8_t)s;
}

// --- сценарії як окремі функції ---
void effectEvenOdd() {
  Serial.println("1");
  strip.clear();
  for (int i = 0; i < NUMPIXELS; i++) {
    if ((i % 2 == 0 && evenPhase) || (i % 2 == 1 && !evenPhase)) {
      strip.setPixelColor(i, color);
    }
  }
  strip.show();
  evenPhase = !evenPhase;
}

void effectRunner() {
  Serial.println("2");
  strip.clear();
  strip.setPixelColor(runnerIndex, color);
  strip.show();
  runnerIndex++;
  if (runnerIndex >= NUMPIXELS) runnerIndex = 0;
}

void effectAllOn() {
  Serial.println("3");
  for (int i = 0; i < NUMPIXELS; i++) {
    strip.setPixelColor(i, color);
  }
  strip.show();
}

// --- новий ефект: РАДУГА ---
void effectRainbow() {
  Serial.println("4");
  for (int i = 0; i < NUMPIXELS; i++) {
    int pixelHue = rainbowHue + (i * 65536L / NUMPIXELS);
    strip.setPixelColor(i, strip.gamma32(strip.ColorHSV(pixelHue)));
  }
  strip.show();

  rainbowHue += 256*5; // швидкість зміни
  if (rainbowHue >= 65536) rainbowHue = 0;
}

// --- ефект "комета з накопиченням" (інкрементальний, без блокування) ---
void runCometAnimation() {
  Serial.println("5");
  // якщо все заповнено — просто показуємо накопичений стан
  if (cometStopIndex < 0) {
    for (int i = 0; i < NUMPIXELS; i++) {
      strip.setPixelColor(i, strip.Color(accumR[i], 0, 0));
    }
    strip.show();
    return;
  }

  // кадр: очистити і намалювати праву, закріплену частину з накопиченням
  strip.clear();
  for (int r = cometStopIndex + 1; r < NUMPIXELS; r++) {
    if (accumR[r] < BODY_BRIGHT) accumR[r] = BODY_BRIGHT; // базова "тілесна" яскравість
    strip.setPixelColor(r, strip.Color(accumR[r], 0, 0));
  }

  // рухомі сегменти в межах [0..cometStopIndex]
  int head = cometPos;
  int body = cometPos - 1;
  int tail = cometPos - 2;

  if (tail >= 0 && tail <= cometStopIndex) strip.setPixelColor(tail, tailColor);
  if (body >= 0 && body <= cometStopIndex) strip.setPixelColor(body, bodyColor);
  if (head <= cometStopIndex) strip.setPixelColor(head, headColor);

  strip.show();

  // перехід до наступної позиції
  cometPos++;

  // коли голова пройшла ліву частину — зіткнення на cometStopIndex і накопичення
  if (cometPos > cometStopIndex) {
    // базова яскравість тіла на зіткненому пікселі
    if (accumR[cometStopIndex] < BODY_BRIGHT) accumR[cometStopIndex] = BODY_BRIGHT;
    // накопичення внеску голови і хвоста
    accumR[cometStopIndex] = addClamp(accumR[cometStopIndex], HEAD_BRIGHT);
    accumR[cometStopIndex] = addClamp(accumR[cometStopIndex], TAIL_BRIGHT);

    // показати оновлений правий край (включно зі stopIndex)
    strip.clear();
    for (int r = cometStopIndex; r < NUMPIXELS; r++) {
      strip.setPixelColor(r, strip.Color(accumR[r], 0, 0));
    }
    strip.show();

    // перейти до наступного сегмента праворуч
    cometStopIndex--;
    cometPos = 0;
  }
}

// масив вказівників на функції
typedef void (*EffectFunc)();
EffectFunc effects[] = { effectEvenOdd, effectRunner, effectAllOn, effectRainbow, runCometAnimation };
const int numEffects = sizeof(effects) / sizeof(effects[0]);

void setup() {
  Serial.begin(115200);
  strip.begin();
  strip.show();
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  // ініціалізація кольорів комети
  headColor = strip.Color(HEAD_BRIGHT, 0, 0);
  bodyColor = strip.Color(BODY_BRIGHT, 0, 0);
  tailColor = strip.Color(TAIL_BRIGHT, 0, 0);

  // очистити накопичення
  for (int i = 0; i < NUMPIXELS; i++) accumR[i] = 0;

  // початкові стани анімації комети
  cometStopIndex = NUMPIXELS - 1;
  cometPos = 0;
}

void loop() {
  // кнопка
  bool buttonState = digitalRead(BUTTON_PIN);
  if (lastButtonState == HIGH && buttonState == LOW) {
    Serial.println("Button Pushed");
    mode++;
    if (mode >= numEffects) mode = 0;

    // // при перемиканні ефектів — перезапуск стану комети
    // if (mode == 4) { // індекс runCometAnimation
    //   cometStopIndex = NUMPIXELS - 1;
    //   cometPos = 0;
    //   for (int i = 0; i < NUMPIXELS; i++) accumR[i] = 0;
    // }
  }
  lastButtonState = buttonState;

  effects[mode](); // виклик потрібного ефекту

  delay(100); // загальна швидкість оновлення
}
