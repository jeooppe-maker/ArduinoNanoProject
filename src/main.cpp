#include <Arduino.h>
#include <config.h>
#include <ntc_table.h>

const int thermistorPin = A0;


void setup() {
  Serial.begin(9600); 
}

void loop() {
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
  
  delay(1000); 
}

