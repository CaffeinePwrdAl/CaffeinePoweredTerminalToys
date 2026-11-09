#pragma once
#include <string>
#include <cstdint>

struct Colour {
    uint8_t r = 0;
    uint8_t g = 0;
    uint8_t b = 0;
};

struct KeyResult {
    bool pressed = false;
    wchar_t key = 0;
};

class ITerminal {
public:
    virtual ~ITerminal() = default;

    virtual void init() = 0;
    virtual void shutdown() = 0;
    virtual void clear() = 0;
    virtual void moveCursor(int row, int col) = 0;
    virtual void writeChar(wchar_t c, Colour colour) = 0;
    virtual void writeCharRaw(wchar_t c) = 0;
    virtual void setColour(Colour c) = 0;
    virtual void writeString(const std::wstring& s, Colour colour) = 0;
    virtual KeyResult pollKey() = 0;
    virtual void hideCursor() = 0;
    virtual void showCursor() = 0;
    virtual int rows() const = 0;
    virtual int cols() const = 0;
    virtual void setBackgroundColor(Colour c) = 0;
    virtual void flush() = 0;
};
