#pragma once
#include <string>
namespace MessageBus {
void init();
void process();
void fromBle(const std::string &command);
void fromMesh(const std::string &packet);
void disconnected();
}
