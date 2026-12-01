#pragma once

#include <Arduino.h>

enum class Direction : uint8_t { Stopped, Up, Down };

class Motor {
 public:
  Motor(uint8_t in1, uint8_t in2, uint32_t reversalPauseMs);

  void begin();
  void run(Direction direction);
  void update();
  Direction direction() const { return actual_; }

 private:
  void apply(Direction direction);

  uint8_t in1_;
  uint8_t in2_;
  uint32_t reversalPauseMs_;
  Direction actual_ = Direction::Stopped;
  Direction requested_ = Direction::Stopped;
  Direction lastRan_ = Direction::Stopped;
  uint32_t stoppedAt_ = 0;
};
