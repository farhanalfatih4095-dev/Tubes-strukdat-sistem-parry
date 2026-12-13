// ui.h - tampilan Command Prompt (ASCII)
#pragma once
#include "types.h"
#include "boss_list.h"
#include "combat.h"
#include "combat_log.h"

namespace ui {
    extern bool clearEnabled;
    void clearScreen();
    void title();
    void drawBattle(const StageNode& st, int stageIdx, int stageTotal, int turn,
                    const Fighter& p, const Fighter& e, Attack atk, int undoLeft,
                    const CombatLogStack& log);
    void showFullLog(const CombatLogStack& log);
    void help();
    bool pause(const char* msg);   // false bila input habis (EOF)
}
