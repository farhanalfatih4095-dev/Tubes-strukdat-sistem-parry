// attack_queue.h - Queue (FIFO) berantai untuk antrean serangan musuh
// Antrean berisi serangan giliran ini (depan) dan serangan berikutnya (belakang).
#pragma once
#include "types.h"

struct AttackNode { Attack attack; AttackNode* next; };

class AttackQueue {
public:
    AttackQueue();
    ~AttackQueue();
    AttackQueue(const AttackQueue&) = delete;
    AttackQueue& operator=(const AttackQueue&) = delete;

    bool enqueue(Attack a);               // O(1), tambah di rear
    bool dequeue(Attack& out);            // O(1), ambil dari front
    bool peekFront(Attack& out) const;    // serangan giliran ini, O(1)
    bool peekSecond(Attack& out) const;   // pratinjau serangan berikutnya, O(1)
    int  size() const { return size_; }
    bool empty() const { return front_ == nullptr; }
    void clear();                         // O(m)

private:
    AttackNode* front_;
    AttackNode* rear_;
    int         size_;
};
