#include "snow_effect.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <thread>

namespace {
constexpr double kFrameSeconds = 0.032;          // ~30 fps
constexpr double kFallSpeedMin = 6.0;            // cells/sec, near-constant vertical fall
constexpr double kFallSpeedMax = 10.0;
constexpr double kMassPerFlake = 2.0;            // drift mass added per landed flake
constexpr double kMaxSurface = 12.0;             // max drift height in cells
constexpr double kSpreadRate = 6.0;              // mass spread rate between columns (cells/sec)
constexpr double kColourRefreshSec = 1.5;        // how often drift cell colours are re-rolled
constexpr double kCrunchThreshold = 0.25;        // min surface change (cells) to re-roll a column's colours
}

SnowEffect::SnowEffect(ITerminal& term, Config cfg)
    : term_(term), cfg_(cfg) {}

int SnowEffect::targetFlakeCount() const {
    int base = cols_ * rows_ / 12;
    switch (cfg_.density) {
        case Density::Light:  return base / 2;
        case Density::Medium: return base;
        case Density::Heavy:  return base * 2;
    }
    return base;
}

wchar_t SnowEffect::randomFlakeChar() {
    static const wchar_t glyphs[] = {
        L'\u2744', // ❄ snowflake
        L'\u273B', // ✻
        L'\u273C', // ✼
        L'\u2217', // ∗
        L'\u2745', // ❅
        L'\u00B7', // ·
        L'\u00B7',
        L'\u00B7'
    };
    std::uniform_int_distribution<int> d(0, 7);
    return glyphs[d(rng_)];
}

void SnowEffect::spawnFlake(Flake& f, bool anywhere) {
    std::uniform_real_distribution<double> xd(-cols_ * 0.25, cols_ * 1.25);
    std::uniform_real_distribution<double> yd(0.0, rows_);
    std::uniform_real_distribution<double> vd(kFallSpeedMin, kFallSpeedMax);
    std::uniform_real_distribution<double> ph(0.0, 6.2831853);

    f.x = xd(rng_);
    f.y = anywhere ? yd(rng_) : -1.0 - std::abs(xd(rng_)) * 0.5;
    f.vy = vd(rng_);
    f.noisePhase = ph(rng_);
    f.ch = randomFlakeChar();

    // Mostly white with a faint blue tint on some flakes
    std::uniform_int_distribution<int> tint(0, 9);
    if (tint(rng_) == 0) {
        f.colour = Colour{220, 230, 255};
    } else {
        f.colour = Colour{245, 245, 250};
    }
}

void SnowEffect::updateFlakes(double dt) {
    // Global wind: slow sine sweep plus gusts
    double t = std::chrono::duration<double>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
    double windPhase = 2.0 * 3.14159265 * t / cfg_.windPeriodSec;
    double globalWind = std::sin(windPhase) * 4.0 + std::sin(windPhase * 2.7) * 1.5;

    // Maintain flake population
    int target = targetFlakeCount();
    while ((int)flakes_.size() < target) {
        flakes_.emplace_back();
        spawnFlake(flakes_.back(), false);
    }

    for (auto& f : flakes_) {
        // Per-flake eddy: noise around the global wind
        double eddy = std::sin(t * 1.7 + f.noisePhase) * 2.5
                    + std::sin(t * 0.6 + f.noisePhase * 2.3) * 1.2;
        f.vx = globalWind + eddy;
        f.x += f.vx * dt;
        f.y += f.vy * dt;

        // Wrap horizontally so wind-blown flakes re-enter from the other side
        if (f.x < -cols_ * 0.25) f.x += cols_ * 1.5;
        if (f.x > cols_ * 1.25)  f.x -= cols_ * 1.5;

        int col = (int)std::lround(f.x);
        if (col >= 0 && col < cols_) {
            double groundY = rows_ - 1.0 - surface_[col];
            if (f.y >= groundY) {
                // Land: add mass, spread a little to neighbours, respawn
                drift_[col] += kMassPerFlake;
                if (col > 0)        drift_[col - 1] += kMassPerFlake * 0.35;
                if (col < cols_-1)  drift_[col + 1] += kMassPerFlake * 0.35;
                if (col > 1)        drift_[col - 2] += kMassPerFlake * 0.12;
                if (col < cols_-2)  drift_[col + 2] += kMassPerFlake * 0.12;
                spawnFlake(f, false);
                continue;
            }
        }

        // Respawn flakes that fall below the screen without landing (off-column)
        if (f.y > rows_ + 1.0) {
            spawnFlake(f, false);
        }
    }
}

