#include <EEPROM.h>

#define EEPROM_SIZE 512  // Allocate EEPROM space (adjust as needed)

void writeEEPROMByte(int address, byte value) {
  EEPROM.begin(EEPROM_SIZE);  // Initialize EEPROM
  EEPROM.write(address, value);  // Write a single byte
  EEPROM.commit();  // Save changes
  EEPROM.end();  // Release memory
}

uint8_t readEEPROMByte(int address) {
  EEPROM.begin(EEPROM_SIZE);  // Initialize EEPROM
  byte value = EEPROM.read(address);  // Read a single byte
  EEPROM.end();  // Release memory
  return value;
}
