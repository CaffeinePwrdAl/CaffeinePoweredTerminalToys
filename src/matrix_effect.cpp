#include "matrix_effect.h"
#include <thread>
#include <cmath>
#include <random>
#include <chrono>
#include <vector>
#include <string>
#include <fstream>
#include <sstream>
#include <iomanip>

// ─── Character set ────────────────────────────────────────────────────────
static const wchar_t kChars[] =
    L"0123456789"
    L"ABCDEFGHIJKLMNOPQRSTUVWXYZ"
    L"\u30C0\u30CB\u30F5\u30C8\u30ED"
    L"\u30CD\u30CB\u30CF\u30CF\u30F1\u30F2"
    L"\u30E2\u30CB\u30CD\u30CB\u30CF\u30C8"
    L"\u30ED\u30F1\u30E2\u30CB\u30CD\u30CB";

// ─── Palette (true RGB) ───────────────────────────────────────────────────
static constexpr Colour kWhite       {255, 255, 255};
static constexpr Colour kBackground  {0,   15,  0  };
static constexpr Colour kGreen       {0,   200, 0  };
static constexpr Colour kCyan        {0,   200, 200};
static constexpr Colour kYellow      {200, 200, 0  };
static constexpr Colour kMagenta     {200, 0,   200};
static constexpr Colour kRed         {200, 0,   0  };
static constexpr Colour kBlue        {0,   0,   200};
static constexpr Colour kKnockFlash  {0,   40,  0  };
static constexpr Colour kBlack       {0,   0,   0  };

// ─── Shade brightness multipliers (0=dim … 4=bright) ──────────────────────
static const double kShadeScale[] = {0.2, 0.4, 0.6, 0.8, 1.0};

// ─── Sisters (pride flag) palette ──────────────────────────────────────────
static constexpr Colour kOrange      {255, 165, 0  };
static constexpr Colour kPurple      {128, 0,   128};
static constexpr Colour kPink        {255, 105, 180};
static constexpr Colour kLightBlue   {173, 216, 230};

// Six stripe colours (top-to-bottom in the flag → left-to-right in portrait)
static const Colour kSistersPalette[] = {
    kGreen,   // green
    kRed,     // red
    kOrange,  // orange
    kYellow,  // yellow
    kBlue,    // blue
    kPurple   // purple
};

// Triangle colours (centre of the flag in portrait orientation)
static const Colour kTrianglePalette[] = {
    kWhite,
    kPink,
    kLightBlue
};

// ─── Sine-wave green probability parameters ───────────────────────────────
static constexpr double kGreenProbMin   = 0.10;
static constexpr double kGreenProbMax   = 0.60;
static constexpr double kGreenProbMid   = (kGreenProbMin + kGreenProbMax) / 2.0;
static constexpr double kGreenProbAmp   = (kGreenProbMax - kGreenProbMin) / 2.0;
static constexpr double kGreenCycleSec  = 3.0;
static constexpr double kPi             = 3.14159265358979323846;

// ─── Block cursor (ASCII-safe solid block) ─────────────────────────────────
static constexpr wchar_t kBlockCursor = L'#';

// ─── Full-width character detection ────────────────────────────────────────
// East Asian Wide/Fullwidth characters occupy two terminal columns.
static bool isFullWidth(wchar_t c) {
    if (c < 0x1100) return false;
    if (c >= 0x1100 && c <= 0x115F) return true;   // Hangul Jamo
    if (c >= 0x2E80 && c <= 0x303E) return true;   // CJK Radicals, CJK Symbols
    if (c >= 0x3041 && c <= 0x3096) return true;   // Hiragana
    if (c >= 0x3099 && c <= 0x30FF) return true;   // Katakana
    if (c >= 0x3105 && c <= 0x312F) return true;   // Bopomofo
    if (c >= 0x3190 && c <= 0x31E3) return true;   // Kanbun, CJK Compatibility
    if (c >= 0x3200 && c <= 0x323E) return true;   // CJK Enclosed
    if (c >= 0x3250 && c <= 0x325F) return true;   // CJK Strokes
    if (c >= 0x328A && c <= 0x32B0) return true;   // CJK Fraction
    if (c >= 0x32C0 && c <= 0x33FF) return true;   // CJK Symbols
    if (c >= 0x4E00 && c <= 0x9FFF) return true;   // CJK Unified Ideographs
    if (c >= 0xA000 && c <= 0xA4CF) return true;   // Yi
    if (c >= 0xF900 && c <= 0xFAFF) return true;   // CJK Compatibility Ideographs
    if (c >= 0xFE30 && c <= 0xFE4F) return true;   // CJK Compatibility Forms
    if (c >= 0xFF01 && c <= 0xFF60) return true;   // Fullwidth Forms
    if (c >= 0xFFE0 && c <= 0xFFFD) return true;   // Halfwidth/Fullwidth
    return false;
}

