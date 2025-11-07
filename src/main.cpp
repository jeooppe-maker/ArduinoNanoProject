#include <Adafruit_NeoPixel.h>

#define PIN 6
#define NUMPIXELS 18
#define BUTTON_PIN 3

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
const uint8_t BODY_BRIGHT = 50;
const uint8_t TAIL_BRIGHT = 3;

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


int cometPassCount = 0;       // лічильник проходів комети
bool cometAccumPhase = false; // чи включено накопичення
// unsigned long resetStart3 = 0;
// bool resetting3 = false;
const int NUM_COMETS = 3;       // кількість комет
int cometPositions[NUM_COMETS]; // позиції голів
int cometPassCount2 = 0;
bool cometAccumPhase2 = false;
unsigned long resetStart4 = 0;
bool resetting4 = false;


// const int NUM_COMETS = 3;       // кількість комет
int cometPositions3[NUM_COMETS]; // позиції голів
int cometPassCount3 = 0;        // кількість проходів
bool cometAccumPhase3 = false;  // чи включено накопичення
unsigned long resetStart3 = 0;
bool resetting3 = false;



void effectThreeCometsAfter10() {
  Serial.println("effectThreeCometsAfter10");

  if (resetting3) {
    if (millis() - resetStart3 >= 3000) {
      cometPassCount3 = 0;
      cometAccumPhase3 = false;
      resetting3 = false;
      cometStopIndex = NUMPIXELS - 1;
      for (int i = 0; i < NUM_COMETS; i++) {
        cometPositions3[i] = i * (NUMPIXELS / NUM_COMETS);
      }
      for (int i = 0; i < NUMPIXELS; i++) accumR[i] = 0;
    }
    return;
  }

  if (!cometAccumPhase3) {
    // --- перші 10 проходів: 3 комети без накопичення ---
    strip.clear();
    for (int c = 0; c < NUM_COMETS; c++) {
      int head = cometPositions3[c];
      int body = head - 1;
      int tail = head - 2;

      if (tail >= 0) strip.setPixelColor(tail, tailColor);
      if (body >= 0) strip.setPixelColor(body, bodyColor);
      if (head < NUMPIXELS) strip.setPixelColor(head, headColor);

      cometPositions3[c]++;
      if (cometPositions3[c] >= NUMPIXELS) cometPositions3[c] = 0;
    }
    strip.show();

    // рахуємо проходи по першій кометі
    if (cometPositions3[0] == 0) {
      cometPassCount3++;
      if (cometPassCount3 >= 10) {
        cometAccumPhase3 = true;
        cometStopIndex = NUMPIXELS - 1;
        for (int i = 0; i < NUMPIXELS; i++) accumR[i] = 0;
        for (int i = 0; i < NUM_COMETS; i++) cometPositions3[i] = 0;
      }
    }
  } else {
    // --- режим накопичення ---
    if (cometStopIndex < 0) {
      resetting3 = true;
      resetStart3 = millis();
      return;
    }

    strip.clear();
    for (int r = cometStopIndex + 1; r < NUMPIXELS; r++) {
      if (accumR[r] < BODY_BRIGHT) accumR[r] = BODY_BRIGHT;
      strip.setPixelColor(r, strip.Color(accumR[r], 0, 0));
    }

    for (int c = 0; c < NUM_COMETS; c++) {
      int head = cometPositions3[c];
      int body = head - 1;
      int tail = head - 2;

      if (tail >= 0 && tail <= cometStopIndex) strip.setPixelColor(tail, tailColor);
      if (body >= 0 && body <= cometStopIndex) strip.setPixelColor(body, bodyColor);
      if (head <= cometStopIndex) strip.setPixelColor(head, headColor);

      cometPositions3[c]++;
    }

    strip.show();

    // якщо всі голови пройшли stopIndex → накопичуємо
    bool allPassed = true;
    for (int c = 0; c < NUM_COMETS; c++) {
      if (cometPositions3[c] <= cometStopIndex) allPassed = false;
    }

    if (allPassed) {
      if (accumR[cometStopIndex] < BODY_BRIGHT) accumR[cometStopIndex] = BODY_BRIGHT;
      accumR[cometStopIndex] = addClamp(accumR[cometStopIndex], HEAD_BRIGHT);
      accumR[cometStopIndex] = addClamp(accumR[cometStopIndex], TAIL_BRIGHT);

      strip.clear();
      for (int r = cometStopIndex; r < NUMPIXELS; r++) {
        strip.setPixelColor(r, strip.Color(accumR[r], 0, 0));
      }
      strip.show();

      cometStopIndex--;
      for (int i = 0; i < NUM_COMETS; i++) cometPositions3[i] = 0;
    }
  }
}

// --- новий ефект: Multi Comets Fill (як effectThreeCometsAfter10) ---
int cometPositionsFill[NUM_COMETS]; 
int cometPassCountFill = 0;        
bool cometAccumPhaseFill = false;  
unsigned long resetStartFill = 0;
bool resettingFill = false;
int cometStopIndexFill = NUMPIXELS - 1;
uint8_t accumFill[NUMPIXELS];  

void initMultiCometsFill() {
  cometPassCountFill = 0;
  cometAccumPhaseFill = false;
  resettingFill = false;
  cometStopIndexFill = NUMPIXELS - 1;
  for (int i = 0; i < NUMPIXELS; i++) accumFill[i] = 0;
  for (int i = 0; i < NUM_COMETS; i++) {
    cometPositionsFill[i] = i * (NUMPIXELS / NUM_COMETS);
  }
}

