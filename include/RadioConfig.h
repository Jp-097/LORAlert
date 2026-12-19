#pragma once

// ESP32-S3-DevKitM-1 + módulo SX1262 SPI externo de 915 MHz.
namespace RadioConfig {
constexpr int Sck=12, Miso=13, Mosi=11, Nss=10;
constexpr int Dio1=4, Reset=5, Busy=6;
constexpr float FrequencyMHz=915.0f;
constexpr float BandwidthKHz=125.0f;
constexpr int SpreadingFactor=9, CodingRate=7, PowerDbm=14;
constexpr float TcxoVolts=1.8f; // 0 si el módulo usa cristal XTAL
constexpr bool Dio2RfSwitch=true;
}
