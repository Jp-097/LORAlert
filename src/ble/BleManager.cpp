#include "ble/BleManager.h"
#include "core/MessageBus.h"
#include "core/Protocol.h"
#include "setup/SetupWizard.h"
#include <Arduino.h>
#include <BLE.h>
#include <atomic>
#include <deque>

namespace {
const BLEUUID nus("6E400001-B5A3-F393-E0A9-E50E24DCCA9E");
const BLEUUID rxId("6E400002-B5A3-F393-E0A9-E50E24DCCA9E");
const BLEUUID txId("6E400003-B5A3-F393-E0A9-E50E24DCCA9E");
BLECharacteristic tx;
struct Write { uint8_t size, data[20]; };
QueueHandle_t writes;
std::atomic<bool> resetLink{false};
Protocol::Decoder decoder;
std::deque<std::string> outgoing;
size_t offset=0;
uint32_t lastNotify=0;
}

bool BleManager::init(const std::string &name) {
    writes=xQueueCreate(32,sizeof(Write));
    const char *label=name.empty() ? "MeshNode-SETUP" : name.c_str();
    if (!writes || !BLE.begin(label)) return false;
    auto server=BLE.createServer();
    if (!server) return false;
    server.onDisconnect([](BLEServer,const BLEConnInfo &,uint8_t) { resetLink=true; });
    auto svc=server.createService(nus);
    if (!svc) return false;
    auto rx=svc.createCharacteristic(rxId,BLEProperty::Write,BLEPermission::WriteOpen);
    tx=svc.createCharacteristic(txId,BLEProperty::Notify,BLEPermission::ReadOpen);
    if (!rx || !tx) return false;
    rx.onWrite([](BLECharacteristic c,const BLEConnInfo &) {
        size_t n=0;
        auto data=c.getValue(&n);
        if (!data || n<2 || n>20) return;
        Write w{};
        w.size=n;
        memcpy(w.data,data,n);
        xQueueSend(writes,&w,0);
    });
    if (!server.start()) return false;
    auto adv=BLE.getAdvertising();
    adv.setName(label);
    adv.setScanResponse(true);
    adv.addServiceUUID(nus);
    return !!adv.start();
}

void BleManager::enqueue(const std::string &frame) {
    if (outgoing.size()<48) outgoing.push_back(frame);
}

void BleManager::loop() {
    if (resetLink.exchange(false)) {
        xQueueReset(writes);
        offset=0;
        decoder={};
        outgoing.clear();
        MessageBus::disconnected();
        const auto name=SetupWizard::name();
        if (!name.empty()) BLE.getAdvertising().setName(name.c_str());
        BLE.startAdvertising();
    }
    Write w;
    while (xQueueReceive(writes,&w,0)==pdTRUE) {
        auto frame=decoder.push(w.data,w.size);
        if (!frame.empty() && tx.getSubscribedCount()) MessageBus::fromBle(frame);
    }

    if (outgoing.empty() || !tx.getSubscribedCount() || millis()-lastNotify<25) return;
    lastNotify=millis();
    const auto &s=outgoing.front();
    size_t n=std::min(Protocol::Chunk,s.size()-offset);
    uint8_t bytes[20];
    bytes[0]=(offset/Protocol::Chunk) | (offset+n==s.size() ? 128 : 0);
    memcpy(bytes+1,s.data()+offset,n);
    if (!tx.notify(bytes,n+1)) return;
    offset+=n;
    if (offset==s.size()) { offset=0; outgoing.pop_front(); }
}
