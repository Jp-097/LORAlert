#include <Arduino.h>
#include "mesh/MeshNode.h"
#include "ble/BleManager.h"
#include "core/MessageBus.h"
#include "setup/SetupWizard.h"

void setup() {
    Serial.begin(115200);
    MeshNode::init();
    MessageBus::init();
    if (!BleManager::init(SetupWizard::name())) {
        Serial.println("Error de inicio BLE");
        delay(5000);
        ESP.restart();
    }
}

void loop() {
    MeshNode::loop();
    BleManager::loop();
    MessageBus::process();
    delay(2);
}
