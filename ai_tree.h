// ai_tree.h - Binary Decision Tree untuk memilih serangan musuh
#pragma once
#include "types.h"
#include "boss_list.h"
#include "rng.h"

enum Cond { C_ENEMY_POST_GE, C_PLAYER_HP_LE, C_PLAYER_POST_GE, C_LAST_PARRY };

struct AiContext {
    int  playerHpPct;
    int  playerPosture;
    int  enemyPosture;
    char lastPlayerAction;   // 0 bila belum ada (dari puncak Stack)
};

struct TreeNode {
    bool      isLeaf;
    Cond      cond;
    int       threshold;
    Attack    attack;
    TreeNode* yes;
    TreeNode* no;
};

class EnemyDecisionTree {
public:
    EnemyDecisionTree();
    ~EnemyDecisionTree();
    EnemyDecisionTree(const EnemyDecisionTree&) = delete;
    EnemyDecisionTree& operator=(const EnemyDecisionTree&) = delete;

    bool   build(const StageNode& st);              // bangun pohon dari parameter boss
    Attack decide(const AiContext& c) const;        // deterministik: root -> leaf, O(h)
    Attack choose(const AiContext& c, Rng& rng) const; // decide + 15% serangan acak
    int    nodeCount() const;
    int    height() const;
    void   destroy();

    static constexpr double NOISE = 0.15;

private:
    TreeNode* root_;
};
