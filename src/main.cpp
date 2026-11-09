#include "windows_terminal.h"
#include "matrix_effect.h"

int main() {
    WindowsTerminal term;
    term.init();

    MatrixEffect effect(term);
    effect.run();

    term.shutdown();
    return 0;
}
