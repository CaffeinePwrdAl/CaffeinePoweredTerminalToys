#pragma once
#include "terminal.h"
#include <vector>
#include <random>
#include <string>

class SnowEffect {
public:
    enum class Density { Light, Medium, Heavy };

    struct Config {
        Density density = Density::Medium;
        int windPeriodSec = 14;      // slow sine oscillation period for wind direction
        double meltRate = 0.05;      // fraction of drift mass shed per second toward equilibrium
    };

    struct Flake {
        double x = 0.0;              // column position (float, in cells)
        double y = 0.0;              // row position (float, in cells)
        double vx = 0.0;             // horizontal velocity (cells/sec)
        double vy = 0.0;             // vertical fall speed (cells/sec), ~constant
        double noisePhase = 0.0;     // per-flake phase for wind eddies
        wchar_t ch = L'\u00B7';      // snowflake glyph
        Colour colour{};
    };

    explicit SnowEffect(ITerminal& term, Config cfg = {});

    void run();

private:
    ITerminal& term_;
    Config cfg_;
    std::mt19937 rng_{std::random_device{}()};

    std::vector<Flake> flakes_;
    std::vector<double> drift_;      // accumulated snow mass per column
    std::vector<double> surface_;    // rendered surface height per column (cells)
    std::vector<Colour> driftColours_; // cached per-cell drift colours (refreshed slowly)
    std::vector<double> prevSurface_;  // last frame's surface heights, for change detection
    double colourTimer_ = 0.0;       // seconds until next drift colour refresh

    // front buffer for diff rendering
    struct Cell { wchar_t ch = L' '; Colour colour{}; };
    std::vector<std::vector<Cell>> grid_;
    std::vector<std::vector<Cell>> prevGrid_;

    int rows_ = 0;
    int cols_ = 0;
    bool colourSet_ = false;
    Colour lastColour_{};

    int targetFlakeCount() const;
    void spawnFlake(Flake& f, bool anywhere);
    void updateFlakes(double dt);
    void updateDrift(double dt);
    void render();
    wchar_t randomFlakeChar();
    Colour driftColour(int col, int depth);
};