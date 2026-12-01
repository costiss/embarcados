#include "Indicators.h"

#include <Wire.h>

LedPanel::LedPanel(uint8_t groundPin, uint8_t firstPin) : pins_{groundPin, firstPin} {}

void LedPanel::begin() {
  for (uint8_t pin : pins_) {
    pinMode(pin, OUTPUT);
  }
  write(false, false);
}

bool LedPanel::blink(uint32_t periodMs) {
  return (millis() / periodMs) % 2 == 0;
}

void LedPanel::write(bool ground, bool first) {
  digitalWrite(pins_[config::kGroundFloor], ground ? HIGH : LOW);
  digitalWrite(pins_[config::kFirstFloor], first ? HIGH : LOW);
}

void LedPanel::render(const ElevatorStatus& status) {
  switch (status.state) {
    case State::Idle:
      write(status.floor == config::kGroundFloor, status.floor == config::kFirstFloor);
      break;
    case State::GoingUp:
    case State::GoingDown: {
      const bool on = blink(config::timing::kLedBlinkMs);
      write(on && status.destination == config::kGroundFloor,
            on && status.destination == config::kFirstFloor);
      break;
    }
    case State::Starting:
      write(blink(config::timing::kLedBlinkMs), false);
      break;
    case State::Fault: {
      const bool on = blink(config::timing::kLedFaultBlinkMs);
      write(on, on);
      break;
    }
  }
}

OledDisplay::OledDisplay()
    : display_(config::oled::kWidth, config::oled::kHeight, &Wire, -1, config::oled::kI2cClockHz,
               config::oled::kI2cClockHz) {}

bool OledDisplay::Frame::operator==(const Frame& other) const {
  return state == other.state && floor == other.floor && destination == other.destination &&
         fault == other.fault && net == other.net && call.count == other.call.count;
}

bool OledDisplay::begin() {
  Wire.begin(config::pin::kOledSda, config::pin::kOledScl);
  if (!display_.begin(SSD1306_SWITCHCAPVCC, config::oled::kAddress)) {
    return false;
  }
  ready_ = true;
  display_.setTextColor(SSD1306_WHITE);
  display_.setTextSize(1);
  return true;
}

const char* OledDisplay::floorName(int floor) {
  return floor == config::kGroundFloor ? "Terreo" : "1o andar";
}

const char* OledDisplay::stateText(const Frame& frame, char* buffer, size_t size) {
  switch (frame.state) {
    case State::Starting:
      return "Iniciando...";
    case State::Idle:
      snprintf(buffer, size, "Parado no %s", floorName(frame.floor));
      return buffer;
    case State::GoingUp:
      snprintf(buffer, size, "Subindo p/ %s", floorName(frame.destination));
      return buffer;
    case State::GoingDown:
      snprintf(buffer, size, "Descendo p/ %s", floorName(frame.destination));
      return buffer;
    case State::Fault:
      return frame.fault == FaultCause::SensorConflict ? "ERRO: fins de curso" : "ERRO: timeout";
  }
  return "";
}

const char* OledDisplay::netText(NetState net) {
  switch (net) {
    case NetState::Offline: return "WiFi: off  MQTT: off";
    case NetState::WifiOnly: return "WiFi: ok   MQTT: off";
    case NetState::Connected: return "WiFi: ok   MQTT: ok";
  }
  return "";
}

const char* OledDisplay::originText(Origin origin) {
  return origin == Origin::App ? "APP" : "BOTAO";
}

const char* OledDisplay::resultText(CallResult result) {
  switch (result) {
    case CallResult::Accepted: return "ACEITA";
    case CallResult::AlreadyThere: return "JA_NO_ANDAR";
    case CallResult::Busy: return "OCUPADO";
    case CallResult::Invalid: return "INVALIDA";
    case CallResult::Unavailable: return "INDISPONIVEL";
  }
  return "";
}

void OledDisplay::render(const ElevatorStatus& status, const CallRecord& call, NetState net) {
  if (!ready_) {
    return;
  }
  const Frame frame{status.state, status.floor, status.destination, status.fault, net, call};
  const uint32_t now = millis();
  if (drawn_ && (frame == lastFrame_ || now - lastDrawAt_ < config::oled::kMinRefreshMs)) {
    return;
  }
  draw(frame);
  lastFrame_ = frame;
  lastDrawAt_ = now;
  drawn_ = true;
}

void OledDisplay::draw(const Frame& frame) {
  char buffer[32];
  display_.clearDisplay();
  display_.setCursor(0, 0);
  display_.println(stateText(frame, buffer, sizeof(buffer)));
  display_.drawFastHLine(0, 11, config::oled::kWidth, SSD1306_WHITE);
  display_.setCursor(0, 16);
  display_.println(netText(frame.net));
  display_.drawFastHLine(0, 27, config::oled::kWidth, SSD1306_WHITE);
  display_.setCursor(0, 32);
  display_.println("Ultima chamada:");
  display_.setCursor(0, 44);
  if (!frame.call.valid) {
    display_.println("nenhuma");
  } else {
    if (frame.call.floor == config::kGroundFloor || frame.call.floor == config::kFirstFloor) {
      display_.printf("%s -> %s\n", originText(frame.call.origin), floorName(frame.call.floor));
    } else {
      display_.printf("%s -> ?\n", originText(frame.call.origin));
    }
    display_.setCursor(0, 54);
    display_.println(resultText(frame.call.result));
  }
  display_.display();
}

Indicators::Indicators(LedPanel& leds, OledDisplay& oled) : leds_(leds), oled_(oled) {}

void Indicators::begin() {
  leds_.begin();
  if (!oled_.begin()) {
    Serial.println("OLED nao encontrado");
  }
}

void Indicators::update(const ElevatorStatus& status, const CallRecord& call, NetState net) {
  leds_.render(status);
  oled_.render(status, call, net);
}
