#include "lib/ps2dev/ps2dev.h"
#include "lib/ps2dev/ps2dev.cpp"

const uint8_t rowPins[] = {7, 6, 5, 4};
const uint8_t columnPins[] = {8, 9, 10, 11, 12, 13, A0, A1, A2, A3, A4, A5};
const uint8_t rowCount = 4;
const uint8_t columnCount = 12;
const uint8_t fnRow = 3;
const uint8_t fnColumn = 0;
const unsigned long debounceMs = 5;

const uint16_t extended = 0x100;
const uint16_t printScreen = 0x200;
const uint16_t colon = 0x201;

const uint16_t keymap[2][rowCount][columnCount] = {
  {
    {0x76, 0x16, 0x1e, 0x26, 0x25, 0x2e, 0x36, 0x3d, 0x3e, 0x46, 0x45, 0x66},
    {0x12, 0x15, 0x1d, 0x24, 0x2d, 0x2c, 0x35, 0x3c, 0x43, 0x44, 0x4d, 0x5a},
    {0x14, 0x1c, 0x1b, 0x23, 0x2b, 0x34, 0x33, 0x3b, 0x42, 0x4b, extended | 0x75, 0x11},
    {0, 0x1a, 0x22, 0x21, 0x2a, 0x32, 0x31, 0x3a, 0x29, extended | 0x6b, extended | 0x72, extended | 0x74}
  },
  {
    {0x0d, 0x05, 0x06, 0x04, 0x0c, 0x03, 0x0b, 0x83, 0x0a, 0x01, 0x09, extended | 0x71},
    {0x59, 0x78, 0x07, 0, 0, 0, 0, 0, 0, 0x54, 0x5b, 0x5a},
    {extended | 0x14, 0, 0, 0, 0, 0, 0, 0, 0x4c, colon, 0x5d, extended | 0x11},
    {0, extended | 0x2f, 0, 0, 0, 0x41, 0x49, 0x4a, 0x29, printScreen, extended | 0x6c, extended | 0x69}
  }
};

PS2dev keyboard(3, 2);
uint16_t sampledRows[rowCount] = {};
uint16_t stableRows[rowCount] = {};
uint16_t activeKeys[rowCount][columnCount] = {};
unsigned long changedAt[rowCount][columnCount] = {};
uint8_t leftShiftUsers = 0;
unsigned char leds = 0;

void updateLeftShift(bool pressed) {
  if (pressed) {
    if (leftShiftUsers++ == 0) keyboard.keyboard_press(0x12);
  } else {
    if (--leftShiftUsers == 0) keyboard.keyboard_release(0x12);
  }
}

void sendKey(uint16_t key, bool pressed) {
  //Serial.print("sendKey key: ");Serial.print(key);Serial.print(" pressed: ");Serial.println(pressed);
  if (key == 0) return;
  if (key == 0x12) {
    updateLeftShift(pressed);
  } else if (key == colon) {
    if (pressed) {
      updateLeftShift(true);
      keyboard.keyboard_press(0x4c);
    } else {
      keyboard.keyboard_release(0x4c);
      updateLeftShift(false);
    }
  } else if (key == printScreen) {
    if (pressed) keyboard.keyboard_press_printscreen();
    else keyboard.keyboard_release_printscreen();
  } else if (key & extended) {
    if (pressed) keyboard.keyboard_press_special(key & 0xff);
    else keyboard.keyboard_release_special(key & 0xff);
  } else {
    if (pressed) keyboard.keyboard_press(key);
    else keyboard.keyboard_release(key);
  }
}

void setup() {
  for (uint8_t row = 0; row < rowCount; ++row) {
    pinMode(rowPins[row], OUTPUT);
    digitalWrite(rowPins[row], HIGH);
  }
  for (uint8_t column = 0; column < columnCount; ++column) {
    pinMode(columnPins[column], INPUT_PULLUP);
  }
  keyboard.keyboard_init();
  //Serial.begin(115200); 
}

void loop() {  
  keyboard.keyboard_handle(&leds);

  uint16_t rawRows[rowCount] = {};
  for (uint8_t row = 0; row < rowCount; ++row) {
    for (uint8_t otherRow = 0; otherRow < rowCount; ++otherRow) {
      digitalWrite(rowPins[otherRow], HIGH);
    }
    digitalWrite(rowPins[row], LOW);
    delayMicroseconds(5);
    if (row == fnRow && digitalRead(columnPins[fnColumn]) == LOW) {
      rawRows[row] |= 1U << fnColumn;
    }
    for (uint8_t column = 0; column < columnCount; ++column) {
      if (row == fnRow && column == fnColumn) {
        continue;
      }
      if (digitalRead(columnPins[column]) == LOW) {
        rawRows[row] |= 1U << column;
      }
    }
    digitalWrite(rowPins[row], HIGH);
  }

  const unsigned long now = millis();
  uint16_t pressedRows[rowCount] = {};
  uint16_t releasedRows[rowCount] = {};
  for (uint8_t row = 0; row < rowCount; ++row) {
    for (uint8_t column = 0; column < columnCount; ++column) {
      const uint16_t bit = 1U << column;
      if ((rawRows[row] & bit) != (sampledRows[row] & bit)) {
        sampledRows[row] ^= bit;
        changedAt[row][column] = now;
      }
      if ((sampledRows[row] & bit) != (stableRows[row] & bit) &&
          now - changedAt[row][column] >= debounceMs) {
        stableRows[row] ^= bit;
        if (stableRows[row] & bit) pressedRows[row] |= bit;
        else releasedRows[row] |= bit;
      }
    }
  }

  const bool fn = stableRows[fnRow] & (1U << fnColumn);
  for (uint8_t row = 0; row < rowCount; ++row) {
    for (uint8_t column = 0; column < columnCount; ++column) {
      if (releasedRows[row] & (1U << column)) {
        sendKey(activeKeys[row][column], false);
        activeKeys[row][column] = 0;
      }
    }
  }
  for (uint8_t row = 0; row < rowCount; ++row) {
    for (uint8_t column = 0; column < columnCount; ++column) {
      if (pressedRows[row] & (1U << column)) {
        activeKeys[row][column] = keymap[fn][row][column];
        sendKey(activeKeys[row][column], true);
      }
    }
  }
}
