// Pruebas de escritorio: c++ -std=c++17 -Iinclude test/protocol_test.cpp
#include "core/Protocol.h"
#include <cassert>
#include <iostream>

int main() {
    using namespace Protocol;
    const string a="A1253CF084BD", b="02123456789A", c="CAFE12345678";
    const string cmd="S1|02123456789A|1234ABCD|07:09|NE|José|Ayuda | aquí";
    const string packet="L1|A1253CF084BD|02123456789A|1234ABCD|07:09|NE|Módulo|José|Ayuda | aquí";
    assert(outgoing(cmd,a,"Módulo")==packet);
    assert(cmd.substr(16,8)=="1234ABCD");
    Inbox inbox;
    assert(!inbox.accept(packet,c));
    assert(!inbox.accept(packet,a));
    assert(inbox.accept(packet,b));
    assert(!inbox.accept(packet,b));
    assert(inbox.accept(outgoing(cmd,c,"Otro"),b));
    assert(!inbox.accept("H1|"+a+"|Módulo",b));
    assert(!inbox.accept("L1|"+a+"|"+b+"|1234ABCD|25:09|C|Sur|Ana|Texto",b));
    assert(outgoing(cmd,b,"Nodo").empty());
    assert(outgoing(cmd,a,"X|Y").empty());
    assert(outgoing("S1|"+b+"|1234ABCD|23:60|NO|Ana|Hola",a,"Sur").empty());
    assert(outgoing("S1|"+b+"|1234ABCD|00:00|X|Ana|Hola",a,"Sur").empty());
    auto maxCmd="S1|"+b+"|ABC11111|23:59|SO|"+string(24,'a')+"|"+string(140,'x');
    const auto maxPacket=outgoing(maxCmd,a,string(24,'n'));
    assert(!maxPacket.empty() && maxPacket.size()<=MaxPacket && inbox.accept(maxPacket,b));
    assert(outgoing(maxCmd+"x",a,string(24,'n')).empty());
    Decoder decoder;
    const uint8_t first[]={0,'H'}, lost[]={130,'1'};
    assert(decoder.push(first,2).empty() && decoder.push(lost,2).empty());
    for (size_t pos=0;pos<packet.size();pos+=Chunk) {
        string part=packet.substr(pos,Chunk);
        bool last=pos+part.size()==packet.size();
        part.insert(0,1,char(pos/Chunk+(last ? 128 : 0)));
        assert(decoder.push(reinterpret_cast<const uint8_t*>(part.data()),part.size())==(last ? packet : ""));
    }
    std::cout<<"Protocolo OK\n";
}