void SnowEffect::updateDrift(double dt) {
    // Smooth mass into surface heights (piecewise-linear relaxation)
    std::vector<double> next(cols_);
    for (int c = 0; c < cols_; ++c) {
        double h = std::min(drift_[c] * 0.25, kMaxSurface);
        next[c] = h;
    }
    // Diffuse toward neighbours so the drift forms smooth slopes
    for (int c = 0; c < cols_; ++c) {
        int l = c > 0 ? c - 1 : c;
        int r = c < cols_ - 1 ? c + 1 : c;
        double avg = (next[l] + next[c] + next[r]) / 3.0;
        surface_[c] += (avg - surface_[c]) * std::min(1.0, kSpreadRate * dt);
    }

    // Slow melt/compaction toward equilibrium: shed mass when tall
    double melt = cfg_.meltRate * dt;
    for (int c = 0; c < cols_; ++c) {
        if (surface_[c] > 0.05) {
            double shed = surface_[c] * melt;
            surface_[c] -= shed;
            drift_[c] -= shed * 4.0; // keep mass roughly consistent with height
            if (drift_[c] < 0) drift_[c] = 0;
        }
    }

    // Refresh drift cell colours only where the snow level changed most,
    // so isolated cells 'crunch' as the snow compacts instead of the whole
    // texture re-rolling at once.
    colourTimer_ -= dt;
    if (colourTimer_ <= 0.0) {
        colourTimer_ = kColourRefreshSec;
        for (int c = 0; c < cols_; ++c) {
            double change = std::abs(surface_[c] - prevSurface_[c]);
            if (change < kCrunchThreshold) continue; // leave this column as is
            int height = (int)std::lround(surface_[c]);
            for (int k = 0; k < height; ++k) {
                int r = rows_ - 1 - k;
                if (r < 0) break;
                driftColours_[r * cols_ + c] = driftColour(c, k);
            }
        }
        prevSurface_ = surface_;
    }
}

Colour SnowEffect::driftColour(int col, int depth) {
    // depth: 0 = surface cell, deeper = more packed. Predominantly white,
    // grey texture, occasional light-blue tint.
    std::uniform_int_distribution<int> d(0, 19);
    int v = d(rng_);
    if (v == 0) return Colour{190, 215, 240};  // light blue sparkle
    if (v < 5)  return Colour{170, 170, 175};  // grey texture
    if (v < 9)  return Colour{200, 200, 205};  // lighter grey
    return Colour{240, 242, 245};              // near-white
}

void SnowEffect::render() {
    colourSet_ = false;

    // Background: black
    for (int r = 0; r < rows_; ++r) {
        for (int c = 0; c < cols_; ++c) {
            grid_[r][c] = Cell{L' ', Colour{0, 0, 0}};
        }
    }

    // Drift: fill from bottom up to surface height
    for (int c = 0; c < cols_; ++c) {
        int height = (int)std::lround(surface_[c]);
        for (int k = 0; k < height; ++k) {
            int r = rows_ - 1 - k;
            if (r < 0) break;
            wchar_t ch = (k == height - 1) ? L'\u2591'   // ░ soft top edge
                                           : (k % 2 ? L'\u2592' : L'\u2593'); // ▒▓ texture
            grid_[r][c] = Cell{ch, driftColours_[r * cols_ + c]};
        }
        // Partial cell for fractional height
        double frac = surface_[c] - height;
        if (frac > 0.5 && rows_ - 1 - height >= 0) {
            grid_[rows_ - 1 - height][c] = Cell{L'\u2591', Colour{235, 238, 242}};
        }
    }

    // Falling flakes on top
    for (const auto& f : flakes_) {
        int r = (int)std::lround(f.y);
        int c = (int)std::lround(f.x);
        if (r >= 0 && r < rows_ && c >= 0 && c < cols_) {
            grid_[r][c] = Cell{f.ch, f.colour};
        }
    }

    // Diff against previous frame
    for (int r = 0; r < rows_; ++r) {
        for (int c = 0; c < cols_; ++c) {
            const Cell& cur = grid_[r][c];
            const Cell& prev = prevGrid_[r][c];
            if (cur.ch == prev.ch &&
                cur.colour.r == prev.colour.r &&
                cur.colour.g == prev.colour.g &&
                cur.colour.b == prev.colour.b) {
                continue;
            }
            term_.moveCursor(r, c);
            if (!colourSet_ ||
                cur.colour.r != lastColour_.r ||
                cur.colour.g != lastColour_.g ||
                cur.colour.b != lastColour_.b) {
                term_.setColour(cur.colour);
                lastColour_ = cur.colour;
                colourSet_ = true;
            }
            term_.writeCharRaw(cur.ch);
            prevGrid_[r][c] = cur;
        }
    }

    term_.flush();
}

void SnowEffect::run() {
    rows_ = term_.rows();
    cols_ = term_.cols();

    term_.clear();
    term_.flush();
    term_.hideCursor();
    term_.setBackgroundColor(Colour{0, 0, 0});

    grid_.assign(rows_, std::vector<Cell>(cols_));
    prevGrid_.assign(rows_, std::vector<Cell>(cols_));
    for (auto& row : prevGrid_)
        for (auto& cell : row) cell.ch = 0; // force first-frame draw

    drift_.assign(cols_, 0.0);
    surface_.assign(cols_, 0.0);
    driftColours_.assign(rows_ * cols_, Colour{});
    prevSurface_.assign(cols_, 0.0);
    colourTimer_ = 0.0; // force a refresh on the first frame
    flakes_.clear();

    auto frameStart = std::chrono::steady_clock::now();
    auto lastUpdate = frameStart;

    while (true) {
        auto now = std::chrono::steady_clock::now();
        double dt = std::chrono::duration<double>(now - lastUpdate).count();
        lastUpdate = now;
        dt = std::min(dt, 0.1); // clamp after stalls

        KeyResult k = term_.pollKey();
        if (k.pressed && k.key == 0x1B) break; // ESC quits

        updateFlakes(dt);
        updateDrift(dt);
        render();

        auto elapsed = std::chrono::duration<double>(std::chrono::steady_clock::now() - frameStart).count();
        double sleepFor = kFrameSeconds - elapsed;
        if (sleepFor > 0) {
            std::this_thread::sleep_for(
                std::chrono::duration<double>(sleepFor));
        }
        frameStart = std::chrono::steady_clock::now();
    }

    term_.showCursor();
}