void effectMultiCometsFill() {
  if (resettingFill) {
    if (millis() - resetStartFill >= 3000) {
      initMultiCometsFill();
    }
    return;
  }

  if (!cometAccumPhaseFill) {
    // --- перші 10 проходів: 3 комети без накопичення ---
    strip.clear();
    for (int c = 0; c < NUM_COMETS; c++) {
      int head = cometPositionsFill[c];
      int body = head - 1;
      int tail = head - 2;

      if (tail >= 0) strip.setPixelColor(tail, tailColor);
      if (body >= 0) strip.setPixelColor(body, bodyColor);
      if (head < NUMPIXELS) strip.setPixelColor(head, headColor);

      cometPositionsFill[c]++;
      if (cometPositionsFill[c] >= NUMPIXELS) cometPositionsFill[c] = 0;
    }
    strip.show();

    // рахуємо проходи по першій кометі
    if (cometPositionsFill[0] == 0) {
      cometPassCountFill++;
      if (cometPassCountFill >= 10) {
        cometAccumPhaseFill = true;
        cometStopIndexFill = NUMPIXELS - 1;
        for (int i = 0; i < NUMPIXELS; i++) accumFill[i] = 0;
        for (int i = 0; i < NUM_COMETS; i++) cometPositionsFill[i] = 0;
      }
    }
  } else {
    // --- режим накопичення ---
    if (cometStopIndexFill < 0) {
      resettingFill = true;
      resetStartFill = millis();
      return;
    }

    strip.clear();
    for (int r = cometStopIndexFill + 1; r < NUMPIXELS; r++) {
      if (accumFill[r] < BODY_BRIGHT) accumFill[r] = BODY_BRIGHT;
      strip.setPixelColor(r, strip.Color(accumFill[r], 0, 0));
    }

    for (int c = 0; c < NUM_COMETS; c++) {
      int head = cometPositionsFill[c];
      int body = head - 1;
      int tail = head - 2;

      if (tail >= 0 && tail <= cometStopIndexFill) strip.setPixelColor(tail, tailColor);
      if (body >= 0 && body <= cometStopIndexFill) strip.setPixelColor(body, bodyColor);
      if (head <= cometStopIndexFill) strip.setPixelColor(head, headColor);

      cometPositionsFill[c]++;
    }

    strip.show();

    // якщо всі голови пройшли stopIndex → накопичуємо
    bool allPassed = true;
    for (int c = 0; c < NUM_COMETS; c++) {
      if (cometPositionsFill[c] <= cometStopIndexFill) allPassed = false;
    }

    if (allPassed) {
      if (accumFill[cometStopIndexFill] < BODY_BRIGHT) accumFill[cometStopIndexFill] = BODY_BRIGHT;
      accumFill[cometStopIndexFill] = addClamp(accumFill[cometStopIndexFill], HEAD_BRIGHT);
      accumFill[cometStopIndexFill] = addClamp(accumFill[cometStopIndexFill], TAIL_BRIGHT);

      strip.clear();
      for (int r = cometStopIndexFill; r < NUMPIXELS; r++) {
        strip.setPixelColor(r, strip.Color(accumFill[r], 0, 0));
      }
      strip.show();

      cometStopIndexFill--;
      for (int i = 0; i < NUM_COMETS; i++) cometPositionsFill[i] = 0;
    }
  }
}
// =====================





// масив вказівників на функції
typedef void (*EffectFunc)();
EffectFunc effects[] = { 
    effectEvenOdd, 
    effectRunner, 
    effectAllOn,
    runCometAnimation,
    effectThreeCometsAfter10,
    effectMultiCometsFill   // <-- новий ефект
    // effectRainbow, 
    };
const int numEffects = sizeof(effects) / sizeof(effects[0]);

void setup() {
  Serial.begin(115200);
  strip.begin();
  strip.show();
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  // ініціалізація генератора випадкових чисел
  randomSeed(analogRead(A0)); // якщо A0 нічого не підключено – це дає "шум"
  

  // випадковий режим від 0 до 2 (наприклад, 3 режими)
  mode = random(0, numEffects);

  // ініціалізація кольорів комети
  headColor = strip.Color(HEAD_BRIGHT, 0, 0);
  bodyColor = strip.Color(BODY_BRIGHT, 0, 0);
  tailColor = strip.Color(TAIL_BRIGHT, 0, 0);

  // очистити накопичення
  for (int i = 0; i < NUMPIXELS; i++) accumR[i] = 0;
  // стартові позиції комет рівномірно по стрічці
  for (int i = 0; i < NUM_COMETS; i++) {
    cometPositions[i] = i * (NUMPIXELS / NUM_COMETS);
  }
  for (int i = 0; i < NUM_COMETS; i++) {
    cometPositions3[i] = i * (NUMPIXELS / NUM_COMETS); // рівномірний старт
  }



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
    if (mode == 3) { // індекс runCometAnimation
      cometStopIndex = NUMPIXELS - 1;
      cometPos = 0;
      for (int i = 0; i < NUMPIXELS; i++) accumR[i] = 0;
    }
    if (mode == 5) { // індекс effectMultiCometsFill
  initMultiCometsFill();
}

  }
  lastButtonState = buttonState;

  effects[mode](); // виклик потрібного ефекту

  delay(300); // загальна швидкість оновлення
}