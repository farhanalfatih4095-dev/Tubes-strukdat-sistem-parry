# Parry Duel CMD

Game duel turn-based ala Sekiro (parry & posture) untuk Command Prompt, C++17, tanpa library eksternal.

## Build
Windows (MinGW/MSYS2) atau Linux/macOS:

    g++ -std=c++17 -Wall -Wextra -o parry_duel main.cpp combat.cpp ai_tree.cpp boss_list.cpp combat_log.cpp attack_queue.cpp input.cpp ui.cpp

Visual Studio: buat project Console C++17 kosong, tambahkan semua `.cpp` dan `.h` (kecuali `tests.cpp`).

Uji unit (46 pemeriksaan):

    g++ -std=c++17 -o tests tests.cpp combat.cpp ai_tree.cpp boss_list.cpp combat_log.cpp attack_queue.cpp && ./tests

Opsi: `--seed N` (acak tetap), `--noclear` (tidak membersihkan layar), `--time N` (detik per keputusan, default 3), `--notimer` (tanpa batas waktu).

Permainan memakai **satu tombol tanpa Enter** dan **batas 3 detik per keputusan**. Bila waktu habis, pemain terkena serangan penuh tanpa sempat membalas. Waktu membaca log/bantuan (L / ?) tidak dihitung. Bila input dipipa (bukan terminal), batas waktu otomatis dimatikan untuk pengujian.

## Peta modul -> laporan
| File | Isi |
|---|---|
| boss_list.* | Singly Linked List tahap (appendStage, insertAfter, advance, destroy) |
| combat_log.* | Stack berantai: push/pop/peek, snapshot untuk Undo |
| attack_queue.* | Queue berantai (FIFO): antrean 2 serangan yang dijadwalkan (tidak ditampilkan ke pemain) |
| input.*      | Input satu tombol dengan batas waktu (conio di Windows, termios di Linux/macOS) |
| ai_tree.*    | Binary Decision Tree (4 node internal, 5 leaf) + 15% noise |
| combat.*     | Aturan Parry/Dodge/Attack/Heal, Deathblow, Stagger, regen posture |
| rng.h        | xorshift32 dengan state yang bisa disimpan (Undo tidak bisa re-roll) |
| ui.*, main.cpp | Tampilan ASCII dan loop permainan |
| memtrack.h   | Penghitung new/delete; dicetak di akhir program |
