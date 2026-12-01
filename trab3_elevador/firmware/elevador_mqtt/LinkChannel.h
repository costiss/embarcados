#pragma once

#include <Arduino.h>
#include <atomic>
#include <mutex>

#include "Types.h"
#include "config.h"

constexpr size_t kIdCapacity = 48;

enum class NetState : uint8_t { Offline, WifiOnly, Connected };

struct CallRequest {
  char id[kIdCapacity] = "";
  bool hasId = false;
  int floor = kNoFloor;
};

struct CallResponse {
  char id[kIdCapacity] = "";
  bool hasId = false;
  int floor = kNoFloor;
  CallResult result = CallResult::Invalid;
};

// Unico ponto de contato entre o loop de controle e a task de rede.
class LinkChannel {
 public:
  void begin();

  // lado do controle
  void publishStatus(const ElevatorStatus& status);
  void serviceCommands(ICallHandler& handler);
  NetState netState() const { return netState_.load(); }

  // lado da rede
  ElevatorStatus readStatus();
  bool pushRequest(const CallRequest& request);
  bool popResponse(CallResponse& response);
  void setNetState(NetState state) { netState_.store(state); }

 private:
  std::mutex statusMutex_;
  ElevatorStatus status_;
  uint32_t publishedSeq_ = 0;
  bool published_ = false;
  QueueHandle_t requests_ = nullptr;
  QueueHandle_t responses_ = nullptr;
  std::atomic<NetState> netState_{NetState::Offline};
};
