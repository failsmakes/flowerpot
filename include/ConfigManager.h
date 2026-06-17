#pragma once
#include "ConfigStruct.h"

class ConfigManager {
public:
    static Config cfg;

    static void begin();
    static void save();
    static void reset();
    static bool isValid();

private:
    static void load();
};