MatrixEffect::MatrixEffect(ITerminal& term, const Config& cfg)
    : term_(term), cfg_(cfg), rng_(std::random_device{}())
{
}

void MatrixEffect::showIntro() {
    term_.clear();
    term_.flush();
    term_.hideCursor();
    term_.flush();

    const int r = term_.rows();
    const int c = term_.cols();

    // Type a line character-by-character with natural hesitation (green, like the film)
    // Uses a block-drawing character as a flashing "cursor" just after the last char.
    // After writing the block/space, we reposition back so the next char overwrites it.
    auto typeLine = [&](const std::wstring& text, int row) {
        auto lineStart = std::chrono::steady_clock::now();
        term_.moveCursor(row, 0);
        for (size_t i = 0; i < text.size(); ++i) {
            wchar_t ch = text[i];
            term_.writeChar(ch, kGreen);

            // Flashing block cursor just after last character
            int elapsedMs = std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now() - lineStart).count();
            bool flashOn = ((elapsedMs / 500) % 2) == 0;
            if (flashOn) {
                term_.writeChar(kBlockCursor, kGreen);
            } else {
                term_.writeCharRaw(L' ');
            }

            // Reposition to just after the last typed char so next iteration overwrites
            int colAfter = static_cast<int>(i) + 1;
            if (isFullWidth(ch)) colAfter += 1;
            term_.moveCursor(row, colAfter);

            term_.flush();

            int delay = 45 + static_cast<int>(rng_() % 35);
            // Extra hesitation at punctuation and spaces
            if (ch == L' ' || ch == L'.' || ch == L',' || ch == L'-')
                delay += 80 + static_cast<int>(rng_() % 180);
            std::this_thread::sleep_for(std::chrono::milliseconds(delay));
        }
    };

    // Line 1 – top of screen (row 0)
    typeLine(L"The Matrix has you...", 0);

    // Pause between lines
    std::this_thread::sleep_for(std::chrono::milliseconds(700));

    // Line 2 – three blank rows below (row 4)
    typeLine(L"Follow the white rabbit...", 4);

    // Pause between lines
    std::this_thread::sleep_for(std::chrono::milliseconds(700));

    // Line 3 – three blank rows below (row 8)
    typeLine(L"Knock knock, Neo.", 8);

    // Hesitate: flash the block cursor in place for 2.5s (5 × 0.5s)
    for (int i = 0; i < 5; ++i) {
        term_.moveCursor(8, 17);
        term_.writeChar(kBlockCursor, kGreen);
        term_.flush();
        std::this_thread::sleep_for(std::chrono::milliseconds(250));
        term_.moveCursor(8, 17);
        term_.writeCharRaw(L' ');
        term_.flush();
        std::this_thread::sleep_for(std::chrono::milliseconds(250));
    }

    // Two "knock" pulses: flash the entire screen a subtle dark green, then back to black.
    // Setting the background colour then clearing repaints the whole screen with it.
    for (int i = 0; i < 2; ++i) {
        // Pulse on: set bg to subtle green, clear fills screen
        term_.setBackgroundColor(kKnockFlash);
        term_.clear();
        term_.flush();
        std::this_thread::sleep_for(std::chrono::milliseconds(60));

        // Pulse off: set bg to black, clear fills screen black
        term_.setBackgroundColor(kBlack);
        term_.clear();
        term_.flush();
        std::this_thread::sleep_for(std::chrono::milliseconds(220));
    }

    // Reset background to black for the rain
    term_.setBackgroundColor(kBlack);
    term_.flush();

    // Clear for the rain
    term_.clear();
    term_.flush();
}

wchar_t MatrixEffect::randomChar() {
    std::uniform_int_distribution<int> dist(0, static_cast<int>(sizeof(kChars) / sizeof(wchar_t) - 2));
    return kChars[dist(rng_)];
}

