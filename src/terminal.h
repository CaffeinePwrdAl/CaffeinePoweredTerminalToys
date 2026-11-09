#pragma once
#include <string>

enum class Colour {
    Green,
    BrightGreen,
    White,
    Red,
    Blue,
    Yellow,
    Cyan,
    Magenta
};

struct KeyResult {
    bool pressed = false;
    char key = 0;
};

class ITerminal {
public:
    virtual ~ITerminal() = default;

    virtual void init() = 0;
    virtual void shutdown() = 0;
    virtual void clear() = 0;
    virtual void moveCursor(int row, int col) = 0;
    virtual void writeChar(char c, Colour colour) = 0;
    virtual void writeString(const std::string& s, Colour colour) = 0;
    virtual KeyResult pollKey() = 0;
    virtual void hideCursor() = 0;
    virtual void showCursor() = 0;
    virtual int rows() const = 0;
    virtual int cols() const = 0;
};
