// tests.cpp - uji unit untuk struktur data dan mekanik (build: lihat README)
#include <cstdio>
#include <cstring>
#include "ai_tree.h"
#include "attack_queue.h"
#include "boss_list.h"
#include "combat.h"
#include "combat_log.h"
#include "memtrack.h"

static int fails = 0, checks = 0;
#define CHECK(c) do { checks++; if (!(c)) { fails++; std::printf("GAGAL: %s (baris %d)\n", #c, __LINE__); } } while (0)

static LogEntry mk(int t, char act) { LogEntry e{}; e.turnNo = t; e.playerAction = act; return e; }

static void testStack() {                                     // S1
    CombatLogStack s; LogEntry o;
    CHECK(s.empty() && !s.pop(o) && !s.peek(o));
    s.push(mk(1, 'P')); s.push(mk(2, 'D')); s.push(mk(3, 'A'));
    CHECK(s.size() == 3 && s.peek(o) && o.turnNo == 3);
    CHECK(s.pop(o) && o.turnNo == 3); CHECK(s.pop(o) && o.turnNo == 2); CHECK(s.pop(o) && o.turnNo == 1);
    CHECK(!s.pop(o));
    s.push(mk(9, 'P')); s.clear(); CHECK(s.empty());
}

static void testQueue() {                                     // A1
    AttackQueue q; Attack a;
    CHECK(q.empty() && !q.dequeue(a) && !q.peekFront(a) && !q.peekSecond(a));
    q.enqueue(ATK_SLASH); CHECK(q.peekFront(a) && a == ATK_SLASH && !q.peekSecond(a));
    q.enqueue(ATK_THRUST); q.enqueue(ATK_SWEEP);
    CHECK(q.size() == 3 && q.peekSecond(a) && a == ATK_THRUST);
    CHECK(q.dequeue(a) && a == ATK_SLASH); CHECK(q.dequeue(a) && a == ATK_THRUST);
    CHECK(q.dequeue(a) && a == ATK_SWEEP); CHECK(!q.dequeue(a) && q.empty());
    q.enqueue(ATK_SWEEP);                       // rear harus valid setelah antrean sempat kosong
    q.enqueue(ATK_SLASH);
    CHECK(q.dequeue(a) && a == ATK_SWEEP && q.dequeue(a) && a == ATK_SLASH);
    q.enqueue(ATK_SLASH); q.enqueue(ATK_SLASH); q.clear(); CHECK(q.empty() && q.size() == 0);
}

static void testList() {                                      // L1
    BossList l;
    CHECK(l.count() == 0 && !l.advance() && !l.isLast());
    StageNode* a = l.appendStage(makeBoss("A", 10, 1, .5, .5, 40, 70));
    CHECK(l.count() == 1 && l.isLast() && !l.advance());
    l.appendStage(makeBoss("C", 10, 1, .5, .5, 40, 70));
    l.insertAfter(a, makeRest("B"));
    CHECK(l.count() == 3);
    CHECK(!std::strcmp(l.current()->name, "A")); CHECK(l.advance());
    CHECK(!std::strcmp(l.current()->name, "B") && l.current()->type == STAGE_REST); CHECK(l.advance());
    CHECK(!std::strcmp(l.current()->name, "C") && l.isLast()); CHECK(!l.advance());
}

static void testTree() {                                      // T1 (noise dimatikan: pakai decide)
    StageNode st = makeBoss("X", 100, 1, .5, .5, 40, 70);
    EnemyDecisionTree t; CHECK(t.build(st));
    CHECK(t.nodeCount() == 9 && t.height() == 3);
    AiContext c{100, 0, 80, 0};  CHECK(t.decide(c) == ATK_SWEEP);   // Q1 ya, HP pemain tinggi
    c = AiContext{30, 0, 80, 0}; CHECK(t.decide(c) == ATK_THRUST);  // Q1 ya, HP pemain rendah
    c = AiContext{100, 70, 10, 0}; CHECK(t.decide(c) == ATK_THRUST);// Q3 ya
    c = AiContext{100, 10, 10, 'P'}; CHECK(t.decide(c) == ATK_SWEEP);// Q4 ya
    c = AiContext{100, 10, 10, 'D'}; CHECK(t.decide(c) == ATK_SLASH);// Q4 tidak
    c = AiContext{100, 10, 70, 0}; CHECK(t.decide(c) == ATK_SWEEP); // batas: posture musuh == ambang -> Ya
    c = AiContext{40, 10, 70, 0};  CHECK(t.decide(c) == ATK_THRUST);// batas: HP pemain == ambang -> Ya
}

