#pragma once
#include <string>
namespace MeshNode {
bool init();
bool ready();
bool send(const std::string &packet);
void loop();
}
