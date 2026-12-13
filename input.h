// input.h - input satu tombol dengan batas waktu (Windows: conio, Linux/macOS: termios)
#pragma once

namespace input {
    enum Result { IN_KEY, IN_TIMEOUT, IN_EOF };

    // true bila stdin adalah terminal sungguhan. Bila bukan (input dipipa untuk uji otomatis),
    // readKey membaca satu baris dan batas waktu diabaikan.
    bool isInteractive();

    // Membaca satu tombol (huruf besar) tanpa perlu Enter.
    //  timeoutMs <= 0 : tanpa batas waktu
    //  elapsedMs      : (opsional) waktu yang terpakai
    //  onTick         : (opsional) dipanggil saat awal dan setiap detik berganti, berisi sisa waktu (ms)
    Result readKey(char& out, int timeoutMs, int* elapsedMs, void (*onTick)(int remainingMs));
}
