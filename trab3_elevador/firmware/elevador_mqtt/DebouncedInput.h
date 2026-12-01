#pragma once

#include <Arduino.h>

class DebouncedInput {
 public:
  DebouncedInput(uint8_t pin, uint32_t debounceMs);

  void begin();
  void update();
  bool isActive() const { return stable_; }
  bool pressed() const { return pressedEdge_; }

 private:
  bool readRaw() const;

  uint8_t pin_;
  uint32_t debounceMs_;
  bool stable_ = false;
  bool lastRaw_ = false;
  bool pressedEdge_ = false;
  uint32_t rawChangedAt_ = 0;
};
