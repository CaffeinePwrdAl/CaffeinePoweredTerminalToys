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
    void runPerf();

private:
    struct Cell {
        char   c      = ' ';
        int    age    = -1;
        Colour colour{};
    };

    struct Stream {
        int    headRow    = 0;
        double speed      = 1.0;
        int    trailLen   = 8;
        char   ch         = '0';
        Colour baseColour{};
        int    shade      = 2;   // 0=dim … 4=bright
        bool   active     = true;
    };

    struct PrevCell {
        char    c = ' ';
        uint8_t r = 0;
        uint8_t g = 0;
        uint8_t b = 0;
    };

    ITerminal&              term_;
    std::vector<std::vector<Cell>> grid_;
    std::vector<Stream>     streams_;
    std::mt19937            rng_;
    Colour                  activeColour_{0, 200, 0};

    // Diff-based rendering state
    std::vector<std::vector<PrevCell>> prevGrid_;
    int    curRow_    = 0;
    int    curCol_    = 0;
    Colour lastColour_{};
    bool   colourSet_ = false;

    void showIntro();
    void initStreams();
    void updateStreams();
    void render();
    char randomChar();
};
