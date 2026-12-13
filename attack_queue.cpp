#include "attack_queue.h"
#include "memtrack.h"
#include <new>

AttackQueue::AttackQueue() : front_(nullptr), rear_(nullptr), size_(0) {}
AttackQueue::~AttackQueue() { clear(); }

bool AttackQueue::enqueue(Attack a) {
    AttackNode* n = new (std::nothrow) AttackNode{a, nullptr};
    if (!n) return false;
    memtrack::allocs++;
    if (rear_) rear_->next = n; else front_ = n;
    rear_ = n; size_++;
    return true;
}

bool AttackQueue::dequeue(Attack& out) {
    if (!front_) return false;
    AttackNode* n = front_;
    out = n->attack;
    front_ = n->next;
    if (!front_) rear_ = nullptr;
    delete n; memtrack::frees++;
    size_--;
    return true;
}

bool AttackQueue::peekFront(Attack& out) const {
    if (!front_) return false;
    out = front_->attack;
    return true;
}

bool AttackQueue::peekSecond(Attack& out) const {
    if (!front_ || !front_->next) return false;
    out = front_->next->attack;
    return true;
}

void AttackQueue::clear() {
    Attack tmp;
    while (dequeue(tmp)) {}
}
