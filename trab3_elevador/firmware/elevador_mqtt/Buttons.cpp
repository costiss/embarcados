#include "Buttons.h"

Buttons::Buttons(ICallHandler& handler, DebouncedInput& groundButton, DebouncedInput& firstButton)
    : handler_(handler), buttons_{&groundButton, &firstButton} {}

void Buttons::begin() {
  for (DebouncedInput* button : buttons_) {
    button->begin();
  }
}

void Buttons::update() {
  for (int floor = 0; floor < config::kFloorCount; floor++) {
    buttons_[floor]->update();
    if (buttons_[floor]->pressed()) {
      handler_.call(floor, Origin::Button);
    }
  }
}
