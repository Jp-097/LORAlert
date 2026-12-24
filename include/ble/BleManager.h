#pragma once
#include <string>
namespace BleManager {
bool init(const std::string &name);
void loop();
void enqueue(const std::string &frame);
}
