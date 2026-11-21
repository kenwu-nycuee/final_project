// terminal.h -- tiny helpers for real-time terminal games.
// Works on Linux and macOS (and Windows via WSL). Uses only POSIX headers.
//
//   initTerminal()   call once at program start (raw mode, hide cursor)
//   readKey()        non-blocking: returns a key, or KEY_NONE if nothing pressed
//   waitForKey(keys) waits until one of the keys in `keys` is pressed and returns it
//   clearScreen()    wipe the whole screen
//   moveCursorHome() move the cursor to the top-left (redraw without flicker)
//   sleepMs(ms)      pause for ms milliseconds
//
// The terminal is restored automatically when the program exits or gets Ctrl+C.

#ifndef TERMINAL_H
#define TERMINAL_H

#include <termios.h>
#include <unistd.h>
#include <sys/select.h>
#include <csignal>
#include <cctype>
#include <string>
#include <cstdio>
#include <cstdlib>
#include <chrono>
#include <thread>

const int KEY_NONE  = -1;
const int KEY_UP    = 1000;   // arrow keys are mapped to these codes
const int KEY_DOWN  = 1001;
const int KEY_LEFT  = 1002;
const int KEY_RIGHT = 1003;

static struct termios g_originalTermios;
static bool g_rawModeOn = false;

inline void restoreTerminal() {
    if (g_rawModeOn) {
        tcsetattr(STDIN_FILENO, TCSAFLUSH, &g_originalTermios);
        g_rawModeOn = false;
    }
    std::printf("\033[0m\033[?25h");   // reset colors, show cursor
    std::fflush(stdout);
}

inline void handleSignal(int) {
    restoreTerminal();
    std::printf("\n");
    std::_Exit(1);
}

inline void initTerminal() {
    if (isatty(STDIN_FILENO) && tcgetattr(STDIN_FILENO, &g_originalTermios) == 0) {
        struct termios raw = g_originalTermios;
        raw.c_lflag &= ~(ICANON | ECHO);   // no line buffering, no echo
        raw.c_cc[VMIN] = 0;                 // read() returns immediately
        raw.c_cc[VTIME] = 0;
        tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw);
        g_rawModeOn = true;
    }
    std::atexit(restoreTerminal);
    std::signal(SIGINT, handleSignal);
    std::signal(SIGTERM, handleSignal);
    std::printf("\033[?25l");               // hide cursor
    std::fflush(stdout);
}

// Returns true if a byte is waiting on stdin.
inline bool kbhit() {
    fd_set fds;
    FD_ZERO(&fds);
    FD_SET(STDIN_FILENO, &fds);
    struct timeval tv = {0, 0};
    return select(STDIN_FILENO + 1, &fds, NULL, NULL, &tv) > 0;
}

// Non-blocking key read. Letters are returned as-is ('w', 'A', ' ', '\n', ...),
// arrow keys as KEY_UP / KEY_DOWN / KEY_LEFT / KEY_RIGHT.
inline int readKey() {
    if (!kbhit()) return KEY_NONE;
    unsigned char c;
    if (read(STDIN_FILENO, &c, 1) != 1) return KEY_NONE;
    if (c == 27) {                          // escape sequence, e.g. ESC [ A
        unsigned char seq[2];
        if (!kbhit() || read(STDIN_FILENO, &seq[0], 1) != 1) return 27;
        if (!kbhit() || read(STDIN_FILENO, &seq[1], 1) != 1) return 27;
        if (seq[0] == '[') {
            if (seq[1] == 'A') return KEY_UP;
            if (seq[1] == 'B') return KEY_DOWN;
            if (seq[1] == 'C') return KEY_RIGHT;
            if (seq[1] == 'D') return KEY_LEFT;
        }
        return KEY_NONE;
    }
    return c;
}

// Throw away any keys still waiting (e.g. before a "press any key" screen).
inline void flushKeys() {
    while (readKey() != KEY_NONE) {}
}

inline void clearScreen()    { std::printf("\033[2J\033[H"); std::fflush(stdout); }
inline void moveCursorHome() { std::printf("\033[H"); }

inline void sleepMs(int ms) {
    std::this_thread::sleep_for(std::chrono::milliseconds(ms));
}

// Waits until the player presses one of the characters in `keys`
// (letters are matched case-insensitively) and returns it in lowercase.
// Example: waitForKey("rq") returns 'r' or 'q'.
inline char waitForKey(const std::string& keys) {
    flushKeys();
    while (true) {
        int key = readKey();
        if (key != KEY_NONE && key < 256) {
            char ch = std::tolower(key);
            if (keys.find(ch) != std::string::npos) return ch;
        }
        sleepMs(20);
    }
}

#endif
