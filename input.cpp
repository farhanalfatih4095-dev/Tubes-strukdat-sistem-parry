#include "input.h"
#include <cctype>
#include <cstdio>
#include <iostream>
#include <string>

#ifdef _WIN32
  #include <conio.h>
  #include <io.h>
  #include <windows.h>
#else
  #include <sys/select.h>
  #include <termios.h>
  #include <unistd.h>
#endif

namespace input {

bool isInteractive() {
#ifdef _WIN32
    return _isatty(_fileno(stdin)) != 0;
#else
    return isatty(0) != 0;
#endif
}

#ifndef _WIN32
namespace {
struct RawMode {     // mode non-kanonik hanya selama membaca satu tombol; dipulihkan otomatis
    termios old; bool ok;
    RawMode() {
        ok = tcgetattr(0, &old) == 0;
        if (ok) {
            termios t = old;
            t.c_lflag &= ~(tcflag_t)(ICANON | ECHO);
            t.c_cc[VMIN] = 0; t.c_cc[VTIME] = 0;
            tcsetattr(0, TCSANOW, &t);
            tcflush(0, TCIFLUSH);          // buang tombol sisa agar tidak terbaca sebagai jawaban
        }
    }
    ~RawMode() { if (ok) tcsetattr(0, TCSANOW, &old); }
};
}
#endif

// Mengembalikan tombol yang ditekan, 0 bila belum ada, -1 bila EOF.
static int pollKey(int waitMs) {
#ifdef _WIN32
    for (int waited = 0; waited <= waitMs; waited += 10) {
        if (_kbhit()) {
            int c = _getch();
            if (c == 0 || c == 0xE0) { _getch(); return 0; }   // tombol khusus (panah, dll.) diabaikan
            return c;
        }
        Sleep(10);
    }
    return 0;
#else
    fd_set fds; FD_ZERO(&fds); FD_SET(0, &fds);
    timeval tv; tv.tv_sec = 0; tv.tv_usec = waitMs * 1000;
    int r = select(1, &fds, nullptr, nullptr, &tv);
    if (r <= 0) return 0;
    unsigned char c;
    ssize_t n = read(0, &c, 1);
    if (n == 0) return -1;
    if (n < 0) return 0;
    return c;
#endif
}

Result readKey(char& out, int timeoutMs, int* elapsedMs, void (*onTick)(int)) {
    if (elapsedMs) *elapsedMs = 0;
    if (!isInteractive()) {                       // mode uji: satu baris, tanpa batas waktu
        std::printf(" Pilihan: "); std::fflush(stdout);
        std::string line;
        if (!std::getline(std::cin, line)) return IN_EOF;
        for (char ch : line) if (!std::isspace((unsigned char)ch)) { out = (char)std::toupper((unsigned char)ch); return IN_KEY; }
        out = '?';
        return IN_KEY;
    }
#ifndef _WIN32
    RawMode raw;
#else
    while (_kbhit()) _getch();                    // buang tombol sisa
#endif
    int elapsed = 0, shownSec = -1;
    while (true) {
        int remain = timeoutMs > 0 ? timeoutMs - elapsed : 0;
        if (timeoutMs > 0 && remain <= 0) { if (elapsedMs) *elapsedMs = elapsed; return IN_TIMEOUT; }
        int sec = timeoutMs > 0 ? (remain + 999) / 1000 : 0;
        if (sec != shownSec) {
            shownSec = sec;
            if (onTick) onTick(remain);
            else { std::printf("\r Pilihan: "); std::fflush(stdout); }
        }
        const int slice = 20;
        int c = pollKey(slice);
        elapsed += slice;
        if (c < 0) { if (elapsedMs) *elapsedMs = elapsed; return IN_EOF; }
        if (c == 0 || c == '\r' || c == '\n' || c == ' ') continue;     // Enter/spasi diabaikan
        if (std::isprint(c)) { out = (char)std::toupper(c); if (elapsedMs) *elapsedMs = elapsed; return IN_KEY; }
    }
}

}
