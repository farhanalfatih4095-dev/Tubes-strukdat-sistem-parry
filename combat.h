// combat.h - mekanik pertarungan: parry, dodge, attack, heal, posture, deathblow, stagger
#pragma once
#include "types.h"
#include "boss_list.h"
#include "rng.h"

struct Fighter {
    int  hp, maxHp;
    int  posture;      // 0..100
    int  heals;        // hanya relevan untuk pemain
    bool stagger;      // hanya relevan untuk pemain
};

enum TurnStatus { TURN_CONTINUE, TURN_ENEMY_DOWN, TURN_PLAYER_DOWN };

struct TurnReport {
    char outcome;      // S, F, T, H, X, N
    char text[96];
};

namespace rules {
    const int PLAYER_HP = 100, PLAYER_HEALS = 3;
    const int HEAL_HP = 30, HEAL_POSTURE = 20;
    const int POSTURE_MAX = 100, PLAYER_AI_POSTURE_HI = 60;
    const int ATTACK_DMG = 10, ATTACK_POSTURE = 6;
    const int DODGE_COUNTER_DMG = 6, DODGE_COUNTER_POSTURE = 8;
    const int PLAYER_REGEN = 5, ENEMY_REGEN = 6;
    const int STAGGER_RESET_POSTURE = 40;
    const double DEATHBLOW_FRAC = 0.35, STAGGER_DMG_MULT = 1.5;
    const int POST_BOSS_HP = 20, REST_HP = 30, REST_HEALS = 2;
    const int UNDO_PER_BOSS = 2;
    const int DECISION_TIME_MS = 3000;   // batas waktu mengambil keputusan per giliran
}

Fighter makePlayer();
Fighter makeEnemy(const StageNode& st);
int baseDamage(Attack a);       // 10 / 14 / 12
int basePosture(Attack a);      // 10 / 14 / 12
int parryPostureGain(Attack a); // 22 (SLASH) / 26 (THRUST)

// Menyelesaikan satu giliran. action: 'P','D','A','H', 'X' (pemain sedang stagger)
// atau 'T' (waktu habis: pemain menerima serangan penuh tanpa membalas).
TurnStatus resolveTurn(Fighter& p, Fighter& e, const StageNode& st, Attack atk, char action,
                       Rng& rng, int turnNo, TurnReport& rep);
