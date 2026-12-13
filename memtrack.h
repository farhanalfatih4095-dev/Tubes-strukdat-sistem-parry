// memtrack.h - penghitung alokasi/dealokasi node (untuk bukti tidak ada memory leak)
#pragma once
namespace memtrack {
    inline int allocs = 0;
    inline int frees  = 0;
}
