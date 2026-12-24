#include "setup/SetupWizard.h"
#include "core/Protocol.h"
#include <Preferences.h>

std::string SetupWizard::name() {
    Preferences prefs;
    if (!prefs.begin("cfg", true)) return {};
    std::string value=prefs.getString("name","").c_str();
    prefs.end();
    return Protocol::field(value,24) ? value : "";
}

bool SetupWizard::saveName(const std::string &name) {
    Preferences prefs;
    if (!Protocol::field(name,24) || !prefs.begin("cfg",false)) return false;
    size_t bytes=prefs.putString("name",name.c_str());
    prefs.end();
    return bytes==name.size();
}