static void testCombat() {                                    // U1-U7
    StageNode st = makeBoss("X", 100, 1.0, 1.0, 1.0, 40, 70);     // peluang 100% agar deterministik
    Rng rng(1); TurnReport r; Fighter p = makePlayer(), e = makeEnemy(st);
    resolveTurn(p, e, st, ATK_SLASH, 'P', rng, 1, r);             // U1
    CHECK(p.hp == 100 && e.posture == 22 && r.outcome == 'S');
    p = makePlayer(); e = makeEnemy(st);
    resolveTurn(p, e, st, ATK_SWEEP, 'P', rng, 1, r);             // U2
    CHECK(p.hp == 88 && p.posture == 18 && r.outcome == 'N');
    p = makePlayer(); e = makeEnemy(st);
    resolveTurn(p, e, st, ATK_SWEEP, 'D', rng, 1, r);             // U3
    CHECK(p.hp == 100 && e.hp == 94 && e.posture == 8);
    p = makePlayer(); e = makeEnemy(st); e.posture = 80;          // U4: 80 + 22 = 102 -> deathblow
    resolveTurn(p, e, st, ATK_SLASH, 'P', rng, 1, r);
    CHECK(e.hp == 65 && e.posture == 0);
    p = makePlayer(); e = makeEnemy(st); p.posture = 95;          // U5: stagger
    resolveTurn(p, e, st, ATK_THRUST, 'A', rng, 1, r);
    CHECK(p.stagger && p.posture == 100);
    resolveTurn(p, e, st, ATK_SLASH, 'X', rng, 2, r);
    CHECK(!p.stagger && p.posture == 40 && r.outcome == 'X');
    p = makePlayer(); e = makeEnemy(st);                          // U8: waktu habis -> kena penuh, tanpa membalas
    resolveTurn(p, e, st, ATK_SLASH, 'T', rng, 1, r);
    CHECK(p.hp == 90 && p.posture == 10 - 5 + 5 && e.hp == 100 && e.posture == 0 && r.outcome == 'O');
    p = makePlayer(); e = makeEnemy(st); p.heals = 0;             // U6 (pengaman): heal tanpa item -> Attack
    resolveTurn(p, e, st, ATK_SLASH, 'H', rng, 1, r);
    CHECK(p.heals == 0 && e.hp == 90);
    p = makePlayer(); e = makeEnemy(st); p.hp = 90;               // U7: clamp
    resolveTurn(p, e, st, ATK_SLASH, 'H', rng, 1, r);
    CHECK(p.hp <= 100 && p.hp == 90 && p.heals == 2);
    p = makePlayer(); e = makeEnemy(st); p.hp = 5;                // kalah
    CHECK(resolveTurn(p, e, st, ATK_THRUST, 'A', rng, 1, r) == TURN_PLAYER_DOWN && p.hp == 0);
    p = makePlayer(); e = makeEnemy(st); e.hp = 10;               // menang
    CHECK(resolveTurn(p, e, st, ATK_SLASH, 'A', rng, 1, r) == TURN_ENEMY_DOWN && e.hp == 0);
}

int main() {
    testStack(); testQueue(); testList(); testTree(); testCombat();
    CHECK(memtrack::allocs == memtrack::frees);                    // M1
    std::printf("%d pemeriksaan, %d gagal. [memori] dibuat=%d dibebaskan=%d\n", checks, fails, memtrack::allocs, memtrack::frees);
    return fails ? 1 : 0;
}
