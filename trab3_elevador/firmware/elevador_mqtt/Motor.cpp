#include "Motor.h"

Motor::Motor(uint8_t in1, uint8_t in2, uint32_t reversalPauseMs)
    : in1_(in1), in2_(in2), reversalPauseMs_(reversalPauseMs) {}

void Motor::begin() {
  pinMode(in1_, OUTPUT);
  pinMode(in2_, OUTPUT);
  apply(Direction::Stopped);
  stoppedAt_ = millis();
}

void Motor::run(Direction direction) {
  requested_ = direction;
  update();
}

void Motor::update() {
  if (actual_ != Direction::Stopped && actual_ != requested_) {
    lastRan_ = actual_;
    apply(Direction::Stopped);
    stoppedAt_ = millis();
  }
  if (actual_ != Direction::Stopped || requested_ == Direction::Stopped) {
    return;
  }
  const bool reversing = lastRan_ != Direction::Stopped && lastRan_ != requested_;
  if (reversing && millis() - stoppedAt_ < reversalPauseMs_) {
    return;
  }
  apply(requested_);
}

void Motor::apply(Direction direction) {
  digitalWrite(in1_, direction == Direction::Up ? HIGH : LOW);
  digitalWrite(in2_, direction == Direction::Down ? HIGH : LOW);
  actual_ = direction;
}
