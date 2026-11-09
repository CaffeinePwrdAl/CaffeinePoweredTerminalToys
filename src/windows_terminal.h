#pragma once
#include "terminal.h"
#include <windows.h>
#include <string>

class WindowsTerminal : public ITerminal {
public:
    void init() override;
    void shutdown() override;
    void clear() override;
    void moveCursor(int row, int col) override;
    void writeChar(char c, Colour colour) override;
    void writeCharRaw(char c) override;
    void setColour(Colour c) override;
    void writeString(const std::string& s, Colour colour) override;
    KeyResult pollKey() override;
    void hideCursor() override;
    void showCursor() override;
    int rows() const override;
    int cols() const override;
    void setBackgroundColor(Colour c) override;
    void flush() override;

private:
    HANDLE hConsole_ = nullptr;
    HANDLE hInput_   = nullptr;
    COORD  size_{};
    std::string buf_;
};