void MatrixEffect::initStreams() {
    const int r = term_.rows();
    const int c = term_.cols();
    streams_.resize(c);
    columnColours_.resize(c);

    std::uniform_int_distribution<int> trailDist(cfg_.trailLenMin, cfg_.trailLenMax);
    std::uniform_real_distribution<double> speedDist(cfg_.speedMin, cfg_.speedMax);
    std::uniform_int_distribution<int> offsetDist(1, cfg_.initialOffsetMax);

    // Sisters mode: assign colour based on column position (portrait pride flag)
    int triangleStart = c / 3;
    int triangleEnd   = (2 * c) / 3;
    int nonTriCols    = c - (triangleEnd - triangleStart);
    int sectionWidth  = nonTriCols / 6;

    std::uniform_int_distribution<int> triDist(0, 2);

    // Record start time for sine-wave cycling
    lastSistersChange_ = std::chrono::steady_clock::now();

    // Compute initial green probability (t=0 → sin(0)=0 → midpoint)
    double initGreenProb = kGreenProbMid;

    for (int i = 0; i < c; ++i) {
        streams_[i].headRow    = -offsetDist(rng_);
        streams_[i].speed      = speedDist(rng_);
        streams_[i].trailLen   = trailDist(rng_);
        streams_[i].ch         = randomChar();
        streams_[i].shade      = static_cast<int>(rng_() % 5);
        streams_[i].active     = true;

        if (cfg_.sistersMode) {
            // Determine the column's "true" pride flag colour
            Colour trueColour;
            if (i >= triangleStart && i < triangleEnd) {
                trueColour = kTrianglePalette[triDist(rng_)];
            } else {
                int adjustedCol;
                if (i < triangleStart) {
                    adjustedCol = i;
                } else {
                    adjustedCol = i - (triangleEnd - triangleStart);
                }
                int stripeIdx = adjustedCol / sectionWidth;
                if (stripeIdx >= 6) stripeIdx = 5;
                trueColour = kSistersPalette[stripeIdx];
            }
            columnColours_[i] = trueColour;

            // Apply initial green override
            if ((rng_() % 1000) < static_cast<int>(initGreenProb * 1000)) {
                streams_[i].baseColour = kGreen;
            } else {
                streams_[i].baseColour = trueColour;
            }
        } else {
            streams_[i].baseColour = activeColour_;
        }
    }

    // Pre-fill: simulate enough frames so ~half the screen is covered
    for (int i = 0; i < r; ++i) {
        updateStreams();
    }

    // Initialise prevGrid_ to "all background" so first render writes everything
    prevGrid_.assign(r, std::vector<PrevCell>(c));
    for (int row = 0; row < r; ++row) {
        for (int col = 0; col < c; ++col) {
            prevGrid_[row][col] = {L' ', kBackground.r, kBackground.g, kBackground.b};
        }
    }

    // Reset cursor tracking
    curRow_ = 0;
    curCol_ = 0;
    colourSet_ = false;
}

void MatrixEffect::resetStreams() {
    const int r = term_.rows();
    const int c = term_.cols();

    std::uniform_int_distribution<int> offsetDist(1, cfg_.initialOffsetMax);

    for (int i = 0; i < c; ++i) {
        streams_[i].headRow = -offsetDist(rng_);
        streams_[i].shade    = static_cast<int>(rng_() % 5);
        streams_[i].active   = true;

        // Sisters mode: re-apply green probability using current sine wave
        if (cfg_.sistersMode) {
            double elapsedSec = std::chrono::duration<double>(
                std::chrono::steady_clock::now() - lastSistersChange_).count();
            double greenProb = kGreenProbMid + kGreenProbAmp * std::sin(
                2.0 * kPi * elapsedSec / kGreenCycleSec);

            if ((rng_() % 1000) < static_cast<int>(greenProb * 1000)) {
                streams_[i].baseColour = kGreen;
            } else {
                streams_[i].baseColour = columnColours_[i];
            }
        }
    }

    // Clear the grid
    for (int row = 0; row < r; ++row) {
        for (int col = 0; col < c; ++col) {
            grid_[row][col] = {L' ', -1, kBackground};
        }
    }

    // Reset prevGrid_ so everything gets written on next frame
    for (int row = 0; row < r; ++row) {
        for (int col = 0; col < c; ++col) {
            prevGrid_[row][col] = {L' ', kBackground.r, kBackground.g, kBackground.b};
        }
    }

    // Reset cursor tracking
    curRow_ = 0;
    curCol_ = 0;
    colourSet_ = false;
}

