#include "LinkChannel.h"

void LinkChannel::begin() {
  requests_ = xQueueCreate(config::net_task::kQueueDepth, sizeof(CallRequest));
  responses_ = xQueueCreate(config::net_task::kQueueDepth, sizeof(CallResponse));
}

void LinkChannel::publishStatus(const ElevatorStatus& status) {
  if (published_ && status.seq == publishedSeq_) {
    return;
  }
  published_ = true;
  publishedSeq_ = status.seq;
  std::lock_guard<std::mutex> lock(statusMutex_);
  status_ = status;
}

ElevatorStatus LinkChannel::readStatus() {
  std::lock_guard<std::mutex> lock(statusMutex_);
  return status_;
}

void LinkChannel::serviceCommands(ICallHandler& handler) {
  CallRequest request;
  while (xQueueReceive(requests_, &request, 0) == pdTRUE) {
    CallResponse response;
    strlcpy(response.id, request.id, sizeof(response.id));
    response.hasId = request.hasId;
    response.floor = request.floor;
    response.result = handler.call(request.floor, Origin::App);
    xQueueSend(responses_, &response, 0);
  }
}

bool LinkChannel::pushRequest(const CallRequest& request) {
  return xQueueSend(requests_, &request, 0) == pdTRUE;
}

bool LinkChannel::popResponse(CallResponse& response) {
  return xQueueReceive(responses_, &response, 0) == pdTRUE;
}
