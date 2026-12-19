#include "Arduino.h"
#include "ble/BleManager.h"
#include "core/MessageBus.h"
#include "mesh/MeshNode.h"
#include "setup/SetupWizard.h"
#include <cassert>
#include <iostream>
#include <vector>

using std::string;
std::vector<string> phone, air;
bool working=true;
void BleManager::enqueue(const string &s) { phone.push_back(s); }
bool MeshNode::ready() { return working; }
bool MeshNode::send(const string &s) {
    if (working) air.push_back(s);
    return working;
}
string SetupWizard::name() { return {}; }
bool SetupWizard::saveName(const string &s) { return s=="Base"; }

int main() {
    using namespace MessageBus;
    init();
    fromBle("Q1");
    assert(phone.back()=="I1|02123456789A|1|");
    fromBle("N1|Base");
    assert(phone.back()=="I1|02123456789A|1|Base");
    nowMs=1000;
    process();
    assert(air.back()=="H1|02123456789A|Base");
    phone.clear();
    fromMesh("H1|A1253CF084BD|Módulo");
    assert(phone.size()==1 && phone.back()=="H1|A1253CF084BD|Módulo");
    const string addressed="L1|A1253CF084BD|02123456789A|1234ABCD|07:09|NE|Módulo|José|Ayuda | aquí";
    fromMesh("L1|A1253CF084BD|CAFE12345678|1234ABCD|07:09|NE|Módulo|José|Ayuda | aquí");
    assert(phone.size()==1);
    fromMesh(addressed);
    fromMesh(addressed);
    assert(phone.size()==2 && phone.back()==addressed);
    const string reply="S1|A1253CF084BD|1234ABCF|07:10|SO|Ana|En camino";
    fromBle(reply);
    assert(air.back()=="L1|02123456789A|A1253CF084BD|1234ABCF|07:10|SO|Base|Ana|En camino");
    assert(phone.back()=="T1|1234ABCF");
    disconnected();
    phone.clear();
    fromMesh(addressed);
    const string queued="L1|A1253CF084BD|02123456789A|1234ABCE|07:11|NE|Módulo|José|Gracias";
    fromMesh(queued);
    assert(phone.empty());
    fromBle("Q1");
    assert(phone.size()==3 && phone[1]==queued);
    working=false;
    fromBle(reply);
    assert(phone[3]=="E1|RADIO" && phone[4]=="I1|02123456789A|0|Base");
    std::cout<<"Enrutamiento OK\n";
}
