#include <Arduino.h>
#include <SoftwareSerial.h>

// Піни SoftwareSerial
#define E32_RX_PIN 2  // Arduino приймає дані від E32 (підключити до TX модуля)
#define E32_TX_PIN 3  // Arduino передає на E32 (підключити до RX модуля через дільник)

// Налаштування швидкості (поставте ту, що у вашому модулі)
const unsigned long E32_BAUD = 9600;
const unsigned long SERIAL_BAUD = 115200;

SoftwareSerial e32(E32_RX_PIN, E32_TX_PIN); // RX, TX

// Буфер для прийому рядків
String line = "";
const unsigned long LINE_TIMEOUT = 2000; // ms на формування рядка
unsigned long lastReceiveMillis = 0;

void setup() {
  Serial.begin(SERIAL_BAUD);
  while (!Serial) { /* чекаємо Serial (необхідно на деяких платах) */ }

  e32.begin(E32_BAUD);
  pinMode(E32_RX_PIN, INPUT);
  pinMode(E32_TX_PIN, OUTPUT);

  Serial.println("E32 receiver ready");
}

void loop() {
  // Читання байтів від E32
  while (e32.available()) {
    char c = (char)e32.read();
    lastReceiveMillis = millis();

    // Якщо приходить перевід рядка, оброблюємо повний рядок
    if (c == '\n') {
      line.trim(); // прибрати пробіли і \r
      if (line.length() > 0) {
        processLine(line);
      }
      line = "";
    } else {
      line += c;
      // запобігаємо надто довгим рядкам
      if (line.length() > 200) {
        line = line.substring(line.length() - 200);
      }
    }
  }

  // Якщо дані перестали надходити і є накопичений фрагмент — обробка по таймауту
  if (line.length() > 0 && (millis() - lastReceiveMillis) > LINE_TIMEOUT) {
    line.trim();
    if (line.length() > 0) {
      processLine(line);
    }
    line = "";
  }

  // (Опціонально) переслати дані з USB Serial у E32
  if (Serial.available()) {
    String s = Serial.readStringUntil('\n');
    if (s.length() > 0) {
      s += '\n';
      e32.print(s);
    }
  }
}

// Функція обробки отриманих рядків
void processLine(const String &s) {
  // Вивід у монітор
  Serial.print("Received: ");
  Serial.println(s);

  // Приклад парсингу формату "TEMP:25.3;H:60"
  // Якщо ваші дані у іншому форматі — змініть парсинг під потрібний.
  if (s.startsWith("TEMP:")) {
    int sep = s.indexOf(';');
    String tempStr = (sep == -1) ? s.substring(5) : s.substring(5, sep);
    float temp = tempStr.toFloat();
    Serial.print("Parsed temperature: ");
    Serial.println(temp);
  } else if (s.startsWith("RAW:")) {
    // приклад необроблених даних
    Serial.print("Raw payload: ");
    Serial.println(s.substring(4));
  } else {
    // загальна обробка — просто вивести
    Serial.println("Unhandled format");
  }
}
