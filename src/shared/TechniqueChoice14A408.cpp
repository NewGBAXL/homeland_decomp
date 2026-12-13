// A weighted pick among up to 10 candidate techniques (alone unk_14A408,
// server unk_0DECB8). Candidates are kept sorted by weight, heaviest
// first. Adding one drops weaker candidates of the same group and key, and
// ties land at a random place among equals. Choose then picks one at random
// in proportion to its weight. Names are placeholders.
// NONMATCHING: Add (96%): the compaction loop's start index is not folded
// to a constant in the original (it keeps a "start < 10" guard and a
// computed trip count), and registers differ from there. Choose (99.3%):
// count and total sit in swapped registers; no declaration order fixes it.
#include "types.h"
#include "game/Random.h"

struct TechniqueGroupRow { // gTechniqueInfo (StateCC.h), by field
    /* 0x00 */ u8 unk0[2];
    /* 0x02 */ u16 mGroup;
    /* 0x04 */ u8 unk4[0x14 - 4];
};
extern const TechniqueGroupRow gTechniqueInfo[];

static inline u16 TechniqueGroup(int id) {
    if (id < 1 || id >= 0xFB) {
        while (true) {
        }
    }
    return gTechniqueInfo[id].mGroup;
}

struct TechniqueCandidate {
    int mWeight;
    int mTechnique;
    u32 mKey;
};

struct TechniqueChoice {
    enum { MAX = 10 };

    TechniqueCandidate mCandidates[MAX];
    int mChosen;

    void RemoveWeaker(u16 group, u32 key, int best) {
        int count = 0;
        int i;
        for (i = 0; i < MAX; i++) {
            TechniqueCandidate* c = &mCandidates[i];
            if (c->mWeight == 0) {
                break;
            }
            if (group == TechniqueGroup(c->mTechnique) && key == c->mKey && c->mWeight < best) {
                continue;
            }
            if (i != count) {
                mCandidates[count] = mCandidates[i];
            }
            count++;
        }
        for (i = count; i < MAX; i++) {
            mCandidates[i].mWeight = 0;
        }
    }
    void Reset();
    void Add(int weight, int technique, u32 key, int margin);
    void Choose();
    int Technique(int i);
    u32 Key(int i);
};

TechniqueChoice gTechniqueChoice;

void TechniqueChoice::Reset() {
    for (int i = 1; i < MAX; i++) {
        mCandidates[i].mWeight = 0;
    }
    mCandidates[0].mWeight = 0;
    mCandidates[0].mTechnique = 0xF8;
    mCandidates[0].mKey = 0;
    mChosen = 0;
}

#pragma push
#pragma opt_dead_assignments off
void TechniqueChoice::Add(int weight, int technique, u32 key, int margin) {
    if (weight <= 0) {
        return;
    }
    u16 group = TechniqueGroup(technique);
    int i;
    if (group != 0) {
        int best = weight;
        for (i = 0; i < MAX; i++) {
            TechniqueCandidate* c = &mCandidates[i];
            if (c->mWeight == 0) {
                break;
            }
            if (group == TechniqueGroup(c->mTechnique) && key == c->mKey && best < c->mWeight) {
                best = c->mWeight;
            }
        }
        best -= margin;
        RemoveWeaker(group, key, best);
        if (weight < best) {
            return;
        }
    }
    for (i = 0; i < MAX; i++) {
        if (mCandidates[i].mWeight <= weight) {
            break;
        }
    }
    if (i >= MAX) {
        return;
    }
    int end;
    for (end = i; end < MAX; end++) {
        if (mCandidates[end].mWeight < weight) {
            break;
        }
    }
    if (i < end) {
        i = fn_8001A938(&lbl_801ACAA4, i, end);
    }
    for (int j = MAX - 1; j > i; j--) {
        mCandidates[j] = mCandidates[j - 1];
    }
    mCandidates[i].mWeight = weight;
    mCandidates[i].mTechnique = technique;
    mCandidates[i].mKey = key;
}
#pragma pop

void TechniqueChoice::Choose() {
    int weights[MAX];
    int count = 0;
    int total = 0;
    int i;
    for (i = 0; i < MAX; i++) {
        if (mCandidates[i].mWeight <= 0) {
            break;
        }
        weights[i] = mCandidates[i].mWeight;
        total += weights[i];
        count++;
    }
    if (count <= 1) {
        mChosen = 0;
        return;
    }
    int r = fn_8001A938(&lbl_801ACAA4, 0, total - 1);
    for (i = 0; i < MAX; i++) {
        if (r < weights[i]) {
            mChosen = i;
            return;
        }
        r -= weights[i];
    }
    mChosen = 0;
    while (true) {
    }
}

int TechniqueChoice::Technique(int i) {
    if (i < 0 || i >= MAX) {
        while (true) {
        }
    }
    return mCandidates[i].mTechnique;
}

u32 TechniqueChoice::Key(int i) {
    if (i < 0 || i >= MAX) {
        while (true) {
        }
    }
    return mCandidates[i].mKey;
}

void TechniqueChoiceNop() {}
