#include "Elevator.h"

Elevator::Elevator(Motor& motor, DebouncedInput& groundLimit, DebouncedInput& firstLimit)
    : motor_(motor), limits_{&groundLimit, &firstLimit} {}

void Elevator::begin() {
  motor_.begin();
  for (DebouncedInput* limit : limits_) {
    limit->begin();
  }
  status_ = ElevatorStatus();

  const bool atGround = limits_[config::kGroundFloor]->isActive();
  const bool atFirst = limits_[config::kFirstFloor]->isActive();
  if (atGround && atFirst) {
    fail(FaultCause::SensorConflict);
  } else if (atGround || atFirst) {
    arriveAt(atGround ? config::kGroundFloor : config::kFirstFloor);
  } else {
    moveStartedAt_ = millis();
    motor_.run(Direction::Down);
  }
}

void Elevator::update() {
  for (DebouncedInput* limit : limits_) {
    limit->update();
  }
  motor_.update();

  if (status_.state == State::Fault) {
    recoverFromFault();
    return;
  }
  if (!isMoving()) {
    return;
  }
  if (limits_[targetFloor()]->isActive()) {
    arriveAt(targetFloor());
  } else if (millis() - moveStartedAt_ >= config::timing::kMoveTimeoutMs) {
    fail(FaultCause::MoveTimeout);
  }
}

CallResult Elevator::call(int floor, Origin origin) {
  const CallResult result = evaluate(floor);
  if (result == CallResult::Accepted) {
    startMove(floor, origin);
  }
  lastCall_.valid = true;
  lastCall_.floor = floor;
  lastCall_.origin = origin;
  lastCall_.result = result;
  lastCall_.count++;
  return result;
}

CallResult Elevator::evaluate(int floor) const {
  if (floor < config::kGroundFloor || floor > config::kFirstFloor) {
    return CallResult::Invalid;
  }
  switch (status_.state) {
    case State::Starting:
    case State::Fault:
      return CallResult::Unavailable;
    case State::GoingUp:
    case State::GoingDown:
      return CallResult::Busy;
    case State::Idle:
      return floor == status_.floor ? CallResult::AlreadyThere : CallResult::Accepted;
  }
  return CallResult::Unavailable;
}

void Elevator::startMove(int floor, Origin origin) {
  const bool up = floor > status_.floor;
  setStatus(up ? State::GoingUp : State::GoingDown, kNoFloor, floor, origin);
  moveStartedAt_ = millis();
  motor_.run(up ? Direction::Up : Direction::Down);
}

void Elevator::arriveAt(int floor) {
  motor_.run(Direction::Stopped);
  setStatus(State::Idle, floor, kNoFloor, status_.origin);
}

void Elevator::fail(FaultCause cause) {
  motor_.run(Direction::Stopped);
  status_.fault = cause;
  setStatus(State::Fault, kNoFloor, kNoFloor, status_.origin);
}

void Elevator::setStatus(State state, int floor, int destination, Origin origin) {
  status_.state = state;
  status_.floor = floor;
  status_.destination = destination;
  status_.origin = origin;
  status_.seq++;
}

void Elevator::recoverFromFault() {
  const bool atGround = limits_[config::kGroundFloor]->isActive();
  const bool atFirst = limits_[config::kFirstFloor]->isActive();
  const bool freshPress = limits_[config::kGroundFloor]->pressed() || limits_[config::kFirstFloor]->pressed();
  if (freshPress && atGround != atFirst) {
    status_.fault = FaultCause::None;
    arriveAt(atGround ? config::kGroundFloor : config::kFirstFloor);
  }
}

int Elevator::targetFloor() const {
  return status_.state == State::Starting ? config::kGroundFloor : status_.destination;
}

bool Elevator::isMoving() const {
  return status_.state == State::Starting || status_.state == State::GoingUp ||
         status_.state == State::GoingDown;
}
