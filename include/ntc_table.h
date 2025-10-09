#ifndef NTC_TABLE_H
#define NTC_TABLE_H

struct NtcPoint {
  float temp;        // температура, °C
  float resistance;  // опір, кОм
};

extern const NtcPoint ntcTable[];
extern const int tableSize;

float getTemperatureFromTable(float rKOhm);
float getTemperatureFromTableInter(float rKOhm);

#endif // NTC_TABLE_H