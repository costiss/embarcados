#pragma once

#include "DebouncedInput.h"
#include "Motor.h"
#include "Types.h"
#include "config.h"

class Elevator : public ICallHandler {
 public:
  Elevator(Motor& motor, DebouncedInput& groundLimit, DebouncedInput& firstLimit);

  void begin();
  void update();
  CallResult call(int floor, Origin origin) override;

  const ElevatorStatus& status() const { return status_; }
  const CallRecord& lastCall() const { return lastCall_; }

 private:
  CallResult evaluate(int floor) const;
  void startMove(int floor, Origin origin);
  void arriveAt(int floor);
  void fail(FaultCause cause);
  void recoverFromFault();
  void setStatus(State state, int floor, int destination, Origin origin);
  int targetFloor() const;
  bool isMoving() const;

  Motor& motor_;
  DebouncedInput* limits_[config::kFloorCount];
  ElevatorStatus status_;
  CallRecord lastCall_;
  uint32_t moveStartedAt_ = 0;
};