void MatrixEffect::updateStreams() {
    const int r = term_.rows();

    for (int col = 0; col < static_cast<int>(streams_.size()); ++col) {
        auto& s = streams_[col];

        if (!s.active) {
            // Stream is dying: check if the entire trail has faded out
            bool allDead = true;
            for (int row = 0; row < r; ++row) {
                if (grid_[row][col].age >= 0) {
                    allDead = false;
                    break;
                }
            }
            if (allDead) {
                // Re-enter from above
                s.active     = true;
                s.headRow    = -s.trailLen;
                s.shade      = static_cast<int>(rng_() % 5);

                // Sisters mode: re-assign colour using current sine-wave green probability
                if (cfg_.sistersMode) {
                    double elapsedSec = std::chrono::duration<double>(
                        std::chrono::steady_clock::now() - lastSistersChange_).count();
                    double greenProb = kGreenProbMid + kGreenProbAmp * std::sin(
                        2.0 * kPi * elapsedSec / kGreenCycleSec);

                    if ((rng_() % 1000) < static_cast<int>(greenProb * 1000)) {
                        s.baseColour = kGreen;
                    } else {
                        s.baseColour = columnColours_[col];
                    }
                }
            }
        } else {
            // Advance head with probability = speed (fractional)
            double frac = std::fmod(s.speed, 1.0);
            if (frac >= 1.0 || (rng_() % 1000) < static_cast<int>(frac * 1000)) {
                s.headRow++;
                if (s.headRow >= r) {
                    // Stream has run out: let the trail fade, then re-enter
                    s.active = false;
                }

                if (s.active && s.headRow >= 0 && s.headRow < r) {
                    grid_[s.headRow][col] = {L' ', -1, kBackground};
                    grid_[s.headRow][col].c      = randomChar();
                    grid_[s.headRow][col].age    = 0;
                    grid_[s.headRow][col].colour = s.baseColour;
                }
            }
        }

        // Age all cells in this column; mark expired ones (no screen write here)
        for (int row = 0; row < r; ++row) {
            auto& cell = grid_[row][col];
            if (cell.age >= 0) {
                cell.age++;
                if (cell.age > s.trailLen) {
                    cell.c      = L' ';
                    cell.age    = -1;
                    cell.colour = kBackground;
                }
            }
        }
    }
}

void MatrixEffect::render() {
    const int r = term_.rows();
    const int c = term_.cols();

    for (int row = 0; row < r; ++row) {
        for (int col = 0; col < c; ++col) {
            const auto& cell = grid_[row][col];

            wchar_t ch;
            Colour cellColour;

            if (cell.age < 0) {
                ch = L' ';
                cellColour = kBackground;
            } else {
                ch = cell.c;
                const auto& s = streams_[col];
                double scale = kShadeScale[s.shade];

                if (cell.age == 0) {
                    cellColour = kWhite;
                } else {
                    // t goes from 1.0 (age 1, full brightness) to 0.0 (age trailLen, fully faded)
                    double t = 1.0 - static_cast<double>(cell.age - 1) / static_cast<double>(s.trailLen);
                    if (t < 0.0) t = 0.0;

                    // Interpolate from base colour (at shade scale) toward background
                    cellColour.r = static_cast<uint8_t>(kBackground.r + (s.baseColour.r * scale - kBackground.r) * t);
                    cellColour.g = static_cast<uint8_t>(kBackground.g + (s.baseColour.g * scale - kBackground.g) * t);
                    cellColour.b = static_cast<uint8_t>(kBackground.b + (s.baseColour.b * scale - kBackground.b) * t);
                }
            }

            // Quantise colour to 16 levels per channel (step of 16)
            uint8_t qr = (cellColour.r / 16) * 16;
            uint8_t qg = (cellColour.g / 16) * 16;
            uint8_t qb = (cellColour.b / 16) * 16;

            // Compare to previous frame – skip if unchanged
            const auto& prev = prevGrid_[row][col];
            if (prev.c == ch && prev.r == qr && prev.g == qg && prev.b == qb) {
                continue;
            }

            // Position cursor only when it isn't already at this cell
            if (curRow_ != row || curCol_ != col) {
                term_.moveCursor(row, col);
                curRow_ = row;
                curCol_ = col;
            }

            // Emit colour escape only when it changes
            if (!colourSet_ || qr != lastColour_.r || qg != lastColour_.g || qb != lastColour_.b) {
                term_.setColour({qr, qg, qb});
                lastColour_ = {qr, qg, qb};
                colourSet_ = true;
            }

            term_.writeCharRaw(ch);
            curCol_ += isFullWidth(ch) ? 2 : 1;

            // Update previous-frame buffer
            prevGrid_[row][col] = {ch, qr, qg, qb};
        }
    }

    // Single flush: all buffered escapes and characters written in one syscall
    term_.flush();
}

