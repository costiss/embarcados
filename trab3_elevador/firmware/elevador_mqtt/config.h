#pragma once

#include <Arduino.h>

namespace config {

constexpr int kFloorCount = 2;
constexpr int kGroundFloor = 0;
constexpr int kFirstFloor = 1;

namespace pin {
constexpr uint8_t kMotorIn1 = 25;
constexpr uint8_t kMotorIn2 = 26;
constexpr uint8_t kLimitGround = 32;
constexpr uint8_t kLimitFirst = 33;
constexpr uint8_t kButtonGround = 18;
constexpr uint8_t kButtonFirst = 19;
constexpr uint8_t kLedGround = 16;
constexpr uint8_t kLedFirst = 17;
constexpr uint8_t kOledSda = 22;
constexpr uint8_t kOledScl = 23;
}  // namespace pin

namespace timing {
constexpr uint32_t kDebounceMs = 30;
constexpr uint32_t kMoveTimeoutMs = 15000;
constexpr uint32_t kReversalPauseMs = 500;
constexpr uint32_t kLedBlinkMs = 400;
constexpr uint32_t kLedFaultBlinkMs = 120;
constexpr uint32_t kWifiRetryMs = 15000;
constexpr uint32_t kMqttRetryMs = 5000;
constexpr uint32_t kHeartbeatMs = 5000;
constexpr uint32_t kNetTaskPeriodMs = 10;
}  // namespace timing

namespace oled {
constexpr int kWidth = 128;
constexpr int kHeight = 64;
constexpr uint8_t kAddress = 0x3C;
constexpr uint32_t kI2cClockHz = 400000;
constexpr uint32_t kMinRefreshMs = 100;
}  // namespace oled

namespace mqtt {
constexpr uint16_t kPort = 8883;
constexpr uint16_t kBufferSize = 512;
constexpr uint16_t kKeepAliveSec = 15;
constexpr uint16_t kSocketTimeoutSec = 5;
constexpr char kClientIdPrefix[] = "elevador-esp32-";
constexpr char kNtpServer[] = "pool.ntp.org";
constexpr time_t kMinValidEpoch = 1700000000;

constexpr char kTopicState[] = "elevador/estado";
constexpr char kTopicCommand[] = "elevador/comando";
constexpr char kTopicResponse[] = "elevador/resposta";
constexpr char kTopicQuery[] = "elevador/consulta";
constexpr char kTopicConnection[] = "elevador/conexao";
constexpr char kPayloadOnline[] = "online";
constexpr char kPayloadOffline[] = "offline";
constexpr char kPayloadQuery[] = "ESTADO";
}  // namespace mqtt

namespace net_task {
constexpr uint32_t kStackBytes = 10240;
constexpr UBaseType_t kPriority = 1;
constexpr BaseType_t kCore = 0;
constexpr UBaseType_t kQueueDepth = 4;
}  // namespace net_task

}  // namespace config
