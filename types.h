// types.h - tipe dasar yang dipakai bersama oleh seluruh modul
#pragma once

enum Attack { ATK_SLASH = 0, ATK_THRUST = 1, ATK_SWEEP = 2 };

inline const char* attackName(Attack a) {
    switch (a) {
        case ATK_SLASH:  return "SLASH (tebasan cepat)";
        case ATK_THRUST: return "THRUST (tusukan tajam)";
        default:         return "SWEEP (tebasan menyapu bawah)";
    }
}
inline const char* attackShort(Attack a) {
    switch (a) {
        case ATK_SLASH:  return "SLASH";
        case ATK_THRUST: return "THRUST";
        default:         return "SWEEP";
    }
}
inline char attackCode(Attack a) { return a == ATK_SLASH ? 'S' : (a == ATK_THRUST ? 'T' : 'W'); }
