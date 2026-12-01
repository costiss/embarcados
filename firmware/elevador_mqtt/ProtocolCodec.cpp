#include "ProtocolCodec.h"

#include <ArduinoJson.h>

#include "config.h"

namespace {

void setFloor(JsonDocument& doc, const char* key, int floor) {
  if (floor == kNoFloor) {
    doc[key] = nullptr;
  } else {
    doc[key] = floor;
  }
}

}  // namespace

const char* ProtocolCodec::stateName(State state) {
  switch (state) {
    case State::Starting: return "INICIANDO";
    case State::Idle: return "PARADO";
    case State::GoingUp: return "SUBINDO";
    case State::GoingDown: return "DESCENDO";
    case State::Fault: return "ERRO";
  }
  return "ERRO";
}

const char* ProtocolCodec::resultName(CallResult result) {
  switch (result) {
    case CallResult::Accepted: return "ACEITA";
    case CallResult::AlreadyThere: return "JA_NO_ANDAR";
    case CallResult::Busy: return "OCUPADO";
    case CallResult::Invalid: return "INVALIDA";
    case CallResult::Unavailable: return "INDISPONIVEL";
  }
  return "INVALIDA";
}

const char* ProtocolCodec::originName(Origin origin) {
  switch (origin) {
    case Origin::App: return "APP";
    case Origin::Button: return "BOTAO";
    case Origin::None: break;
  }
  return nullptr;
}

size_t ProtocolCodec::encodeStatus(const ElevatorStatus& status, char* out, size_t capacity) {
  JsonDocument doc;
  doc["estado"] = stateName(status.state);
  setFloor(doc, "andar", status.floor);
  setFloor(doc, "destino", status.destination);
  const char* origin = originName(status.origin);
  if (origin != nullptr) {
    doc["origem"] = origin;
  } else {
    doc["origem"] = nullptr;
  }
  doc["seq"] = status.seq;
  return serializeJson(doc, out, capacity);
}

size_t ProtocolCodec::encodeResponse(const CallResponse& response, char* out, size_t capacity) {
  JsonDocument doc;
  if (response.hasId) {
    doc["id"] = response.id;
  } else {
    doc["id"] = nullptr;
  }
  setFloor(doc, "andar", response.floor);
  doc["resultado"] = resultName(response.result);
  return serializeJson(doc, out, capacity);
}

CallRequest ProtocolCodec::decodeCommand(const uint8_t* payload, unsigned int length) {
  CallRequest request;
  JsonDocument doc;
  if (deserializeJson(doc, payload, length) || !doc.is<JsonObject>()) {
    return request;
  }
  if (doc["id"].is<const char*>()) {
    strlcpy(request.id, doc["id"].as<const char*>(), sizeof(request.id));
    request.hasId = true;
  }
  if (doc["andar"].is<int>()) {
    request.floor = doc["andar"].as<int>();
  }
  return request;
}

bool ProtocolCodec::isStateQuery(const uint8_t* payload, unsigned int length) {
  const size_t expected = strlen(config::mqtt::kPayloadQuery);
  size_t start = 0;
  while (start < length && isspace(payload[start])) start++;
  while (length > start && isspace(payload[length - 1])) length--;
  return length - start == expected &&
         strncmp(reinterpret_cast<const char*>(payload) + start, config::mqtt::kPayloadQuery,
                 expected) == 0;
}
