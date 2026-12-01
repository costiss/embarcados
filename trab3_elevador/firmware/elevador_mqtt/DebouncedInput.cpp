#include "DebouncedInput.h"

DebouncedInput::DebouncedInput(uint8_t pin, uint32_t debounceMs)
    : pin_(pin), debounceMs_(debounceMs) {}

void DebouncedInput::begin() {
  pinMode(pin_, INPUT_PULLUP);
  stable_ = lastRaw_ = readRaw();
  pressedEdge_ = false;
}

bool DebouncedInput::readRaw() const { return digitalRead(pin_) == LOW; }

void DebouncedInput::update() {
  pressedEdge_ = false;
  const uint32_t now = millis();
  const bool raw = readRaw();
  if (raw != lastRaw_) {
    lastRaw_ = raw;
    rawChangedAt_ = now;
    return;
  }
  if (raw != stable_ && now - rawChangedAt_ >= debounceMs_) {
    stable_ = raw;
    pressedEdge_ = stable_;
  }
}
