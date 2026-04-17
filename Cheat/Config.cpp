#include "Config.hpp"
#include <fstream>
#include <sstream>

Config g_Config;

void Config::Save(const std::string& file) {
    std::ofstream ofs(file);
    if (ofs.is_open()) {
        ofs << "aimbotEnabled=" << (aimbotEnabled ? "1" : "0") << "\n";
        ofs << "aimFov=" << aimFov << "\n";
        ofs << "espDistance=" << espDistance << "\n";
        ofs << "showBoxes=" << (showBoxes ? "1" : "0") << "\n";
        ofs.close();
    }
}

void Config::Load(const std::string& file) {
    std::ifstream ifs(file);
    if (ifs.is_open()) {
        std::string line;
        while (std::getline(ifs, line)) {
            size_t pos = line.find('=');
            if (pos != std::string::npos) {
                std::string key = line.substr(0, pos);
                std::string value = line.substr(pos + 1);
                
                if (key == "aimbotEnabled") aimbotEnabled = (value == "1");
                else if (key == "aimFov") aimFov = std::stof(value);
                else if (key == "espDistance") espDistance = std::stof(value);
                else if (key == "showBoxes") showBoxes = (value == "1");
            }
        }
        ifs.close();
    }
}
