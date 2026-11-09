#include "matrix_effect.h"
#include <thread>
#include <cmath>
#include <random>
#include <chrono>
#include <vector>
#include <string>

// ─── Character set (digits, katakana-ish, letters) ────────────────────────
static const char kChars[] =
    "0123456789"
    "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
    "アイウエオカキクケコサシスセソタチツテト"
    "ナニヌネノハヒフヘホマミムメモヤユヨラリルレロワヲン";

MatrixEffect::MatrixEffect(ITerminal& term)
    : term_(term), rng_(std::random_device{}())
{
}

void MatrixEffect::showIntro() {
    term_.clear();
    term_.hideCursor();

    const int r = term_.rows();
    const int c = term_.cols();

    // "Go find the white rabbit." – centred, green
    const std::string line1 = "Go find the white rabbit.";
    const std::string line2 = "";
    const std::string line3 = "You're here.";

    auto centre = [&](const std::string& s) -> int {
        return (c - static_cast<int>(s.size())) / 2;
    };

    int midRow = r / 2;
    term_.moveCursor(midRow - 1, centre(line1));
    term_.writeString(line1, Colour::BrightGreen);
    term_.moveCursor(midRow + 1, centre(line3));
    term_.writeString(line3, Colour::Green);

    // Hold for ~2.5 s
    std::this_thread::sleep_for(std::chrono::milliseconds(2500));
}

char MatrixEffect::randomChar() {
    std::uniform_int_distribution<int> dist(0, static_cast<int>(sizeof(kChars) - 2));
    return kChars[dist(rng_)];
}

void MatrixEffect::initStreams() {
    const int c = term_.cols();
    streams_.resize(c);
    for (int i = 0; i < c; ++i) {
        streams_[i].headRow  = -static_cast<int>(rng_() % 20);  // start above screen
        streams_[i].speed    = 0.5 + (rng_() % 100) / 40.0;      // 0.5 – 3.0
        streams_[i].trailLen = 12 + static_cast<int>(rng_() % 18); // 12 – 30
        streams_[i].ch       = randomChar();
    }
}

void MatrixEffect::updateStreams() {
    const int r = term_.rows();

    for (int col = 0; col < static_cast<int>(streams_.size()); ++col) {
        auto& s = streams_[col];

        // Advance head with probability = speed (fractional)
        double frac = std::fmod(s.speed, 1.0);
        if (frac >= 1.0 || (rng_() % 1000) < static_cast<int>(frac * 1000)) {
            s.headRow++;
            // Wrap: re-enter from above
            if (s.headRow >= r)
                s.headRow = -s.trailLen;

            // Spawn new head character
            if (s.headRow >= 0 && s.headRow < r) {
                grid_[s.headRow][col] = {' ', -1, Colour::Green}; // reset cell
                grid_[s.headRow][col].c      = randomChar();
                grid_[s.headRow][col].age    = 0;
                grid_[s.headRow][col].colour = activeColour_;
            }
        }

        // Age all cells in this column
        for (int row = 0; row < r; ++row) {
            auto& cell = grid_[row][col];
            if (cell.age >= 0) {
                cell.age++;
                if (cell.age > s.trailLen) {
                    cell.c      = ' ';
                    cell.age    = -1;
                    cell.colour = Colour::Green;
                }
            }
        }
    }
}

void MatrixEffect::render() {
    const int r = term_.rows();
    const int c = term_.cols();

    for (int row = 0; row < r; ++row) {
        term_.moveCursor(row, 0);

        // Batch the row into colour segments to minimise API calls.
        // Each row has at most 3 colour runs: White (head), BrightGreen (age 1), spawn colour.
        std::string buf;
        Colour curColour = Colour::Green;

        auto flush = [&]() {
            if (!buf.empty()) {
                term_.writeString(buf, curColour);
                buf.clear();
            }
        };

        for (int col = 0; col < c; ++col) {
            const auto& cell = grid_[row][col];
            char ch;
            Colour cellColour;

            if (cell.age < 0) {
                ch = ' ';
                cellColour = Colour::Green;
            } else if (cell.age == 0) {
                ch = cell.c;
                cellColour = Colour::White;
            } else if (cell.age == 1) {
                ch = cell.c;
                cellColour = Colour::BrightGreen;
            } else {
                ch = cell.c;
                cellColour = cell.colour;
            }

            if (cellColour != curColour) {
                flush();
                curColour = cellColour;
            }
            buf += ch;
        }
        flush();
    }
}

void MatrixEffect::run() {
    showIntro();

    const int r = term_.rows();
    const int c = term_.cols();
    grid_.assign(r, std::vector<Cell>(c));

    initStreams();
    term_.clear();

    auto frameStart = std::chrono::high_resolution_clock::now();
    constexpr auto kFrameDuration = std::chrono::milliseconds(16); // ~60 fps

    while (true) {
        // ── Poll for key input ──────────────────────────────────────────
        KeyResult kr = term_.pollKey();
        if (kr.pressed) {
            if (kr.key == 0x1B) {          // ESC
                break;
            }
            // Cycle colour on any other key
            static const Colour palette[] = {
                Colour::Green, Colour::Cyan, Colour::Yellow,
                Colour::Magenta, Colour::Red, Colour::Blue
            };
            static int idx = 0;
            idx = (idx + 1) % 6;
            activeColour_ = palette[idx];
        }

        // ── Update & render ────────────────────────────────────────────
        updateStreams();
        render();

        // ── Frame pacing ───────────────────────────────────────────────
        auto now = std::chrono::high_resolution_clock::now();
        auto elapsed = now - frameStart;
        if (elapsed < kFrameDuration)
            std::this_thread::sleep_for(kFrameDuration - elapsed);
        frameStart = now;
    }
}
