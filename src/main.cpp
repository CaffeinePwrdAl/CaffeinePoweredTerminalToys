#include "windows_terminal.h"
#include "matrix_effect.h"
#include <string>
#include <cstdio>

int main(int argc, char* argv[]) {
    bool perfMode = false;
    bool sistersMode = false;
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--perf")
            perfMode = true;
        else if (arg == "--sisters")
            sistersMode = true;
    }

    WindowsTerminal term;
    term.init();

    MatrixEffect::Config cfg;
    cfg.sistersMode = sistersMode;
    MatrixEffect effect(term, cfg);
    if (perfMode)
        effect.runPerf();
    else
        effect.run();

    term.shutdown();
    return 0;
}
