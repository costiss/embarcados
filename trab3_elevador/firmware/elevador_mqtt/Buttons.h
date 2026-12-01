#pragma once

#include "DebouncedInput.h"
#include "Types.h"
#include "config.h"

class Buttons {
 public:
  Buttons(ICallHandler& handler, DebouncedInput& groundButton, DebouncedInput& firstButton);

  void begin();
  void update();

 private:
  ICallHandler& handler_;
  DebouncedInput* buttons_[config::kFloorCount];
};
