#include "combat_log.h"
#include "memtrack.h"
#include <cstdio>
#include <new>

CombatLogStack::CombatLogStack() : top_(nullptr), size_(0) {}
CombatLogStack::~CombatLogStack() { clear(); }

bool CombatLogStack::push(const LogEntry& e) {
    LogNode* n = new (std::nothrow) LogNode{e, top_};
    if (!n) return false;
    memtrack::allocs++;
    top_ = n; size_++;
    return true;
}

bool CombatLogStack::pop(LogEntry& out) {
    if (!top_) return false;
    LogNode* n = top_;
    out = n->data;
    top_ = n->next;
    delete n; memtrack::frees++;
    size_--;
    return true;
}

bool CombatLogStack::peek(LogEntry& out) const {
    if (!top_) return false;
    out = top_->data;
    return true;
}

void CombatLogStack::printRecent(int k) const {
    int i = 0;
    for (const LogNode* p = top_; p && i < k; p = p->next, i++)
        std::printf("   %s\n", p->data.text);
    if (i == 0) std::printf("   (belum ada riwayat)\n");
}

void CombatLogStack::clear() {
    while (top_) {
        LogNode* n = top_;
        top_ = n->next;
        delete n; memtrack::frees++;
    }
    size_ = 0;
}
