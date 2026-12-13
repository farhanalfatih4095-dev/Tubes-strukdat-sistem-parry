#include "boss_list.h"
#include "memtrack.h"
#include <cstring>
#include <new>

StageNode makeBoss(const char* name, int maxHp, double scale, double parry, double dodge,
                   int thrLowHpPct, int thrEnemyPost) {
    StageNode n;
    n.id = 0; n.type = STAGE_BOSS;
    std::strncpy(n.name, name, sizeof(n.name) - 1); n.name[sizeof(n.name) - 1] = '\0';
    n.maxHp = maxHp; n.atkScale = scale; n.parryChance = parry; n.dodgeChance = dodge;
    n.thrLowHpPct = thrLowHpPct; n.thrEnemyPost = thrEnemyPost; n.next = nullptr;
    return n;
}

StageNode makeRest(const char* name) {
    StageNode n = makeBoss(name, 0, 0.0, 0.0, 0.0, 0, 0);
    n.type = STAGE_REST;
    return n;
}

BossList::BossList() : head_(nullptr), tail_(nullptr), cur_(nullptr), nextId_(1) {}
BossList::~BossList() { destroy(); }

StageNode* BossList::makeNode(const StageNode& t) {
    StageNode* n = new (std::nothrow) StageNode(t);
    if (!n) return nullptr;
    memtrack::allocs++;
    n->id = nextId_++;
    n->next = nullptr;
    return n;
}

StageNode* BossList::appendStage(const StageNode& t) {
    StageNode* n = makeNode(t);
    if (!n) return nullptr;
    if (!head_) { head_ = tail_ = cur_ = n; }
    else { tail_->next = n; tail_ = n; }
    return n;
}

StageNode* BossList::insertAfter(StageNode* pos, const StageNode& t) {
    if (!pos) return appendStage(t);
    StageNode* n = makeNode(t);
    if (!n) return nullptr;
    n->next = pos->next;
    pos->next = n;
    if (pos == tail_) tail_ = n;
    return n;
}

bool BossList::advance() {
    if (!cur_ || !cur_->next) return false;
    cur_ = cur_->next;
    return true;
}

bool BossList::isLast() const { return cur_ && cur_->next == nullptr; }

int BossList::count() const {
    int c = 0;
    for (const StageNode* p = head_; p; p = p->next) c++;
    return c;
}

int BossList::indexOfCurrent() const {
    int i = 1;
    for (const StageNode* p = head_; p; p = p->next, i++) if (p == cur_) return i;
    return 0;
}

void BossList::destroy() {
    StageNode* p = head_;
    while (p) {
        StageNode* nx = p->next;
        delete p; memtrack::frees++;
        p = nx;
    }
    head_ = tail_ = cur_ = nullptr;
}
