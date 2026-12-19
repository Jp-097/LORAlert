#include "mesh/MeshNode.h"
#include "core/MessageBus.h"
#include "core/Protocol.h"
#include "RadioConfig.h"
#include <Arduino.h>
#include <SPI.h>
#include <RadioLib.h>

namespace {
using namespace RadioConfig;
Module module(Nss,Dio1,Reset,Busy,SPI);
SX1262 radio(&module);
volatile bool available=false;
bool receiving=false;
void IRAM_ATTR received() { available=true; }

bool listen() {
    available=false;
    int16_t status=radio.startReceive();
    receiving=status==RADIOLIB_ERR_NONE;
    if (!receiving) Serial.printf("SX1262 RX: %d\n",status);
    return receiving;
}
}

bool MeshNode::init() {
    using namespace RadioConfig;
    SPI.begin(Sck,Miso,Mosi,Nss);
    int16_t status=radio.begin(FrequencyMHz,BandwidthKHz,SpreadingFactor,CodingRate,
        RADIOLIB_SX126X_SYNC_WORD_PRIVATE,PowerDbm,8,TcxoVolts);
    if (!status) status=radio.setDio2AsRfSwitch(Dio2RfSwitch);
    if (!status) status=radio.setCRC(2);
    if (status) {
        Serial.printf("Error SX1262: %d\n",status);
        return false;
    }
    radio.setPacketReceivedAction(received);
    return listen();
}

bool MeshNode::ready() { return receiving; }

void MeshNode::loop() {
    if (!receiving || !available) return;
    available=false;
    uint8_t bytes[255];
    size_t len=radio.getPacketLength();
    int16_t status=radio.readData(bytes,len);
    listen();
    if (!status && len>0 && len<=Protocol::MaxPacket)
        MessageBus::fromMesh(std::string(reinterpret_cast<char*>(bytes),len));
}

bool MeshNode::send(const std::string &packet) {
    if (!receiving || packet.empty() || packet.size()>Protocol::MaxPacket) return false;
    int16_t status=radio.transmit(reinterpret_cast<const uint8_t*>(packet.data()),packet.size());
    if (status) Serial.printf("SX1262 TX: %d\n",status);
    listen();
    return status==RADIOLIB_ERR_NONE;
}
