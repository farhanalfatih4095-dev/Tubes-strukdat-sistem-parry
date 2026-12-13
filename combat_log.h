// combat_log.h - Stack (LIFO) berantai untuk riwayat giliran + snapshot Undo
#pragma once
#include <cstdint>

struct LogEntry {
    int      turnNo;
    char     enemyAttack;     // S, T, W
    char     playerAction;    // P, D, A, H, X (stagger)
    char     outcome;         // S=sukses, F=gagal, T=saling pukul, H=heal, X=stagger, N=tak bisa
    // state SEBELUM giliran (untuk Undo)
    int      pHp, pPost, pHeals;
    bool     pStagger;
    int      eHp, ePost;
    char     queueCur, queueNext; // isi AttackQueue sebelum giliran (serangan sekarang & berikutnya)
    uint32_t rngState;        // state RNG di awal giliran
    char     text[96];
};

struct LogNode { LogEntry data; LogNode* next; };

class CombatLogStack {
public:
    CombatLogStack();
    ~CombatLogStack();
    CombatLogStack(const CombatLogStack&) = delete;
    CombatLogStack& operator=(const CombatLogStack&) = delete;

    bool push(const LogEntry& e);       // O(1)
    bool pop(LogEntry& out);            // O(1)
    bool peek(LogEntry& out) const;     // O(1)
    bool empty() const { return top_ == nullptr; }
    int  size() const { return size_; }
    void printRecent(int k) const;      // O(k), tanpa mengubah stack
    void clear();                       // O(m)

private:
    LogNode* top_;
    int      size_;
};
