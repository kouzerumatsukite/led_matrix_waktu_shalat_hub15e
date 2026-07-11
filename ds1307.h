#ifndef TIMEKEEPER_H
#define TIMEKEEPER_H

#include <time.h>
#include <Wire.h>

class DS1307 {
  bool _connected = false;
public:
  DS1307(uint8_t address = 0x68) : _address(address) {}

  bool isConnected() {
    Wire.beginTransmission(_address);
    return (Wire.endTransmission() == 0);
  }  

  bool begin(int sda, int scl) {
    Wire.setTimeout(200); // Set timeout to 200ms (1 second)
    Wire.begin(sda, scl);
    return isConnected();
  }

  void setTime(uint8_t second, uint8_t minute, uint8_t hour, uint8_t dayOfWeek, uint8_t day, uint8_t month, uint16_t year) {
    Wire.beginTransmission(_address);
    Wire.write(0x00); // Start at register 0x00
    Wire.write(decToBcd(second));
    Wire.write(decToBcd(minute));
    Wire.write(decToBcd(hour));
    Wire.write(decToBcd(dayOfWeek));
    Wire.write(decToBcd(day));
    Wire.write(decToBcd(month));
    Wire.write(decToBcd(year - 2000)); // Convert to 2-digit year
    Wire.endTransmission();
  }

  void getTime(uint8_t &second, uint8_t &minute, uint8_t &hour, uint8_t &dayOfWeek, uint8_t &day, uint8_t &month, uint16_t &year) {
    Wire.beginTransmission(_address);
    Wire.write(0x00); // Start at register 0x00
    Wire.endTransmission();

    Wire.requestFrom(_address, (uint8_t)7);
    second = bcdToDec(Wire.read() & 0x7F);
    minute = bcdToDec(Wire.read());
    hour = bcdToDec(Wire.read() & 0x3F);
    dayOfWeek = bcdToDec(Wire.read());
    day = bcdToDec(Wire.read());
    month = bcdToDec(Wire.read());
    year = 2000 + bcdToDec(Wire.read());
  }

  uint64_t getUnixTime() {
    uint8_t second, minute, hour, dayOfWeek, day, month;
    uint16_t year;
    getTime(second, minute, hour, dayOfWeek, day, month, year);

    struct tm t;
    t.tm_sec = second;
    t.tm_min = minute;
    t.tm_hour = hour;
    t.tm_mday = day;
    t.tm_mon = month - 1; // tm_mon is 0-based
    t.tm_year = year - 1900; // tm_year is years since 1900
    t.tm_isdst = -1; // No daylight saving time

    return mktime(&t);
  }

  void setUnixTime(uint64_t unixTime) {
    struct tm *t = localtime((time_t *)&unixTime);
    setTime(t->tm_sec, t->tm_min, t->tm_hour, t->tm_wday, t->tm_mday, t->tm_mon + 1, t->tm_year + 1900);
  }

private:
  uint8_t _address;

  uint8_t decToBcd(uint8_t val) {
    return ((val / 10 * 16) + (val % 10));
  }

  uint8_t bcdToDec(uint8_t val) {
    return ((val / 16 * 10) + (val % 16));
  }
};

#endif // TIMEKEEPER_H