// NONMATCHING: fn_2_22884 99% (the count's register).
// A player's technique list on the host (alone unk_0223B8, server
// unk_0E7110; SPlayer+0x490): client unk_08BDC4's TechniqueArray with the
// host's additions, which tell the clients what was learnt or forgotten
// (message 0x204 per technique, 0x205 per batch). The functions keep their
// address names, as the host sources call them. Placeholder names.
#include "types.h"
#include "game/common.h"
#include "game/StateCCP.h"
#include "game/SCreature.h"
#include "game/StateS.h"
#include "game/HostMsg.h"

#ifdef MODULE_SERVER
#define fn_2_223B8 fn_4_E7110
#define fn_2_2255C fn_4_E72FC
#define fn_2_225F0 fn_4_E7390
#define fn_2_226CC fn_4_E74A4
#define fn_2_22760 fn_4_E7538
#define fn_2_22838 fn_4_E76CC
#define fn_2_22884 fn_4_E7718
#define fn_2_22904 TechniquesBetweenLevels // stripped by the server link
#define fn_2_229F8 fn_4_E7798
#define fn_2_22A54 fn_4_E77C4
#define fn_2_22ACC fn_4_E783C
#define fn_2_22B90 fn_4_E78B4
#define lbl_2_rodata_A3E4 lbl_4_rodata_A04C
#endif

extern "C" void qsort(void* base, u32 count, u32 size, int (*compare)(const void*, const void*));
void SortTechniques(u8* techniques, int count); // CAbio.cpp
int CompareTechniques(const void* a, const void* b);

// The techniques a kind learns, by level (id 0 ends).
struct LearnedTechnique {
    u8 mLevel;
    u8 mId;
};
extern "C" const LearnedTechnique* const lbl_2_rodata_A3E4[0x26];

