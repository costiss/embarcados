#pragma once

#include <Arduino.h>

constexpr int kNoFloor = -1;

enum class State : uint8_t { Starting, Idle, GoingUp, GoingDown, Fault };
enum class Origin : uint8_t { None, App, Button };
enum class CallResult : uint8_t { Accepted, AlreadyThere, Busy, Invalid, Unavailable };
enum class FaultCause : uint8_t { None, MoveTimeout, SensorConflict };

struct ElevatorStatus {
  State state = State::Starting;
  int floor = kNoFloor;
  int destination = kNoFloor;
  Origin origin = Origin::None;
  FaultCause fault = FaultCause::None;
  uint32_t seq = 0;
};

struct CallRecord {
  bool valid = false;
  int floor = kNoFloor;
  Origin origin = Origin::None;
  CallResult result = CallResult::Invalid;
  uint32_t count = 0;
};

class ICallHandler {
 public:
  virtual ~ICallHandler() = default;
  virtual CallResult call(int floor, Origin origin) = 0;
};
