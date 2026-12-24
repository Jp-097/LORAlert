#pragma once
#include <string>
#include <array>
#include <cstdint>

namespace Protocol {
using std::string;
constexpr size_t MaxPacket = 240;
constexpr size_t Chunk = 19;

inline bool hex(const string &s, size_t size) {
    return s.size() == size && s.find_first_not_of("0123456789ABCDEF") == string::npos;
}
inline bool nodeId(const string &s) {
    return hex(s, 12) && s != "000000000000" && s != "FFFFFFFFFFFF";
}
inline bool field(const string &s, size_t size, bool body=false) {
    if (s.empty() || s.size() > size || s.find_first_not_of(' ') == string::npos) return false;
    for (unsigned char c : s) if (c < 32 || c == 127 || (!body && c == '|')) return false;
    return true;
}
inline bool timeOfDay(const string &s) {
    return s.size() == 5 && s[2] == ':' && s.substr(0,2) <= "23"
        && s[3] <= '5' && (s.substr(0,2)+s.substr(3)).find_first_not_of("0123456789") == string::npos;
}
inline bool zone(const string &s) {
    return s=="C" || s=="NO" || s=="NE" || s=="SO" || s=="SE";
}

// El último campo puede contener el separador.
template<size_t N> bool split(const string &s, std::array<string,N> &fields) {
    if (s.size() > MaxPacket) return false;
    size_t pos=0;
    for (size_t i=0; i<N-1; ++i) {
        const auto end=s.find('|',pos);
        if (end==string::npos) return false;
        fields[i]=s.substr(pos,end-pos);
        pos=end+1;
    }
    fields[N-1]=s.substr(pos);
    return true;
}

inline string outgoing(const string &command, const string &self, const string &name) {
    std::array<string,7> f;
    if (!split(command,f) || f[0]!="S1" || !nodeId(f[1]) || f[1]==self ||
        !hex(f[2],8) || !timeOfDay(f[3]) || !zone(f[4]) || !field(f[5],24) ||
        !field(f[6],140,true) || !field(name,24) || !nodeId(self)) return {};
    return "L1|"+self+"|"+f[1]+"|"+f[2]+"|"+f[3]+"|"+f[4]+"|"+name+"|"+f[5]+"|"+f[6];
}

class Inbox {
    std::array<string,64> seen{};
    size_t cursor=0;
public:
    bool accept(const string &packet, const string &self) {
        std::array<string,9> f;
        if (!split(packet,f) || f[0]!="L1" || f[2]!=self || !nodeId(f[1]) || f[1]==self ||
            !hex(f[3],8) || !timeOfDay(f[4]) || !zone(f[5]) || !field(f[6],24) ||
            !field(f[7],24) || !field(f[8],140,true)) return false;
        const string key=f[1]+f[3];
        for (const auto &old : seen) if (old==key) return false;
        seen[cursor++ % seen.size()]=key;
        return true;
    }
};

// Cabecera BLE: bit 7 = último, bits 0..6 = índice. Siempre cabe en ATT con MTU 23.
class Decoder {
    string buffer;
    int expected=0;
public:
    string push(const uint8_t *data, size_t n) {
        if (n<2 || n>20) { expected=-1; return {}; }
        int index=data[0]&127;
        if (!index) { buffer.clear(); expected=0; }
        if (index!=expected || buffer.size()+n-1>MaxPacket) { expected=-1; return {}; }
        ++expected;
        buffer.append(reinterpret_cast<const char*>(data+1),n-1);
        if (!(data[0]&128)) return {};
        expected=-1;
        return buffer;
    }
};
}
