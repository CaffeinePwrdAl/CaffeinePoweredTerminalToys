#include "windows_terminal.h"
#include <cwchar>

void WindowsTerminal::init() {
    hConsole_ = GetStdHandle(STD_OUTPUT_HANDLE);
    hInput_   = GetStdHandle(STD_INPUT_HANDLE);
    CONSOLE_SCREEN_BUFFER_INFO info{};
    GetConsoleScreenBufferInfo(hConsole_, &info);
    size_ = info.dwSize;
    size_.Y -= 1;

    // Enable ANSI escape sequence processing (true colour)
    DWORD mode = 0;
    GetConsoleMode(hConsole_, &mode);
    SetConsoleMode(hConsole_, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);

    SetConsoleMode(hInput_, ENABLE_WINDOW_INPUT | ENABLE_EXTENDED_FLAGS);
}

void WindowsTerminal::shutdown() {
    flush();
    showCursor();
    // Reset to default white-on-black
    setColour({255, 255, 255});
    setBackgroundColor({0, 0, 0});
    flush();
}

void WindowsTerminal::clear() {
    buf_ += L"\x1b[2J\x1b[H";
}

void WindowsTerminal::moveCursor(int row, int col) {
    // VT coordinates are 1-based
    wchar_t esc[32];
    swprintf(esc, sizeof(esc) / sizeof(wchar_t), L"\x1b[%d;%dH", row + 1, col + 1);
    buf_ += esc;
}

void WindowsTerminal::setColour(Colour c) {
    wchar_t esc[32];
    swprintf(esc, sizeof(esc) / sizeof(wchar_t), L"\x1b[38;2;%d;%d;%dm", c.r, c.g, c.b);
    buf_ += esc;
}

void WindowsTerminal::setBackgroundColor(Colour c) {
    wchar_t esc[32];
    swprintf(esc, sizeof(esc) / sizeof(wchar_t), L"\x1b[48;2;%d;%d;%dm", c.r, c.g, c.b);
    buf_ += esc;
}

void WindowsTerminal::writeChar(wchar_t c, Colour colour) {
    setColour(colour);
    buf_ += c;
}

void WindowsTerminal::writeCharRaw(wchar_t c) {
    buf_ += c;
}

void WindowsTerminal::writeString(const std::wstring& s, Colour colour) {
    setColour(colour);
    buf_ += s;
}

KeyResult WindowsTerminal::pollKey() {
    DWORD events = 0;
    if (!GetNumberOfConsoleInputEvents(hInput_, &events) || events == 0)
        return {};

    wchar_t lastKey = 0;
    bool anyPressed = false;

    for (DWORD i = 0; i < events; ++i) {
        INPUT_RECORD rec{};
        DWORD read = 0;
        if (!ReadConsoleInput(hInput_, &rec, 1, &read))
            break;

        if (rec.EventType == KEY_EVENT && rec.Event.KeyEvent.bKeyDown) {
            wchar_t k = static_cast<wchar_t>(rec.Event.KeyEvent.wVirtualKeyCode);
            if (k == 0x1B)
                return {true, 0x1B};
            lastKey = k;
            anyPressed = true;
        }
    }

    if (anyPressed)
        return {true, lastKey};
    return {};
}

void WindowsTerminal::hideCursor() {
    buf_ += L"\x1b[?25l";
}

void WindowsTerminal::showCursor() {
    buf_ += L"\x1b[?25h";
}

int WindowsTerminal::rows() const { return size_.Y; }
int WindowsTerminal::cols() const { return size_.X; }

void WindowsTerminal::flush() {
    if (buf_.empty())
        return;
    DWORD written = 0;
    uint32_t numChars = static_cast<DWORD>(buf_.size());
    WriteConsoleW(hConsole_, buf_.data(), numChars, &written, nullptr);
    buf_.clear();
}
