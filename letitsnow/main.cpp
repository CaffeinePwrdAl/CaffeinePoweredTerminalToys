#include "windows_terminal.h"
#include "snow_effect.h"
#include <cstring>
#include <string>
#include <iostream>

int main(int argc, char** argv) {
    SnowEffect::Config cfg;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--density" && i + 1 < argc) {
            std::string v = argv[++i];
            if (v == "light")       cfg.density = SnowEffect::Density::Light;
            else if (v == "medium") cfg.density = SnowEffect::Density::Medium;
            else if (v == "heavy")  cfg.density = SnowEffect::Density::Heavy;
            else {
                std::cerr << "Unknown density '" << v
                          << "' (use light, medium, or heavy)\n";
                return 1;
            }
        } else if (arg == "--help") {
            std::cout << "Usage: letitsnow [--density light|medium|heavy]\n"
                      << "Press ESC to quit.\n";
            return 0;
        }
    }

    WindowsTerminal term;
    term.init();

    SnowEffect effect(term, cfg);
    effect.run();

    term.shutdown();
    return 0;
}