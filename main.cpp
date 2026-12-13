// main.cpp - Parry Duel CMD: loop utama permainan
// Opsi: --seed N (acak tetap)  --noclear (jangan bersihkan layar)  --time N (detik per keputusan, default 3)  --notimer
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <iostream>
#include <string>

#include "ai_tree.h"
#include "attack_queue.h"
#include "input.h"
#include "boss_list.h"
#include "combat.h"
#include "combat_log.h"
#include "memtrack.h"
#include "rng.h"
#include "ui.h"

enum FightResult { FIGHT_WON, FIGHT_LOST, FIGHT_QUIT };

static int g_timeLimitMs = rules::DECISION_TIME_MS;   // 0 = tanpa batas waktu (opsi --notimer)

static void showCountdown(int remainingMs) {
    std::printf("\r Sisa waktu: %d detik   Pilihan: ", (remainingMs + 999) / 1000);
    std::fflush(stdout);
}

static AiContext makeCtx(const Fighter& p, const Fighter& e, char lastAction) {
    AiContext c;
    c.playerHpPct = p.hp * 100 / p.maxHp;
    c.playerPosture = p.posture;
    c.enemyPosture = e.posture;
    c.lastPlayerAction = lastAction;
    return c;
}

static FightResult fightBoss(const StageNode& st, int idx, int total, Fighter& player,
                             Rng& rng, CombatLogStack& log, int& totalTurns) {
    Fighter enemy = makeEnemy(st);
    EnemyDecisionTree tree;
    if (!tree.build(st)) { std::printf("Gagal mengalokasikan memori pohon keputusan.\n"); return FIGHT_QUIT; }
    log.clear();
    int undoLeft = rules::UNDO_PER_BOSS;
    int turn = 1;

    // Isi awal AttackQueue: serangan giliran 1 dan giliran 2 (dipilih pohon keputusan)
    AttackQueue queue;
    for (int i = 0; i < 2; i++) {
        if (!queue.enqueue(tree.choose(makeCtx(player, enemy, 0), rng))) {
            std::printf("Gagal mengalokasikan memori antrean serangan.\n"); return FIGHT_QUIT;
        }
    }

    while (true) {
        // 1) simpan state RNG; serangan sekarang = depan antrean (elemen kedua hanya disimpan untuk Undo)
        const uint32_t rngBefore = rng.state;
        Attack atk = ATK_SLASH, nextAtk = ATK_SLASH;
        queue.peekFront(atk);
        queue.peekSecond(nextAtk);

        // 2) tampilkan layar
        ui::drawBattle(st, idx, total, turn, player, enemy, atk, undoLeft, log);

        // 3) input pemain
        char action = 'X';
        bool redo = false;
        if (player.stagger) {
            if (!ui::pause(" (Tekan Enter)")) return FIGHT_QUIT;
        } else {
            int remainingMs = g_timeLimitMs;            // sisa waktu keputusan giliran ini
            const bool timed = g_timeLimitMs > 0 && input::isInteractive();
            while (true) {
                char c = 0;
                int used = 0;
                input::Result r = input::readKey(c, timed ? remainingMs : 0, &used,
                                                 timed ? showCountdown : nullptr);
                if (r == input::IN_EOF) return FIGHT_QUIT;
                if (r == input::IN_TIMEOUT) {
                    std::printf("\n Waktu habis! Anda ragu-ragu dan terkena serangan penuh.\n");
                    action = 'T'; break;
                }
                if (timed) remainingMs -= used;
                if (c == 'Q') return FIGHT_QUIT;
                if (c == 'P' || c == 'D' || c == 'A') { action = c; break; }
                if (c == 'H') {
                    if (player.heals <= 0) { std::printf("\n Item Heal habis!\n"); continue; }
                    action = 'H'; break;
                }
                if (c == 'L' || c == '?') {            // waktu membaca log/bantuan tidak dihitung
                    std::printf("\n");
                    if (c == 'L') ui::showFullLog(log); else ui::help();
                    if (!ui::pause(" (Tekan Enter untuk kembali)")) return FIGHT_QUIT;
                    ui::drawBattle(st, idx, total, turn, player, enemy, atk, undoLeft, log);
                    continue;
                }
                if (c == 'U') {
                    LogEntry prev;
                    if (undoLeft <= 0) { std::printf("\n Jatah Undo untuk boss ini sudah habis.\n"); continue; }
                    if (!log.pop(prev)) { std::printf("\n Belum ada giliran yang bisa dibatalkan.\n"); continue; }
                    // pulihkan state petarung, giliran, RNG, dan antrean -> telegraph yang sama muncul lagi
                    player.hp = prev.pHp; player.posture = prev.pPost; player.heals = prev.pHeals;
                    player.stagger = prev.pStagger;
                    enemy.hp = prev.eHp; enemy.posture = prev.ePost;
                    rng.state = prev.rngState; turn = prev.turnNo; totalTurns--;
                    queue.clear();
                    queue.enqueue((Attack)prev.queueCur);
                    queue.enqueue((Attack)prev.queueNext);
                    undoLeft--; redo = true; break;
                }
                if (!timed) std::printf("\n Pilihan tidak valid. Gunakan P, D, A, H, U, L, ? atau Q.\n");
            }
        }
        if (redo) continue;

        // 4) snapshot state SEBELUM giliran, lalu selesaikan giliran
        LogEntry en{};
        en.turnNo = turn; en.enemyAttack = attackCode(atk); en.playerAction = action;
        en.pHp = player.hp; en.pPost = player.posture; en.pHeals = player.heals; en.pStagger = player.stagger;
        en.eHp = enemy.hp; en.ePost = enemy.posture; en.rngState = rngBefore;
        en.queueCur = (char)atk; en.queueNext = (char)nextAtk;

        TurnReport rep{};
        TurnStatus s = resolveTurn(player, enemy, st, atk, action, rng, turn, rep);
        en.outcome = rep.outcome;
        std::memcpy(en.text, rep.text, sizeof en.text);
        if (!log.push(en)) { std::printf("Gagal mengalokasikan memori log.\n"); return FIGHT_QUIT; }
        totalTurns++;

        if (s == TURN_ENEMY_DOWN) {
            ui::drawBattle(st, idx, total, turn, player, enemy, atk, undoLeft, log);
            std::printf("\n *** %s TUMBANG! ***\n", st.name);
            ui::pause(" (Tekan Enter)");
            return FIGHT_WON;
        }
        if (s == TURN_PLAYER_DOWN) {
            ui::drawBattle(st, idx, total, turn, player, enemy, atk, undoLeft, log);
            std::printf("\n *** ANDA GUGUR ***\n");
            return FIGHT_LOST;
        }
        // 5) serangan yang baru dijalankan keluar dari antrean; pohon keputusan memilih
        //    serangan baru (berdasarkan kondisi terbaru + aksi terakhir pemain) untuk masuk ke belakang
        Attack used;
        queue.dequeue(used);
        if (!queue.enqueue(tree.choose(makeCtx(player, enemy, action), rng))) {
            std::printf("Gagal mengalokasikan memori antrean serangan.\n"); return FIGHT_QUIT;
        }
        turn++;
    }
}

