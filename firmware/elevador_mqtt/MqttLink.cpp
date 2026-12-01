#include "MqttLink.h"

#include <WiFi.h>
#include <time.h>

#include "ProtocolCodec.h"
#include "broker_ca.h"
#include "config.h"
#include "secrets.h"

namespace mqttcfg = config::mqtt;

MqttLink::MqttLink(LinkChannel& channel) : channel_(channel), mqtt_(secureClient_) {}

void MqttLink::start() {
  snprintf(clientId_, sizeof(clientId_), "%s%06llX", mqttcfg::kClientIdPrefix,
           ESP.getEfuseMac() & 0xFFFFFFULL);
  secureClient_.setCACert(BROKER_CA);
  secureClient_.setTimeout(mqttcfg::kSocketTimeoutSec);
  secureClient_.setHandshakeTimeout(mqttcfg::kSocketTimeoutSec);
  mqtt_.setServer(BROKER_HOST, mqttcfg::kPort);
  mqtt_.setBufferSize(mqttcfg::kBufferSize);
  mqtt_.setKeepAlive(mqttcfg::kKeepAliveSec);
  mqtt_.setSocketTimeout(mqttcfg::kSocketTimeoutSec);
  mqtt_.setCallback([this](char* topic, uint8_t* payload, unsigned int length) {
    onMessage(topic, payload, length);
  });

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);

  xTaskCreatePinnedToCore(taskEntry, "net", config::net_task::kStackBytes, this,
                          config::net_task::kPriority, nullptr, config::net_task::kCore);
}

void MqttLink::taskEntry(void* self) {
  static_cast<MqttLink*>(self)->run();
}

void MqttLink::run() {
  while (true) {
    maintainWifi();
    if (WiFi.status() == WL_CONNECTED) {
      maintainMqtt();
    } else {
      channel_.setNetState(NetState::Offline);
      if (secureClient_.connected()) {
        secureClient_.stop();  // socket morto: força reconexão MQTT completa quando o Wi-Fi voltar
      }
    }
    vTaskDelay(pdMS_TO_TICKS(config::timing::kNetTaskPeriodMs));
  }
}

void MqttLink::maintainWifi() {
  const uint32_t now = millis();
  if (WiFi.status() == WL_CONNECTED) {
    if (!ntpStarted_) {
      configTime(0, 0, mqttcfg::kNtpServer);
      ntpStarted_ = true;
    }
    return;
  }
  if (!wifiStarted_ || now - lastWifiAttempt_ >= config::timing::kWifiRetryMs) {
    wifiStarted_ = true;
    lastWifiAttempt_ = now;
    WiFi.disconnect();
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  }
}

bool MqttLink::clockReady() const {
  return time(nullptr) >= mqttcfg::kMinValidEpoch;
}

void MqttLink::maintainMqtt() {
  if (!mqtt_.connected()) {
    channel_.setNetState(NetState::WifiOnly);
    CallResponse stale;
    while (channel_.popResponse(stale)) {
    }
    const uint32_t now = millis();
    if (!clockReady() || now - lastMqttAttempt_ < config::timing::kMqttRetryMs) {
      return;
    }
    lastMqttAttempt_ = now;
    if (!connectBroker()) {
      Serial.printf("[net] MQTT falhou, estado=%d\n", mqtt_.state());
      return;
    }
    Serial.println("[net] MQTT conectado");
    forceStatus_ = true;
  }
  channel_.setNetState(NetState::Connected);
  mqtt_.loop();
  serveSession();
}

bool MqttLink::connectBroker() {
  const bool connected = mqtt_.connect(clientId_, MQTT_USER, MQTT_PASSWORD,
                                       mqttcfg::kTopicConnection, 0, true,
                                       mqttcfg::kPayloadOffline, true);
  if (!connected) {
    return false;
  }
  const bool subscribed = mqtt_.subscribe(mqttcfg::kTopicCommand, 1) &&
                          mqtt_.subscribe(mqttcfg::kTopicQuery, 1);
  if (!subscribed) {
    mqtt_.disconnect();
    return false;
  }
  publishText(mqttcfg::kTopicConnection, mqttcfg::kPayloadOnline, true);
  return true;
}

void MqttLink::onMessage(const char* topic, const uint8_t* payload, unsigned int length) {
  if (strcmp(topic, mqttcfg::kTopicCommand) == 0) {
    channel_.pushRequest(ProtocolCodec::decodeCommand(payload, length));
  } else if (strcmp(topic, mqttcfg::kTopicQuery) == 0 &&
             ProtocolCodec::isStateQuery(payload, length)) {
    forceStatus_ = true;
  }
}

void MqttLink::serveSession() {
  publishResponses();
  publishStatus();
}

void MqttLink::publishResponses() {
  CallResponse response;
  char buffer[mqttcfg::kBufferSize];
  while (channel_.popResponse(response)) {
    ProtocolCodec::encodeResponse(response, buffer, sizeof(buffer));
    mqtt_.publish(mqttcfg::kTopicResponse, buffer, false);
  }
}

void MqttLink::publishStatus() {
  const ElevatorStatus status = channel_.readStatus();
  const uint32_t now = millis();
  const bool due = forceStatus_ || status.seq != lastSentSeq_ ||
                   now - lastStatusAt_ >= config::timing::kHeartbeatMs;
  if (!due) {
    return;
  }
  char buffer[mqttcfg::kBufferSize];
  ProtocolCodec::encodeStatus(status, buffer, sizeof(buffer));
  if (mqtt_.publish(mqttcfg::kTopicState, buffer, true)) {
    forceStatus_ = false;
    lastSentSeq_ = status.seq;
    lastStatusAt_ = now;
  }
}

void MqttLink::publishText(const char* topic, const char* payload, bool retained) {
  mqtt_.publish(topic, payload, retained);
}
