#pragma once
#include "terminal.h"
#include <vector>
#include <string>
#include <random>
#include <chrono>

class MatrixEffect {
public:
    struct Config {
        int    trailLenMin      = 12;
        int    trailLenMax      = 30;
        double speedMin         = 0.5;
        double speedMax         = 3.0;
        int    initialOffsetMax = 20;
        bool   sistersMode      = false;
        bool   skipIntro        = false;
        bool   slowMo           = false;
        bool   safeMode         = false;
    };

    explicit MatrixEffect(ITerminal& term, const Config& cfg = {});
    void run();
    void runPerf();

private:
    struct Cell {
        wchar_t  c      = L' ';
        int    age    = -1;
        Colour colour{};
    };

    struct Stream {
        int    headRow    = 0;
        double speed      = 1.0;
        int    trailLen   = 8;
        wchar_t  ch         = L'0';
        Colour baseColour{};
        int    shade      = 2;   // 0=dim … 4=bright
        bool   active     = true;
        int    charIdx    = 0;   // ordered character index (safe mode)
    };

    struct PrevCell {
        wchar_t   c = L' ';
        uint8_t r = 0;
        uint8_t g = 0;
        uint8_t b = 0;
    };

    ITerminal&              term_;
    Config                  cfg_;
    std::vector<std::vector<Cell>> grid_;
    std::vector<Stream>     streams_;
    std::mt19937            rng_;
    Colour                  activeColour_{0, 200, 0};

    // Sisters mode: sine-wave cycling green probability
    std::chrono::steady_clock::time_point lastSistersChange_{};
    std::vector<Colour>     columnColours_;

    // Diff-based rendering state
    std::vector<std::vector<PrevCell>> prevGrid_;
    int    curRow_    = 0;
    int    curCol_    = 0;
    Colour lastColour_{};
    bool   colourSet_ = false;

    void showIntro();
    void initStreams();
    void resetStreams();
    void updateStreams();
    void render();
    wchar_t randomChar();
};
