#include "core/MessageBus.h"
#include "core/Protocol.h"
#include "ble/BleManager.h"
#include "mesh/MeshNode.h"
#include "setup/SetupWizard.h"
#include <Arduino.h>
#include <deque>
#include <map>

namespace {
using std::string;
using BleManager::enqueue;
string self,name;
bool phone=false;
uint32_t nextBeacon=0;
Protocol::Inbox inbox;
std::deque<string> mailbox;
struct Peer { string name; uint32_t updated; };
std::map<string,Peer> peers;

void info() {
    enqueue("I1|"+self+(MeshNode::ready() ? "|1|" : "|0|")+name);
}
void announce() {
    if (MeshNode::ready() && !name.empty()) MeshNode::send("H1|"+self+"|"+name);
    nextBeacon=millis()+60000+esp_random()%30001;
}
}

void MessageBus::init() {
    char id[13];
    snprintf(id,sizeof(id),"%012llX",(unsigned long long)(ESP.getEfuseMac() & 0xFFFFFFFFFFFFULL));
    self=id;
    name=SetupWizard::name();
    nextBeacon=millis()+1000+esp_random()%5000;
    Serial.printf("Nodo: %s\n",id);
}

void MessageBus::disconnected() { phone=false; }

void MessageBus::process() {
    if (int32_t(millis()-nextBeacon)>=0) announce();
}

void MessageBus::fromBle(const string &cmd) {
    if (cmd=="Q1") {
        phone=true;
        info();
        for (const auto &packet: mailbox) enqueue(packet);
        mailbox.clear();
        for (const auto &p: peers)
            if (millis()-p.second.updated<300000) enqueue("H1|"+p.first+"|"+p.second.name);
        return;
    }
    if (!phone) return;
    if (cmd.compare(0,3,"N1|")==0 && name.empty()) {
        if (!SetupWizard::saveName(cmd.substr(3))) { enqueue("E1|NAME"); return; }
        name=cmd.substr(3);
        info();
        nextBeacon=millis()+1000;
        return;
    }
    const auto packet=Protocol::outgoing(cmd,self,name);
    if (packet.empty()) { enqueue("E1|FORMAT"); return; }
    if (MeshNode::send(packet)) enqueue("T1|"+cmd.substr(16,8));
    else enqueue("E1|RADIO");
    if (!MeshNode::ready()) info();
}

void MessageBus::fromMesh(const string &packet) {
    std::array<string,3> beacon;
    if (Protocol::split(packet,beacon) && beacon[0]=="H1") {
        if (!Protocol::nodeId(beacon[1]) || beacon[1]==self || !Protocol::field(beacon[2],24)) return;
        if (peers.size()>=20 && !peers.count(beacon[1])) {
            auto oldest=peers.begin();
            const auto now=millis();
            for (auto i=peers.begin();i!=peers.end();++i)
                if (now-i->second.updated > now-oldest->second.updated) oldest=i;
            peers.erase(oldest);
        }
        peers[beacon[1]]={beacon[2],millis()};
        if (phone) enqueue(packet);
        return;
    }
    if (!inbox.accept(packet,self)) return;
    if (phone) enqueue(packet);
    else {
        if (mailbox.size()==12) mailbox.pop_front();
        mailbox.push_back(packet);
    }
}
