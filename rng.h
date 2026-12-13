// rng.h - generator acak xorshift32 dengan state yang dapat disimpan/dipulihkan
// (dipakai agar Undo tidak bisa dipakai untuk "mengundi ulang" hasil)
#pragma once
#include <cstdint>

struct Rng {
    uint32_t state;
    explicit Rng(uint32_t seed = 2026u) : state(seed ? seed : 1u) {}
    uint32_t next() {
        uint32_t x = state;
        x ^= x << 13; x ^= x >> 17; x ^= x << 5;
        state = x;
        return x;
    }
    double uniform() { return next() / 4294967296.0; }   // [0,1)
    bool   chance(double p) { return uniform() < p; }
    int    range(int n) { return (int)(next() % (uint32_t)n); }
};
