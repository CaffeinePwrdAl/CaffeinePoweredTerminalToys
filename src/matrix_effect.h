#pragma once
#include "terminal.h"
#include <vector>
#include <string>
#include <random>
#include <chrono>

class MatrixEffect {
public:
    explicit MatrixEffect(ITerminal& term);
    void run();

private:
    struct Cell {
        char   c      = ' ';
        int    age    = -1;
        Colour colour = Colour::Green;
    };

    struct Stream {
        int    headRow  = 0;
        double speed    = 1.0;
        int    trailLen = 8;
        char   ch       = '0';
    };

    ITerminal&              term_;
    std::vector<std::vector<Cell>> grid_;
    std::vector<Stream>     streams_;
    std::mt19937            rng_;
    Colour                  activeColour_ = Colour::Green;

    void showIntro();
    void initStreams();
    void updateStreams();
    void render();
    char randomChar();
};
