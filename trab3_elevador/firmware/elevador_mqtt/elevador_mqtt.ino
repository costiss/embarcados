#include "Buttons.h"
#include "DebouncedInput.h"
#include "Elevator.h"
#include "Indicators.h"
#include "LinkChannel.h"
#include "Motor.h"
#include "MqttLink.h"
#include "config.h"

using namespace config;

DebouncedInput limitGround(pin::kLimitGround, timing::kDebounceMs);
DebouncedInput limitFirst(pin::kLimitFirst, timing::kDebounceMs);
DebouncedInput buttonGround(pin::kButtonGround, timing::kDebounceMs);
DebouncedInput buttonFirst(pin::kButtonFirst, timing::kDebounceMs);

Motor motor(pin::kMotorIn1, pin::kMotorIn2, timing::kReversalPauseMs);
Elevator elevator(motor, limitGround, limitFirst);
Buttons buttons(elevator, buttonGround, buttonFirst);

LedPanel leds(pin::kLedGround, pin::kLedFirst);
OledDisplay screen;
Indicators indicators(leds, screen);

LinkChannel channel;
MqttLink mqttLink(channel);

void setup() {
  Serial.begin(115200);
  elevator.begin();
  buttons.begin();
  indicators.begin();
  channel.begin();
  channel.publishStatus(elevator.status());
  mqttLink.start();
}

void loop() {
  elevator.update();
  buttons.update();
  channel.serviceCommands(elevator);
  channel.publishStatus(elevator.status());
  indicators.update(elevator.status(), elevator.lastCall(), channel.netState());
  delay(1);
}