extern "C" {
u8 fn_2_22A54(TechniqueArray* a, u8 id);
u8 fn_2_22ACC(TechniqueArray* a, u8 id);
void fn_2_22B90(TechniqueArray* a);

// Brings the list up to the owner's kind and level: learns the techniques
// of the levels reached and forgets the others, telling the clients of
// each one if send is set. Whether anything changed.
u8 fn_2_223B8(TechniqueArray* a, SPlayer* owner, u8 send) {
    CCreature* c = owner->Base();
    int kind = c->unk2;
    int lv = c->mLevel;
    if (kind < 1 || kind > 0x26) {
        while (true) {
        }
    }
    u8 level = lv;
    const LearnedTechnique* e = lbl_2_rodata_A3E4[kind - 1];
    u8 changed = 0;
    for (; e->mId; e++) {
        if (e->mLevel <= level) {
            if (fn_2_22A54(a, e->mId)) {
                changed = 1;
                if (send) {
                    owner->mZone->Touch();
#ifdef MODULE_SERVER
                    u8 id = e->mId;
                    u16 player = owner->Base()->mId;
                    if (BeginHostMsg(0x204)) {
                        HostWriteU16(player);
                        HostWriteS8(0);
#else
                    u16 player;
                    u8 id = e->mId;
                    player = owner->Base()->mId;
                    if (BeginHostMsg(0x204)) {
                        HostWriteU16(player);
                        HostWriteS8(0);
#endif
                        gHostStream->WriteU8(id);
                        EndHostMsg();
                    }
                }
            }
        } else if (e->mLevel > level) {
            if (fn_2_22ACC(a, e->mId)) {
                changed = 1;
                if (send) {
                    owner->mZone->Touch();
#ifdef MODULE_SERVER
                    u16 player;
                    u8 id = e->mId;
                    player = owner->Base()->mId;
                    if (BeginHostMsg(0x204)) {
                        HostWriteU16(player);
                        HostWriteS8(1);
#else
                    u8 id = e->mId;
                    u16 player = owner->Base()->mId;
                    if (BeginHostMsg(0x204)) {
                        HostWriteU16(player);
                        HostWriteS8(1);
#endif
                        gHostStream->WriteU8(id);
                        EndHostMsg();
                    }
                }
            }
        }
    }
    if (changed) {
        fn_2_22B90(a);
    }
    return changed;
}

// Adds count techniques; whether all were new.
bool fn_2_2255C(TechniqueArray* a, int count, const u8* ids) {
    int changed = 0;
    int failed = 0;
    for (u32 i = 0; i < (u32)count; i++) {
        u8 ok = fn_2_22A54(a, ids[i]);
        if (ok) {
            changed++;
        }
        if (!ok) {
            failed++;
        }
    }
    if (changed > 0) {
        fn_2_22B90(a);
    }
    return failed == 0;
}

// Adds them and tells the clients (message 0x205, kind 0).
bool fn_2_225F0(TechniqueArray* a, SPlayer* owner, int count, const u8* ids, int flag) {
    u16 player;
    bool ok;
    ok = fn_2_2255C(a, count, ids);
    owner->mZone->Touch();
    player = owner->Base()->mId;
    if (BeginHostMsg(0x205)) {
        HostWriteU16(player);
        HostWriteS8(0);
        HostWriteS8(count);
        HostWriteData((void*)ids, (s8)count);
        HostWriteS8(flag);
        EndHostMsg();
    }
    return ok;
}

// Removes count techniques; whether all were there.
bool fn_2_226CC(TechniqueArray* a, int count, const u8* ids) {
    int changed = 0;
    int failed = 0;
    for (u32 i = 0; i < (u32)count; i++) {
        u8 ok = fn_2_22ACC(a, ids[i]);
        if (ok) {
            changed++;
        }
        if (!ok) {
            failed++;
        }
    }
    if (changed > 0) {
        fn_2_22B90(a);
    }
    return failed == 0;
}

// Removes them and tells the clients (message 0x205, kind 1).
bool fn_2_22760(TechniqueArray* a, SPlayer* owner, int count, const u8* ids) {
    u16 player;
    bool ok;
    ok = fn_2_226CC(a, count, ids);
    HostSendEscaped(owner);
    player = owner->Base()->mId;
    if (BeginHostMsg(0x205)) {
        HostWriteU16(player);
        HostWriteS8(1);
        HostWriteS8(count);
        HostWriteData((void*)ids, (s8)count);
        HostWriteS8(0);
        EndHostMsg();
    }
    return ok;
}

static inline u8 TechniqueAt(TechniqueArray* a, int i) {
    if (i < 0 || i >= a->mCount) {
        while (true) {
        }
    }
    return a->mIds[i];
}

#ifdef MODULE_SERVER
// Forgets every technique but 3 and 4, telling the clients.
void fn_4_E7648(TechniqueArray* a, SPlayer* owner) {
    u8 ids[0x30];
    int n = 0;
    for (u32 i = 0; i < (u32)a->mCount; i++) {
        u8 id = TechniqueAt(a, i);
        if (id != 4 && (u8)(s8)id != 3) {
            ids[n++] = id;
        }
    }
    fn_2_22760(a, owner, n, ids);
}
#endif

// Forgets the 19 techniques 0x9D-0xAF.
void fn_2_22838(TechniqueArray* a) {
    u8 ids[0x13];
    for (int i = 0; i < 0x13; i++) {
        ids[i] = 0x9D + i;
    }
    fn_2_226CC(a, 0x13, ids);
}

// Copies the list to out (0x2E bytes, zero-filled); returns the count.
int fn_2_22884(TechniqueArray* a, u8* out) {
    int count = a->mCount;
    int i;
    int n = 0;
    for (i = 0; i < count; i++) {
        if (i < 0 || i >= count) {
            while (true) {
            }
        }
        out[n++] = a->mIds[i];
        if (i >= count) {
            while (true) {
            }
        }
    }
    for (u32 j = n; j < 0x2E; j++) {
        out[j] = 0;
    }
    return n;
}

// The techniques kind learns going from level from to level to (or loses
// going back), sorted; returns how many.
// The server link stripped this (nothing calls it there), and the server has
// no SortTechniques/CompareTechniques, so the full-source build leaves it out.
#if !(defined(MODULE_SERVER) && defined(LINK_ALL))
int fn_2_22904(u8* out, int kind, u8 from, u8 to) {
    if (kind < 1 || kind > 0x26) {
        while (true) {
        }
    }
    const LearnedTechnique* e = lbl_2_rodata_A3E4[kind - 1];
    int n = 0;
    if (from < to) {
        for (; e->mId; e++) {
            if (from + 1 <= e->mLevel && e->mLevel <= to) {
                out[n++] = e->mId;
            }
        }
    }
    if (to < from) {
        for (; e->mId; e++) {
            if (to + 1 <= e->mLevel && e->mLevel <= from) {
                out[n++] = e->mId;
            }
        }
    }
    SortTechniques(out, n);
    return n;
}
#endif

// The number of techniques in a saved list.
int fn_2_229F8(const u8* ids) {
    int n = 0;
    for (int i = 0; i < 0x2E; i++) {
        if (!ids[i]) {
            break;
        }
        n++;
    }
    return n;
}

}

// The server link stripped this (nothing calls it there), and the server has
// no SortTechniques/CompareTechniques, so the full-source build leaves it out.
#if !(defined(MODULE_SERVER) && defined(LINK_ALL))
void TechniqueArray::Sort() {
    qsort(mIds, mCount, 1, CompareTechniques);
}
#endif

extern "C" {

u8 fn_2_22A54(TechniqueArray* a, u8 id) {
    int count = a->mCount;
    u8 added;
    if (a->IndexOf(id) >= 0) {
        added = 0;
    } else if (count < 0x2E) {
        added = 1;
        a->mIds[a->mCount++] = id;
    } else {
        added = 0;
    }
    return added;
}

u8 fn_2_22ACC(TechniqueArray* a, u8 id) {
    int i;
    int count = a->mCount;
    for (i = 0; i < count; i++) {
        if (id == a->mIds[i]) {
            break;
        }
    }
    if (i < count) {
        a->mCount--;
        for (; i < a->mCount; i++) {
            a->mIds[i] = a->mIds[i + 1];
        }
        return 1;
    }
    return 0;
}

}

void TechniqueArray::AddObserver(TechniqueArrayObserver* observer) {
    if (!observer) {
        while (true) {
        }
    }
    if (mObserver) {
        while (true) {
        }
    }
    mObserver = observer;
}

void TechniqueArray::RemoveObserver(TechniqueArrayObserver* observer) {
    if (!observer) {
        while (true) {
        }
    }
    if (mObserver != observer) {
        while (true) {
        }
    }
    mObserver = 0;
}

extern "C" void fn_2_22B90(TechniqueArray* a) {
    if (a->mObserver) {
        a->mObserver->OnChanged(a);
    }
}
