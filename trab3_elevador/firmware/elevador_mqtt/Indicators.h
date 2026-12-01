#pragma once

#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#include "LinkChannel.h"
#include "Types.h"
#include "config.h"

class LedPanel {
 public:
  LedPanel(uint8_t groundPin, uint8_t firstPin);

  void begin();
  void render(const ElevatorStatus& status);

 private:
  void write(bool ground, bool first);
  static bool blink(uint32_t periodMs);

  uint8_t pins_[config::kFloorCount];
};

class OledDisplay {
 public:
  OledDisplay();

  bool begin();
  void render(const ElevatorStatus& status, const CallRecord& call, NetState net);

 private:
  struct Frame {
    State state;
    int floor;
    int destination;
    FaultCause fault;
    NetState net;
    CallRecord call;
    bool operator==(const Frame& other) const;
  };

  void draw(const Frame& frame);
  static const char* stateText(const Frame& frame, char* buffer, size_t size);
  static const char* floorName(int floor);
  static const char* netText(NetState net);
  static const char* originText(Origin origin);
  static const char* resultText(CallResult result);

  Adafruit_SSD1306 display_;
  Frame lastFrame_{};
  bool ready_ = false;
  bool drawn_ = false;
  uint32_t lastDrawAt_ = 0;
};

class Indicators {
 public:
  Indicators(LedPanel& leds, OledDisplay& oled);

  void begin();
  void update(const ElevatorStatus& status, const CallRecord& call, NetState net);

 private:
  LedPanel& leds_;
  OledDisplay& oled_;
};
