#pragma once

#include <Arduino.h>

#include "LinkChannel.h"
#include "Types.h"

class ProtocolCodec {
 public:
  static size_t encodeStatus(const ElevatorStatus& status, char* out, size_t capacity);
  static size_t encodeResponse(const CallResponse& response, char* out, size_t capacity);
  static CallRequest decodeCommand(const uint8_t* payload, unsigned int length);
  static bool isStateQuery(const uint8_t* payload, unsigned int length);

 private:
  static const char* stateName(State state);
  static const char* resultName(CallResult result);
  static const char* originName(Origin origin);
};
