#include "combat.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <algorithm>

Fighter makePlayer() { return Fighter{rules::PLAYER_HP, rules::PLAYER_HP, 0, rules::PLAYER_HEALS, false}; }
Fighter makeEnemy(const StageNode& st) { return Fighter{st.maxHp, st.maxHp, 0, 0, false}; }

int baseDamage(Attack a)  { return a == ATK_SLASH ? 10 : (a == ATK_THRUST ? 14 : 12); }
int basePosture(Attack a) { return a == ATK_SLASH ? 10 : (a == ATK_THRUST ? 14 : 12); }
int parryPostureGain(Attack a) { return a == ATK_THRUST ? 26 : 22; }

static int rnd(double v) { return (int)std::lround(v); }
static int clampi(int v, int lo, int hi) { return std::max(lo, std::min(hi, v)); }

TurnStatus resolveTurn(Fighter& p, Fighter& e, const StageNode& st, Attack atk, char action,
                       Rng& rng, int turnNo, TurnReport& rep) {
    using namespace rules;
    const int dm = rnd(baseDamage(atk) * st.atkScale);    // kerusakan HP bila mengenai
    const int ps = rnd(basePosture(atk) * st.atkScale);   // tekanan posture bila mengenai
    const char* an = attackShort(atk);
    bool playerPressured = false, enemyPressured = false;
    char text[96];

    if (action == 'H' && p.heals <= 0) action = 'A';      // pengaman; main sudah menolak input ini

    if (p.stagger) {
        int d = rnd(dm * STAGGER_DMG_MULT);
        p.hp -= d; p.posture = STAGGER_RESET_POSTURE; p.stagger = false; playerPressured = true;
        rep.outcome = 'X';
        std::snprintf(text, sizeof text, "T%d %s menghantam saat ANDA TERHUYUNG -> HP -%d", turnNo, an, d);
    } else if (action == 'P') {
        if (atk == ATK_SWEEP) {
            int pp = rnd(ps * 1.5);
            p.hp -= dm; p.posture += pp; playerPressured = true; rep.outcome = 'N';
            std::snprintf(text, sizeof text, "T%d SWEEP tidak bisa di-parry -> HP -%d, posture +%d", turnNo, dm, pp);
        } else if (rng.chance(st.parryChance)) {
            int g = parryPostureGain(atk);
            e.posture += g; enemyPressured = true; rep.outcome = 'S';
            std::snprintf(text, sizeof text, "T%d %s vs Parry -> BERHASIL, posture musuh +%d", turnNo, an, g);
        } else {
            int d = rnd(dm * 0.4), pp = rnd(ps * 0.6);
            p.hp -= d; p.posture += pp; playerPressured = true; rep.outcome = 'F';
            std::snprintf(text, sizeof text, "T%d %s vs Parry -> GAGAL, HP -%d, posture +%d", turnNo, an, d, pp);
        }
    } else if (action == 'D') {
        if (atk == ATK_SWEEP) {
            if (rng.chance(st.dodgeChance)) {
                e.hp -= DODGE_COUNTER_DMG; e.posture += DODGE_COUNTER_POSTURE; enemyPressured = true; rep.outcome = 'S';
                std::snprintf(text, sizeof text, "T%d SWEEP vs Dodge -> BERHASIL, serangan balik HP musuh -%d", turnNo, DODGE_COUNTER_DMG);
            } else {
                int d = rnd(dm * 0.5), pp = rnd(ps * 0.5);
                p.hp -= d; p.posture += pp; playerPressured = true; rep.outcome = 'F';
                std::snprintf(text, sizeof text, "T%d SWEEP vs Dodge -> GAGAL, HP -%d, posture +%d", turnNo, d, pp);
            }
        } else {
            int d = rnd(dm * 0.5);
            p.hp -= d; rep.outcome = 'F';
            std::snprintf(text, sizeof text, "T%d %s vs Dodge -> menghindar sebagian, HP -%d", turnNo, an, d);
        }
    } else if (action == 'T') {                              // waktu habis: tidak sempat memilih aksi
        p.hp -= dm; p.posture += ps; playerPressured = true; rep.outcome = 'O';
        std::snprintf(text, sizeof text, "T%d %s menghantam, Anda terlambat memutuskan -> HP -%d, posture +%d", turnNo, an, dm, ps);
    } else if (action == 'A') {
        e.hp -= ATTACK_DMG; e.posture += ATTACK_POSTURE; enemyPressured = true;
        p.hp -= dm; p.posture += ps; playerPressured = true; rep.outcome = 'T';
        std::snprintf(text, sizeof text, "T%d %s vs Attack -> saling pukul, HP musuh -%d, HP -%d", turnNo, an, ATTACK_DMG, dm);
    } else { // 'H'
        int gain = std::min(HEAL_HP, p.maxHp - p.hp);
        p.heals--; p.hp += gain; p.posture = std::max(0, p.posture - HEAL_POSTURE);
        p.hp -= dm; p.posture += ps; playerPressured = true; rep.outcome = 'H';
        std::snprintf(text, sizeof text, "T%d Heal +%d HP, lalu %s menghantam -> HP -%d", turnNo, gain, an, dm);
    }

    p.posture = clampi(p.posture, 0, POSTURE_MAX);

    if (e.posture >= POSTURE_MAX) {                      // Posture Break musuh -> Deathblow
        int d = rnd(e.maxHp * DEATHBLOW_FRAC);
        e.hp -= d; e.posture = 0;
        size_t len = std::strlen(text);
        std::snprintf(text + len, sizeof text - len, " | DEATHBLOW! HP musuh -%d", d);
    }

    std::strncpy(rep.text, text, sizeof rep.text - 1); rep.text[sizeof rep.text - 1] = '\0';

    if (e.hp <= 0) { e.hp = 0; return TURN_ENEMY_DOWN; }
    if (p.hp <= 0) { p.hp = 0; return TURN_PLAYER_DOWN; }
    p.hp = clampi(p.hp, 0, p.maxHp);

    if (p.posture >= POSTURE_MAX) { p.stagger = true; p.posture = POSTURE_MAX; }   // Posture Break pemain
    if (!playerPressured) p.posture = std::max(0, p.posture - PLAYER_REGEN);
    if (!enemyPressured)  e.posture = std::max(0, e.posture - rnd(ENEMY_REGEN * (double)e.hp / e.maxHp));
    e.posture = clampi(e.posture, 0, POSTURE_MAX);
    return TURN_CONTINUE;
}
