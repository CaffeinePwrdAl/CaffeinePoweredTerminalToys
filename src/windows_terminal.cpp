#include "windows_terminal.h"

void WindowsTerminal::init() {
    hConsole_ = GetStdHandle(STD_OUTPUT_HANDLE);
    hInput_   = GetStdHandle(STD_INPUT_HANDLE);
    CONSOLE_SCREEN_BUFFER_INFO info{};
    GetConsoleScreenBufferInfo(hConsole_, &info);
    size_ = info.dwSize;

    SetConsoleMode(hInput_, ENABLE_WINDOW_INPUT | ENABLE_EXTENDED_FLAGS);
}

void WindowsTerminal::shutdown() {
    showCursor();
    SetConsoleTextAttribute(hConsole_, FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
}

void WindowsTerminal::clear() {
    CONSOLE_SCREEN_BUFFER_INFO info{};
    GetConsoleScreenBufferInfo(hConsole_, &info);
    COORD home{0, 0};
    DWORD cells = static_cast<DWORD>(size_.X * size_.Y);
    FillConsoleOutputCharacterA(hConsole_, ' ', cells, home, &cells);
    FillConsoleOutputAttribute(hConsole_, 7, cells, home, &cells);
    SetConsoleCursorPosition(hConsole_, home);
}

void WindowsTerminal::moveCursor(int row, int col) {
    COORD pos{static_cast<SHORT>(col), static_cast<SHORT>(row)};
    SetConsoleCursorPosition(hConsole_, pos);
}

WORD WindowsTerminal::toAttr(Colour c) {
    switch (c) {
        case Colour::Green:       return FOREGROUND_GREEN;
        case Colour::BrightGreen: return FOREGROUND_GREEN | FOREGROUND_INTENSITY;
        case Colour::White:       return FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_INTENSITY;
        case Colour::Red:         return FOREGROUND_RED | FOREGROUND_INTENSITY;
        case Colour::Blue:        return FOREGROUND_BLUE | FOREGROUND_INTENSITY;
        case Colour::Yellow:      return FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_INTENSITY;
        case Colour::Cyan:        return FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_INTENSITY;
        case Colour::Magenta:     return FOREGROUND_RED | FOREGROUND_BLUE | FOREGROUND_INTENSITY;
    }
    return 7;
}

void WindowsTerminal::writeChar(char c, Colour colour) {
    SetConsoleTextAttribute(hConsole_, toAttr(colour));
    char buf[1] = {c};
    DWORD written = 0;
    WriteConsoleA(hConsole_, buf, 1, &written, nullptr);
}

void WindowsTerminal::writeString(const std::string& s, Colour colour) {
    SetConsoleTextAttribute(hConsole_, toAttr(colour));
    DWORD written = 0;
    WriteConsoleA(hConsole_, s.data(), static_cast<DWORD>(s.size()), &written, nullptr);
}

KeyResult WindowsTerminal::pollKey() {
    DWORD events = 0;
    if (!GetNumberOfConsoleInputEvents(hInput_, &events) || events == 0)
        return {};

    // Drain ALL pending input events so the buffer doesn't build up.
    // If any of them is ESC, report that immediately.
    char lastKey = 0;
    bool anyPressed = false;

    for (DWORD i = 0; i < events; ++i) {
        INPUT_RECORD rec{};
        DWORD read = 0;
        if (!ReadConsoleInput(hInput_, &rec, 1, &read))
            break;

        if (rec.EventType == KEY_EVENT && rec.Event.KeyEvent.bKeyDown) {
            char k = static_cast<char>(rec.Event.KeyEvent.wVirtualKeyCode);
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
    CONSOLE_CURSOR_INFO ci{};
    GetConsoleCursorInfo(hConsole_, &ci);
    ci.bVisible = FALSE;
    SetConsoleCursorInfo(hConsole_, &ci);
}

void WindowsTerminal::showCursor() {
    CONSOLE_CURSOR_INFO ci{};
    GetConsoleCursorInfo(hConsole_, &ci);
    ci.bVisible = TRUE;
    SetConsoleCursorInfo(hConsole_, &ci);
}

int WindowsTerminal::rows() const { return size_.Y; }
int WindowsTerminal::cols() const { return size_.X; }
