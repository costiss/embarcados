#pragma once

#include <PubSubClient.h>
#include <WiFiClientSecure.h>

#include "LinkChannel.h"

class MqttLink {
 public:
  explicit MqttLink(LinkChannel& channel);

  void start();

 private:
  static void taskEntry(void* self);
  void run();
  void maintainWifi();
  void maintainMqtt();
  bool connectBroker();
  bool clockReady() const;
  void onMessage(const char* topic, const uint8_t* payload, unsigned int length);
  void serveSession();
  void publishResponses();
  void publishStatus();
  void publishText(const char* topic, const char* payload, bool retained);

  LinkChannel& channel_;
  WiFiClientSecure secureClient_;
  PubSubClient mqtt_;
  char clientId_[40] = "";
  bool wifiStarted_ = false;
  bool ntpStarted_ = false;
  bool forceStatus_ = false;
  uint32_t lastWifiAttempt_ = 0;
  uint32_t lastMqttAttempt_ = 0;
  uint32_t lastStatusAt_ = 0;
  uint32_t lastSentSeq_ = 0;
};