void MatrixEffect::run() {
    showIntro();

    const int r = term_.rows();
    const int c = term_.cols();
    grid_.assign(r, std::vector<Cell>(c));

    initStreams();
    term_.clear();
    term_.flush();

    auto frameStart = std::chrono::high_resolution_clock::now();
    constexpr auto kFrameDuration = std::chrono::milliseconds(132);

    while (true) {
        KeyResult kr = term_.pollKey();
        if (kr.pressed) {
            if (kr.key == 0x1B) {
                break;
            } else if (kr.key == L' ') {
                resetStreams();
            } else {
                static const Colour palette[] = {
                    kGreen, kCyan, kYellow, kMagenta, kRed, kBlue
                };
                static int idx = 0;
                idx = (idx + 1) % 6;
                activeColour_ = palette[idx];
            }
        }

        updateStreams();
        render();

        auto now = std::chrono::high_resolution_clock::now();
        auto elapsed = now - frameStart;
        if (elapsed < kFrameDuration)
            std::this_thread::sleep_for(kFrameDuration - elapsed);
        frameStart = now;
    }
}

void MatrixEffect::runPerf() {
    const int r = term_.rows();
    const int c = term_.cols();
    grid_.assign(r, std::vector<Cell>(c));

    initStreams();
    term_.clear();
    term_.flush();
    term_.hideCursor();
    term_.flush();

    constexpr auto kDuration = std::chrono::seconds(10);
    auto start = std::chrono::high_resolution_clock::now();
    int frames = 0;
    double totalUpdateMs = 0.0;
    double totalRenderMs = 0.0;
    double totalPollMs = 0.0;

    while (true) {
        // Poll
        auto t0 = std::chrono::high_resolution_clock::now();
        term_.pollKey();
        auto t1 = std::chrono::high_resolution_clock::now();
        totalPollMs += std::chrono::duration<double, std::milli>(t1 - t0).count();

        // Update
        t0 = std::chrono::high_resolution_clock::now();
        updateStreams();
        t1 = std::chrono::high_resolution_clock::now();
        totalUpdateMs += std::chrono::duration<double, std::milli>(t1 - t0).count();

        // Render (includes flush)
        t0 = std::chrono::high_resolution_clock::now();
        render();
        t1 = std::chrono::high_resolution_clock::now();
        totalRenderMs += std::chrono::duration<double, std::milli>(t1 - t0).count();

        frames++;

        auto now = std::chrono::high_resolution_clock::now();
        if (now - start >= kDuration)
            break;
    }

    double elapsedSec = std::chrono::duration<double>(
        std::chrono::high_resolution_clock::now() - start).count();
    double fps = static_cast<double>(frames) / elapsedSec;

    // Write result to dated log file (append)
    auto now = std::chrono::system_clock::now();
    auto timeT = std::chrono::system_clock::to_time_t(now);
    std::tm tm{};
#ifdef _WIN32
    localtime_s(&tm, &timeT);
#else
    localtime_r(&timeT, &tm);
#endif

    std::ostringstream oss;
    oss << "=== Perf Run: "
        << std::put_time(&tm, "%Y-%m-%d %H:%M:%S")
        << " ===\n"
        << "Resolution: " << c << "x" << r << "\n"
        << "Frames: " << frames << "\n"
        << "Elapsed: " << std::fixed << std::setprecision(3) << elapsedSec << "s\n"
        << "FPS: " << std::fixed << std::setprecision(1) << fps << "\n"
        << "Avg per frame:\n"
        << "  Poll:   " << std::fixed << std::setprecision(2) << (totalPollMs / frames) << " ms\n"
        << "  Update: " << std::fixed << std::setprecision(2) << (totalUpdateMs / frames) << " ms\n"
        << "  Render: " << std::fixed << std::setprecision(2) << (totalRenderMs / frames) << " ms\n"
        << "  Total:  " << std::fixed << std::setprecision(2) << ((totalPollMs + totalUpdateMs + totalRenderMs) / frames) << " ms\n"
        << "\n";

    std::ofstream out("perf_log.txt", std::ios::app);
    out << oss.str();
    out.close();

    term_.showCursor();
    term_.flush();
}
