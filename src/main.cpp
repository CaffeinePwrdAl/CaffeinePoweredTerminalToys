#include "windows_terminal.h"
#include "matrix_effect.h"
#include <string>
#include <cstdio>

int main(int argc, char* argv[]) {
    bool perfMode = false;
    for (int i = 1; i < argc; ++i) {
        if (std::string(argv[i]) == "--perf")
            perfMode = true;
    }

    WindowsTerminal term;
    term.init();

    MatrixEffect effect(term);
    if (perfMode)
        effect.runPerf();
    else
        effect.run();

    term.shutdown();
    return 0;
}
