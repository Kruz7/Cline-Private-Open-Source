#pragma once
#pragma once
#include <string>

struct Config {
    bool aimbotEnabled = false;
    float aimFov = 90.0f;
    float espDistance = 300.0f;
    bool showBoxes = true;

    void Save(const std::string& file);
    void Load(const std::string& file);
};

extern Config g_Config;