static int runGame(Rng& rng) {
    BossList stages;
    stages.appendStage(makeBoss("Penjaga Gerbang", 80, 1.1, 0.75, 0.90, 40, 70));
    StageNode* b2 = stages.appendStage(makeBoss("Kapten Bilah", 120, 1.4, 0.65, 0.80, 45, 60));
    stages.appendStage(makeBoss("Santo Pedang", 160, 1.7, 0.55, 0.75, 50, 50));
    stages.insertAfter(b2, makeRest("Tempat Istirahat"));   // sisip O(1) di tengah daftar

    CombatLogStack log;
    Fighter player = makePlayer();
    int totalTurns = 0;
    int bossesDown = 0;

    ui::title();
    if (!ui::pause(" Tekan Enter untuk memulai...")) return 0;

    const int total = stages.count();
    while (StageNode* st = stages.current()) {
        const int idx = stages.indexOfCurrent();
        if (st->type == STAGE_REST) {
            ui::clearScreen();
            std::printf("==================================================\n");
            std::printf(" %s\n", st->name);
            std::printf("--------------------------------------------------\n");
            int gain = std::min(rules::REST_HP, player.maxHp - player.hp);
            player.hp += gain; player.heals += rules::REST_HEALS; player.posture = 0; player.stagger = false;
            std::printf(" Anda beristirahat: HP +%d, Heal +%d (sekarang %d).\n", gain, rules::REST_HEALS, player.heals);
            std::printf("==================================================\n");
            if (!ui::pause(" (Tekan Enter)")) return 0;
        } else {
            FightResult r = fightBoss(*st, idx, total, player, rng, log, totalTurns);
            if (r == FIGHT_QUIT) { std::printf("\n Permainan dihentikan.\n"); return 0; }
            if (r == FIGHT_LOST) {
                std::printf(" Boss dikalahkan: %d, total giliran: %d\n", bossesDown, totalTurns);
                return 1;
            }
            bossesDown++;
            log.clear();                                   // Undo tidak boleh melintasi boss
            player.hp = std::min(player.maxHp, player.hp + rules::POST_BOSS_HP);
            player.posture = 0; player.stagger = false;
        }
        if (stages.isLast()) break;
        stages.advance();
    }
    std::printf("\n ==============================================\n");
    std::printf("  SELAMAT! Semua boss telah dikalahkan.\n");
    std::printf("  Total giliran: %d | Sisa HP: %d | Sisa Heal: %d\n", totalTurns, player.hp, player.heals);
    std::printf(" ==============================================\n");
    return 0;
}

int main(int argc, char** argv) {
    uint32_t seed = (uint32_t)std::time(nullptr);
    for (int i = 1; i < argc; i++) {
        if (!std::strcmp(argv[i], "--seed") && i + 1 < argc) seed = (uint32_t)std::strtoul(argv[++i], nullptr, 10);
        else if (!std::strcmp(argv[i], "--noclear")) ui::clearEnabled = false;
        else if (!std::strcmp(argv[i], "--notimer")) g_timeLimitMs = 0;
        else if (!std::strcmp(argv[i], "--time") && i + 1 < argc) g_timeLimitMs = std::atoi(argv[++i]) * 1000;
    }
    Rng rng(seed);
    int rc = runGame(rng);       // semua struktur data berada di dalam runGame -> destruktor berjalan sebelum laporan
    std::printf("\n [memori] node dibuat=%d, dibebaskan=%d %s\n", memtrack::allocs, memtrack::frees,
                memtrack::allocs == memtrack::frees ? "(OK, tidak ada kebocoran)" : "(PERINGATAN: ada kebocoran!)");
    return rc;
}
