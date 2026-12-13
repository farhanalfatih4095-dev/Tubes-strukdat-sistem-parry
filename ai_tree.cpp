#include "ai_tree.h"
#include "memtrack.h"
#include <new>
#include <algorithm>

namespace {
void destroyRec(TreeNode* n) {          // post-order: anak dulu, baru induk
    if (!n) return;
    destroyRec(n->yes);
    destroyRec(n->no);
    delete n; memtrack::frees++;
}
TreeNode* leaf(Attack a) {
    TreeNode* n = new (std::nothrow) TreeNode{true, C_LAST_PARRY, 0, a, nullptr, nullptr};
    if (n) memtrack::allocs++;
    return n;
}
TreeNode* inner(Cond c, int th, TreeNode* y, TreeNode* no) {
    TreeNode* n = (y && no) ? new (std::nothrow) TreeNode{false, c, th, ATK_SLASH, y, no} : nullptr;
    if (!n) { destroyRec(y); destroyRec(no); return nullptr; }
    memtrack::allocs++;
    return n;
}
bool test(const TreeNode* n, const AiContext& c) {
    switch (n->cond) {
        case C_ENEMY_POST_GE:  return c.enemyPosture  >= n->threshold;
        case C_PLAYER_HP_LE:   return c.playerHpPct   <= n->threshold;
        case C_PLAYER_POST_GE: return c.playerPosture >= n->threshold;
        default:               return c.lastPlayerAction == 'P';
    }
}
int heightRec(const TreeNode* n) {
    if (!n || n->isLeaf) return 0;
    return 1 + std::max(heightRec(n->yes), heightRec(n->no));
}
int countRec(const TreeNode* n) { return n ? 1 + countRec(n->yes) + countRec(n->no) : 0; }
}

EnemyDecisionTree::EnemyDecisionTree() : root_(nullptr) {}
EnemyDecisionTree::~EnemyDecisionTree() { destroy(); }
void EnemyDecisionTree::destroy() { destroyRec(root_); root_ = nullptr; }

bool EnemyDecisionTree::build(const StageNode& st) {
    destroy();
    // Q1 posture musuh >= ambang ?
    //   Ya    -> Q2 HP pemain <= ambang ? (Ya: THRUST, Tidak: SWEEP)
    //   Tidak -> Q3 posture pemain >= 60 ? (Ya: THRUST,
    //                                       Tidak -> Q4 aksi terakhir = Parry ? (Ya: SWEEP, Tidak: SLASH))
    TreeNode* q2 = inner(C_PLAYER_HP_LE, st.thrLowHpPct, leaf(ATK_THRUST), leaf(ATK_SWEEP));
    TreeNode* q4 = inner(C_LAST_PARRY, 0, leaf(ATK_SWEEP), leaf(ATK_SLASH));
    TreeNode* q3 = inner(C_PLAYER_POST_GE, 60, leaf(ATK_THRUST), q4);
    TreeNode* q1 = inner(C_ENEMY_POST_GE, st.thrEnemyPost, q2, q3);
    // Bila satu alokasi gagal, inner() membebaskan anak-anaknya dan mengembalikan nullptr
    // sehingga kegagalan merambat ke root tanpa kebocoran.
    if (!q1) return false;
    root_ = q1;
    return true;
}

Attack EnemyDecisionTree::decide(const AiContext& c) const {
    const TreeNode* n = root_;
    if (!n) return ATK_SLASH;
    while (!n->isLeaf) n = test(n, c) ? n->yes : n->no;
    return n->attack;
}

Attack EnemyDecisionTree::choose(const AiContext& c, Rng& rng) const {
    bool noise = rng.chance(NOISE);       // selalu mengonsumsi RNG agar urutan deterministik
    if (noise) return (Attack)rng.range(3);
    return decide(c);
}

int EnemyDecisionTree::nodeCount() const { return countRec(root_); }
int EnemyDecisionTree::height() const { return heightRec(root_); }
