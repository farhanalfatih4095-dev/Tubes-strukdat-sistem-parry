#include "ui.h"
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <string>

namespace ui {
bool clearEnabled = true;

void clearScreen() {
    if (!clearEnabled) { std::printf("\n"); return; }
#ifdef _WIN32
    std::system("cls");
#else
    std::printf("\033[2J\033[H");
#endif
}

static void bar(const char* label, int cur, int mx) {
    const int W = 20;
    int filled = mx > 0 ? cur * W / mx : 0;
    if (cur > 0 && filled == 0) filled = 1;
    std::printf(" %-4s [", label);
    for (int i = 0; i < W; i++) std::putchar(i < filled ? '#' : '-');
    std::printf("] %3d/%d", cur, mx);
}

void title() {
    clearScreen();
    std::printf("==================================================\n");
    std::printf("            P A R R Y   D U E L   C M D\n");
    std::printf("==================================================\n");
    std::printf(" Duel turn-based ala Sekiro: baca serangan musuh,\n");
    std::printf(" parry/dodge dengan tepat, dan hancurkan POSTURE-nya.\n");
    std::printf("--------------------------------------------------\n");
    help();
}

void help() {
    std::printf(" [P]arry  : tangkis SLASH/THRUST (posture musuh naik). SWEEP tidak bisa di-parry.\n");
    std::printf(" [D]odge  : hindari SWEEP + serangan balik. Terhadap SLASH/THRUST hanya mengurangi 50%%.\n");
    std::printf(" [A]ttack : serang langsung, tapi Anda tetap terkena serangan musuh.\n");
    std::printf(" [H]eal   : +30 HP, -20 posture (jumlah terbatas), tapi musuh tetap menyerang.\n");
    std::printf(" [U]ndo   : batalkan giliran terakhir (maks %d kali per boss).\n", rules::UNDO_PER_BOSS);
    std::printf(" Tekan satu tombol (tanpa Enter). Anda hanya punya %d detik per giliran;\n lewat dari itu Anda terkena serangan penuh tanpa sempat membalas.\n", rules::DECISION_TIME_MS / 1000);
    std::printf(" Posture 100 -> musuh: DEATHBLOW (HP -35%%). Anda: TERHUYUNG (1 giliran tak bisa bertindak).\n");
    std::printf("==================================================\n");
}

void drawBattle(const StageNode& st, int stageIdx, int stageTotal, int turn,
                const Fighter& p, const Fighter& e, Attack atk, int undoLeft,
                const CombatLogStack& log) {
    clearScreen();
    std::printf("==================================================\n");
    std::printf(" TAHAP %d/%d : %-24s Giliran %d\n", stageIdx, stageTotal, st.name, turn);
    std::printf("--------------------------------------------------\n");
    std::printf(" MUSUH"); bar("HP", e.hp, e.maxHp);  std::printf("\n");
    std::printf("      "); bar("POS", e.posture, 100); std::printf("\n");
    std::printf(" ANDA "); bar("HP", p.hp, p.maxHp);  std::printf("\n");
    std::printf("      "); bar("POS", p.posture, 100); std::printf("   Heal: %d\n", p.heals);
    std::printf("--------------------------------------------------\n");
    if (p.stagger) std::printf(" !! ANDA TERHUYUNG - tidak bisa bertindak giliran ini !!\n");
    std::printf(" >> Musuh bersiap: %s!\n", attackName(atk));
    std::printf("--------------------------------------------------\n");
    std::printf(" Log terakhir:\n");
    log.printRecent(2);
    std::printf("--------------------------------------------------\n");
    std::printf(" [P]arry  [D]odge  [A]ttack  [H]eal  [U]ndo(%d)  [L]og  [?]Bantuan  [Q]uit\n", undoLeft);
}

void showFullLog(const CombatLogStack& log) {
    std::printf("\n --- 8 giliran terakhir (terbaru di atas) ---\n");
    log.printRecent(8);
}

bool pause(const char* msg) {
    std::printf("%s", msg);
    std::fflush(stdout);
    std::string s;
    return (bool)std::getline(std::cin, s);
}
}
