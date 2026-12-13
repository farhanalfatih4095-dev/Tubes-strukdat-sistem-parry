// boss_list.h - Singly Linked List untuk rangkaian tahap (boss & tempat istirahat)
#pragma once

enum StageType { STAGE_BOSS, STAGE_REST };

struct StageNode {
    int        id;
    StageType  type;
    char       name[32];
    int        maxHp;          // 0 untuk STAGE_REST
    double     atkScale;       // pengali kerusakan/posture serangan
    double     parryChance;    // peluang parry pemain berhasil
    double     dodgeChance;    // peluang dodge pemain berhasil
    int        thrLowHpPct;    // ambang "HP pemain rendah" (AI)
    int        thrEnemyPost;   // ambang "posture musuh tinggi" (AI)
    StageNode* next;
};

StageNode makeBoss(const char* name, int maxHp, double scale, double parry, double dodge,
                   int thrLowHpPct, int thrEnemyPost);
StageNode makeRest(const char* name);

class BossList {
public:
    BossList();
    ~BossList();
    BossList(const BossList&) = delete;
    BossList& operator=(const BossList&) = delete;

    StageNode* appendStage(const StageNode& t);                  // O(1) via tail
    StageNode* insertAfter(StageNode* pos, const StageNode& t);  // O(1)
    StageNode* current() const { return cur_; }
    bool advance();            // maju ke tahap berikut; false bila sudah di akhir
    bool isLast() const;       // O(1)
    int  count() const;        // O(n)
    int  indexOfCurrent() const; // 1-based, O(n)
    void resetCurrent() { cur_ = head_; }
    void destroy();            // O(n)

private:
    StageNode* head_;
    StageNode* tail_;
    StageNode* cur_;
    int        nextId_;
    StageNode* makeNode(const StageNode& t);
};
