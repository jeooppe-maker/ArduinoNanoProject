#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <config.h>
#include <ntc_table.h>

const int thermistorPin = A0;

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

void setup()
{
  Serial.begin(9600);
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C))
  {
    Serial.println("Display Not Found 0x3C");
    for (;;)
      ; // Якщо не знайдено дисплей — зупинка
  }
}

void loop()
{
  int analogValue = analogRead(thermistorPin);

  int value = analogValue;
  float measuredVoltage = value / maxValue * (maxVoltage - minVoltage) + minVoltage;
  float rNtc = measuredVoltage * r / (inputVoltage - measuredVoltage);
  float temperature = 1 / (log(rNtc / ntcR25) / ntcBeta + 1 / (273.15 + 25)) - 273.15;
  Serial.print("Temperature formula: ");
  Serial.print(temperature);
  Serial.println(" °C");

  // Використання таблиці (опір у кОм!)
  float tempTable = getTemperatureFromTable(rNtc);
  Serial.print("Temperature table: ");
  Serial.print(tempTable);
  Serial.println(" °C");

  display.clearDisplay();              // Очистка екрану
  display.setTextSize(1);              // Розмір тексту
  display.setTextColor(SSD1306_WHITE); // Білий колір
  display.setCursor(0,0);              // Початкова позиція
  display.print("TempF:");           // Вивід тексту
  display.print(temperature);           // Вивід тексту
  display.println(" C");

  display.setCursor(0,32);              // Початкова позиція
  display.print("TempT:");           // Вивід тексту
  display.print(tempTable);           // Вивід тексту
  display.println(" C");
  display.display();

  delay(1000);
}
