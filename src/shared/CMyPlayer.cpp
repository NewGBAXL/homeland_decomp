// The creature manager (client): the object table, creating and finding
// creatures. RTTI and the table's name call it CCreatureManager; the unit
// keeps the splitter's name. Placeholder names.
// NONMATCHING: all 41 functions written; 33 match. CreateMyPlayer and the
// spawn handlers (fn_3_29804 to fn_3_2A2A4) differ mostly in the order the
// Create* arguments are loaded: the original loads the narrow ones (the
// id, hp, power, level, CAbio's flags) first, which it does when the
// Create* parameters are u16/s16/u8. Typing them so means typing the
// constructors the same way down to CCreature (else Create* gains a
// clrlwi/extsh), a change across ten units and their symbols; measured,
// not landed (makes CreateMyPlayer, fn_3_29804, fn_3_29B20, fn_3_2A2A4
// and the CNetPlayer constructor exact). The remote player spawn
// (fn_3_29C0C) also differs: the original tests FindCreature's result
// with an unreachable hang (beq and bne to the same place), left out
// here; and each FlagReader::Next branches with beq/b where ours has bne.
// Tried for the branch: == 0, an empty then (alone or with else r =
// false), a mask or bit variable, r = false first, an int result, a
// ternary (also ? r : false and ? true : false), if/else assigning both
// values, an early return true / return r, != 0, the bit test on either
// side of the &, and the test in a nested inline Test(pos).
// DrawNames (98.8%): for the icon's alpha the original converts alpha to
// f32 (fsubs) before the double product with 0.7; (f32)alpha * 0.7 folds
// to one double conversion here, and the pool's 0.7 and 32.0 swap places.
#include "game/MaxPlayers.h"
#ifdef MODULE_ALONE
#include "alone/CMyPlayer.h"
#endif
// The head of the file's constants (see HostRodata.h): the header blocks and
// a size table this file never reads (the modules differ in a few words).
static const u32 sRodataMask[2] = {0xEBEBEBE6, 0x10101010};
static const u32 sRodataHead[2] = {0, 0};
static const u32 sRodataHead6[2] = {6, 0};
#ifdef MODULE_ALONE
static const u32 sSizeTable[394] = {
    0x1EC, 0x1EC, 0x1EC, 0x1, 0x18, 0x10, 0x198, 0x4,
    0x1, 0x4, 0x1, 0x4, 0x1, 0xC, 0x1EC, 0x1EC,
    0x1, 0x98, 0x60, 0x58, 0x38, 0x3C, 0x28, 0x2C,
    0x1EC, 0x1EC, 0x1EC, 0x1EC, 0x2, 0x10, 0x1EC, 0x10,
    0x1EC, 0x18, 0xC, 0x10, 0x10, 0x10, 0x10, 0x1EC,
    0x4, 0x4, 0x4, 0x4, 0x4, 0x4, 0x8, 0x4,
    0x4, 0xC, 0x8, 0x8, 0xC, 0xC, 0x8, 0x2,
    0x10, 0x20, 0x4, 0xA0, 0xA0, 0xA0, 0xA4, 0xA0,
    0x2, 0x2, 0x2, 0x2, 0x4, 0xA0, 0x2, 0x2,
    0x6, 0x28, 0x2, 0x4, 0x4, 0x10, 0x24, 0x24,
    0x28, 0x4, 0x1EC, 0x1EC, 0x1EC, 0x6, 0x4, 0x2,
    0x2, 0x4, 0x6, 0x4, 0x6, 0x4, 0x2, 0xA,
    0x8, 0x4, 0x4, 0x2, 0x4, 0x4, 0x4, 0x4,
    0x4, 0x4, 0x4, 0x24, 0xC, 0xC8, 0x1EC, 0x68,
    0x6, 0xA, 0x4, 0x4, 0x4, 0x6, 0x2, 0x8,
    0x4, 0x2, 0x4, 0x2, 0x18, 0x14, 0x18, 0x8,
    0x10, 0x10, 0x10, 0x2, 0x2, 0x14, 0x4, 0x4,
    0xC, 0x4, 0x28, 0x2, 0x2, 0x8, 0x4, 0x10,
    0x4, 0x4, 0x4, 0x2, 0x4, 0x2E, 0x2E, 0x2,
    0x10, 0x4, 0x34, 0x24, 0x1EC, 0x4, 0x2, 0x4,
    0x8, 0x4, 0x18, 0x2, 0x8, 0x4, 0x20, 0x1C,
    0x2, 0x10, 0x8, 0x24, 0x6, 0x6, 0x6, 0x4,
    0x4, 0x4, 0x2, 0x4, 0x50, 0x2, 0x4, 0x1EC,
    0x1EC, 0x2, 0x88, 0x6, 0x2, 0x60, 0x2, 0x38,
    0xD4, 0x14, 0xC4, 0x2, 0xC4, 0x6, 0x4, 0x4,
    0x2, 0x2, 0x2, 0x4, 0x8, 0x6, 0x2, 0x8,
    0xC, 0x4, 0x1EC, 0x1EC, 0x1EC, 0x6, 0x2, 0x4,
    0x4, 0x1EC, 0x2, 0xFE, 0x4, 0x6, 0x2, 0x2,
    0x2, 0x18, 0x18, 0xC, 0x10, 0xC, 0x10, 0xC,
    0x10, 0xC, 0x8, 0x4, 0x40, 0x6, 0x2, 0x4,
    0x4, 0x4, 0x4, 0x4, 0x2, 0x4, 0x2, 0x4,
    0x1E, 0x4, 0x8, 0x4, 0x4, 0x2, 0x2, 0x4,
    0x2, 0x4, 0x4, 0x1EC, 0x2, 0x2, 0x2, 0x8,
    0x6, 0x6, 0x1EC, 0x6, 0x10, 0x18, 0x1, 0x8,
    0xA, 0x2, 0x4, 0x8, 0x4, 0xC, 0x2, 0x4,
    0x1, 0x1, 0x2, 0x1, 0x4, 0x1C, 0x14, 0x14,
    0xC, 0x8, 0xC, 0x8, 0xC, 0x8, 0xC, 0x4,
    0x20, 0x8, 0xC, 0x4, 0x8, 0x4, 0x1, 0x1,
    0x1, 0x8, 0x4, 0x10, 0x2, 0x4, 0x8, 0x4,
    0x1EC, 0x4, 0x4, 0x4, 0x4, 0x4, 0x4, 0x8,
    0x10, 0x10, 0x10, 0x10, 0xC, 0xC, 0x1, 0x1,
    0x1, 0x1, 0x1, 0x1, 0x1, 0x8, 0x8, 0x1C,
    0x18, 0xC, 0x8, 0x1, 0x1, 0x1, 0x1, 0x1,
    0x1, 0x1, 0x2C, 0x1, 0x1, 0x2C, 0x1, 0x1,
    0x2C, 0x28, 0x2C, 0x28, 0x24, 0x8, 0x8, 0x8,
    0x1, 0x8, 0x8, 0x4, 0x1, 0x4, 0x1, 0x1,
    0x8, 0x4, 0x8, 0x2, 0x1, 0x8, 0x4, 0x4,
    0x1, 0x10, 0x1, 0x4, 0x1, 0x8, 0x1, 0x1EC,
    0x259FFFF, 0x259FFFF, 0x6000, 0x6000, 0xC000, 0x4000, 0x10000, 0x4000,
    0x14000, 0xC000,
};
#else
static const u32 sSizeTable[394] = {
    0x1EC, 0x1EC, 0x1EC, 0x1, 0x18, 0x10, 0x198, 0x4,
    0x1, 0x4, 0x1, 0x4, 0x1, 0xC, 0x1EC, 0x1EC,
    0x1, 0x98, 0x60, 0x58, 0x38, 0x3C, 0x28, 0x2C,
    0x1EC, 0x1EC, 0x1EC, 0x1EC, 0x2, 0x10, 0x1EC, 0x10,
    0x1EC, 0x18, 0xC, 0x10, 0x10, 0x10, 0x10, 0x1EC,
    0x4, 0x4, 0x4, 0x4, 0x4, 0x4, 0x8, 0x4,
    0x4, 0xC, 0x8, 0x8, 0xC, 0xC, 0x8, 0x2,
    0x10, 0x20, 0x4, 0xA0, 0xA0, 0xA0, 0xA4, 0xA0,
    0x2, 0x2, 0x2, 0x2, 0x4, 0xA0, 0x2, 0x2,
    0x6, 0x28, 0x2, 0x4, 0x4, 0x10, 0x24, 0x24,
    0x28, 0x4, 0x1EC, 0x1EC, 0x1EC, 0x6, 0x4, 0x2,
    0x2, 0x4, 0x6, 0x4, 0x6, 0x4, 0x2, 0xA,
    0x8, 0x4, 0x4, 0x2, 0x4, 0x4, 0x4, 0x4,
    0x4, 0x4, 0x4, 0x24, 0xC, 0x10C, 0x1EC, 0x8C,
    0x6, 0xA, 0x4, 0x4, 0x4, 0x6, 0x2, 0x8,
    0x4, 0x2, 0x4, 0x2, 0x18, 0x14, 0x18, 0x8,
    0x10, 0x10, 0x10, 0x2, 0x2, 0x14, 0x4, 0x4,
    0xC, 0x4, 0x28, 0x2, 0x2, 0x8, 0x4, 0x10,
    0x4, 0x4, 0x4, 0x2, 0x4, 0x2E, 0x2E, 0x2,
    0x10, 0x4, 0x34, 0x24, 0x1EC, 0x4, 0x2, 0x4,
    0x8, 0x4, 0x18, 0x2, 0x8, 0x4, 0x20, 0x1C,
    0x2, 0x10, 0x8, 0x24, 0x6, 0x6, 0x6, 0x4,
    0x4, 0x4, 0x2, 0x4, 0x50, 0x2, 0x4, 0x1EC,
    0x1EC, 0x2, 0x88, 0x6, 0x2, 0x60, 0x2, 0x38,
    0xD4, 0x14, 0xC4, 0x2, 0xC4, 0x6, 0x4, 0x4,
    0x2, 0x2, 0x2, 0x4, 0x8, 0x6, 0x2, 0x8,
    0xC, 0x4, 0x1EC, 0x1EC, 0x1EC, 0x6, 0x2, 0x4,
    0x4, 0x1EC, 0x2, 0xFE, 0x4, 0x6, 0x2, 0x2,
    0x2, 0x18, 0x18, 0xC, 0x10, 0xC, 0x10, 0xC,
    0x10, 0xC, 0x8, 0x4, 0x40, 0x6, 0x2, 0x4,
    0x4, 0x4, 0x4, 0x4, 0x2, 0x4, 0x2, 0x4,
    0x1E, 0x4, 0x8, 0x4, 0x4, 0x2, 0x2, 0x4,
    0x2, 0x4, 0x4, 0x1EC, 0x2, 0x2, 0x2, 0x8,
    0x6, 0x6, 0x1EC, 0x6, 0x10, 0x18, 0x1, 0x8,
    0xA, 0x2, 0x4, 0x8, 0x4, 0xC, 0x2, 0x4,
    0x1, 0x1, 0x2, 0x1, 0x4, 0x1C, 0x14, 0x14,
    0xC, 0x8, 0xC, 0x8, 0xC, 0x8, 0xC, 0x4,
    0x20, 0x8, 0xC, 0x4, 0x8, 0x4, 0x1, 0x1,
    0x1, 0x8, 0x4, 0x10, 0x2, 0x4, 0x8, 0x4,
    0x1EC, 0x4, 0x4, 0x4, 0x4, 0x4, 0x4, 0x8,
    0x10, 0x10, 0x10, 0x10, 0xC, 0xC, 0x1, 0x1,
    0x1, 0x1, 0x1, 0x1, 0x1, 0x8, 0x8, 0x1C,
    0x18, 0xC, 0x8, 0x1, 0x1, 0x1, 0x1, 0x1,
    0x1, 0x1, 0x50, 0x1, 0x1, 0x50, 0x1, 0x1,
    0x50, 0x4C, 0x50, 0x4C, 0x24, 0x8, 0x8, 0x8,
    0x1, 0x8, 0x8, 0x4, 0x1, 0x4, 0x1, 0x1,
    0x8, 0x4, 0x8, 0x2, 0x1, 0x8, 0x4, 0x4,
    0x1, 0x10, 0x1, 0x4, 0x1, 0x8, 0x1, 0x1EC,
    0x259FFFF, 0x259FFFF, 0x6000, 0x6000, 0xC000, 0x4000, 0x10000, 0x4000,
    0x14000, 0xC000,
};
#endif
#include "game/StateCCP.h"
#include "game/StateCMonster.h"
#include "game/Camera.h"
#include "game/main/CellArray.h"
#include "game/RelFrame.h"
#include "game/main/mpsStream.h"

#include "game/ObjArray.h"

// A walk over the creatures in the object table (ObjectIters00B71C.cpp).
struct ObjectRange {
    ObjectRange(Camera* camera);
    void Next();

    CCreature** mBegin;
    CCreature** mEnd;
    CCreature** mCur;
};

class CCitizen : public CCreature {
public:
    CCitizen(int id, int name, int a, int b, int c, int d, f32 e);
    virtual int VD0();
    u8 unk3B8[0x3D0 - 0x3B8];
};
class CThoughtBeing : public CCreature {
public:
    CThoughtBeing(int id, int a, int b, int c, int d);
    virtual int VD0();
    u8 unk3B8[4];
};
class CAbio : public CCreature {
public:
    CAbio(int id, int a, int b, int c, int d, int e); // fn_3_19434 (CAbio_3.cpp)
    virtual int VD0();
    u8 unk3B8[4];
};
class CSubPlayer : public CControllablePlayer {
public:
    CSubPlayer(int id, int a, int b, int c, int d, int e, s16 f, int type, int g);
    virtual int VD0();
    virtual PlayerData* GetData();
    virtual void StartWalk();
    virtual void Walk(const Vec2* from, const Vec2* to, u8 a);
    virtual Menu* V11C();
    virtual Menu* V120();
    virtual Menu* OpenMainMenu();
    virtual Menu* V128();
};

// The creature table.
class CCreatureManager : public ObjArray {
public:
    CCreatureManager() {}
    ~CCreatureManager() {}
};

CCreatureManager gObjectTable;
CCreature* gLocalPlayer;
CCreature* gSubPlayer;
extern "C" {
CCreature* fn_80019178(ObjArray* table, int index); // the object in a cell (main.dol)
void fn_3_1F6C8(CCreature* creature);              // deletes a creature (CCreature.cpp)
void OSYieldThread();
}

void DeleteCreatures();
void StopMotion(CPlayer* player); // (CPlayer.cpp)
extern "C" {
void fn_8001BFB8();                                         // (main.dol)
void* fn_80017DDC(unsigned long size, void* buf, unsigned long cap); // placement new with a check (main.dol)
void* memset(void* dst, int c, unsigned long n);
}
// The creatures kept across a zone change (CZone.cpp). Placeholder.
struct KeepList {
    /* 0x00 */ u16 mIds[(CAM_PLAYER_SLOTS + 1) & ~1]; // a player slot each: 0x12 in alone, 0x24 in the client
    /* 0x24/0x48 */ int mCount;
    /* 0x4C */ u8 unk4C[4];

    int IndexOf(u16 id) {
        for (int i = 0; i < mCount; i++) {
            if (id == mIds[i]) {
                return i;
            }
        }
        return -1;
    }
};
extern KeepList lbl_3_bss_5BB68;

// A reflect slot of a creature (0x2C bytes). Placeholder names.
struct ReflectSlot {
    ReflectSlot() { mActive = 0; }
    ~ReflectSlot() {
        mActive = 0;
        mObject = 0;
    }

    /* 0x00 */ void* mObject;
    /* 0x04 */ u8 mActive;
    /* 0x05 */ u8 unk5[0x27];
};
// The slots, after a word cleared with them (0x164 bytes).
struct ReflectSlots {
    ReflectSlots() {
        m0 = 0;
        memset(mSlots, 0, sizeof(mSlots));
    }

    /* 0x00 */ int m0;
    /* 0x04 */ ReflectSlot mSlots[8];
};
struct ReflectSet {
    static void* operator new(unsigned long size, void* buf, unsigned long cap) { return fn_80017DDC(size, buf, cap); }
    ReflectSet(CCreature* owner) : mOwner(owner) {}

    /* 0x00 */ CCreature* mOwner;
    /* 0x04 */ ReflectSlots mSlots;
};

void InitCreatures() {
    gObjectTable.Create(2, 0x7AC, 0x1E + MAX_PLAYERS, (int)"CCreatureManager");
    gLocalPlayer = 0;
    gSubPlayer = 0;
}

void ReleaseCreatures() {
    DeleteCreatures();
    gObjectTable.Release();
}

#pragma push
#pragma optimization_level 0
void DeleteCreatures() {
    ObjArray* table = &gObjectTable;
    for (int i = table->mCount; i--;) {
        if (table->mUsed[i]) {
            fn_3_1F6C8(fn_80019178(table, i));
        }
    }
}
#pragma pop

// Runs every creature; deletes those marked.
void UpdateCreatures() {
    ObjectRange range = ObjectRange(&gCamera);
    while (range.mCur < range.mEnd) {
        CCreature* c = *range.mCur;
        range.Next();
        c->VDC();
        if (c->m369) {
            fn_3_1F6C8(c);
        }
        OSYieldThread();
    }
}

CCreature* CreateMyPlayer(int id, int a, int b, int c, int d, int e, int f, int g, int h, int i) {
    return gLocalPlayer = new CMyPlayer(id, a, b, c, d, e, f, g, h, i);
}

CCreature* CreateSubPlayer(int id, int a, int b, int c, int d, int e, s16 f, int type, int g) {
    return gSubPlayer = new CSubPlayer(id, a, b, c, d, e, f, type, g);
}

CCreature* CreateNetPlayer(int id, int a, int b, int c, int d, int e, int f, int g, int h, int i, u8 j, u8 k, int l) {
    return new CNetPlayer(id, a, b, c, d, e, f, g, h, i, j, k, l);
}

CCreature* CreateMonster(int id, int a, int b, int c, int d, int e, f32 f) {
    return new CMonster(id, a, b, c, d, e, f);
}

CCreature* CreateCitizen(int id, int name, int a, int b, int c, int d, f32 e) {
    return new CCitizen(id, name, a, b, c, d, e);
}

CCreature* CreateThoughtBeing(int id, int a, int b, int c, int d) {
    return new CThoughtBeing(id, a, b, c, d);
}

CCreature* CreateAbio(int id, int a, int b, int c, int d, int e) {
    return new CAbio(id, a, b, c, d, e);
}

// The number of players.
int CountPlayers() {
    int count = 0;
    ObjectRange range = ObjectRange(&gCamera);
    while (range.mCur < range.mEnd) {
        if ((*range.mCur)->mType & 0x10) {
            count++;
        }
        range.Next();
    }
    return count;
}

int CountNonPlayers() {
    int count = 0;
    ObjectRange range = ObjectRange(&gCamera);
    while (range.mCur < range.mEnd) {
        if (!((*range.mCur)->mType & 0x10)) {
            count++;
        }
        range.Next();
    }
    return count;
}

CCreature* FindCreature(u16 id) {
    ObjectRange range = ObjectRange(&gCamera);
    while (range.mCur < range.mEnd) {
        CCreature* c = *range.mCur;
        range.Next();
        if (id == c->mId) {
            return c;
        }
    }
    return 0;
}

// The local players wait for the host.
void WaitForHost() {
    ChangeState((CControllablePlayer*)gLocalPlayer, new ((CControllablePlayer*)gLocalPlayer) StateCCPWaitMessage);
    if (gSubPlayer) {
        ChangeState((CControllablePlayer*)gSubPlayer, new ((CControllablePlayer*)gSubPlayer) StateCCPWaitMessage);
    }
}

void ResetPlayerView() {
    ObjectRange range = ObjectRange(&gCamera);
    while (range.mCur < range.mEnd) {
        CCreature* c = *range.mCur;
        c->GetBalloon()->Clear();
        c->mFloatText.Clear();
        range.Next();
    }
    fn_8001BFB8();
}

// Clears the creatures for a zone change: all of them (modes 1 and 3), or
// all but the kept players.
void ClearCreatures(int mode) {
    KeepList* keep = &lbl_3_bss_5BB68;
    ObjectRange range = ObjectRange(&gCamera);
    while (range.mCur < range.mEnd) {
        CCreature* c = *range.mCur;
        if (mode == 1 || mode == 3) {
            fn_3_1F6C8(c);
        } else {
            if (keep->IndexOf(c->GetId()) >= 0) {
                if (!(c->mType & 0x10)) {
                    while (true) {
                    }
                }
                StopMotion((CPlayer*)c);
            } else {
                if (c->mType == 0x4011) {
                    while (true) {
                    }
                }
                if (c->mType == 0x4012) {
                    while (true) {
                    }
                }
                fn_3_1F6C8(c);
            }
        }
        range.Next();
    }
    if (mode == 1 || mode == 3) {
        gLocalPlayer = 0;
        gSubPlayer = 0;
    }
}

// One buffer per object-table slot (0x30 in the single-player module, 0x41 online).
static u8 sMotionBuffers[CAMERA_SLOTS][0x910];
static u8 sReflectBuffers[CAMERA_SLOTS][0x168];
static u8 sStateBuffers[CAMERA_SLOTS][0x20];

// Gives a creature its motion state buffers.
extern "C" void fn_3_29058(CCreature* c) {
    u8* buf = sMotionBuffers[gObjectTable.IndexOf(c)];
    c->mMotions.mOwner = c;
    c->mMotions.mCurrent = 0;
    *(u8**)&c->mMotions.unk8[0] = buf;
    *(u8**)&c->mMotions.unk8[4] = buf + 0x488;
}

extern "C" void fn_3_290B8(CCreature* c) {
    if (c->mMotions.mCurrent) {
        c->mMotions.mCurrent->Exit(c->mMotions.mOwner);
    }
    c->mMotions.mCurrent = 0;
}

// Gives a creature its reflect set.
extern "C" void fn_3_29108(CCreature* c) {
    int i = gObjectTable.IndexOf(c);
    c->m3AC = new (sReflectBuffers[i], 0x168) ReflectSet(c);
}

// Destroys a creature's reflect slots (the member's destructor tests its
// own address, m3AC + 4, as the original does).
extern "C" void fn_3_29200(CCreature* c) {
    ReflectSet* set = (ReflectSet*)c->m3AC;
    if (set) {
        set->mSlots.~ReflectSlots();
    }
}

// Gives a player its action state buffers.
extern "C" void fn_3_29248(CControllablePlayer* p) {
    u8* buf = sStateBuffers[gObjectTable.IndexOf(p)];
    p->mStates.mOwner = p;
    p->mStates.mState = 0;
    p->mStates.mBufA = buf;
    *(u8**)p->mStates.mBufB0 = buf + 0x10;
}

extern "C" void fn_3_292A8(CControllablePlayer* p) {
    if (p->mStates.mState) {
        p->mStates.mState->Exit(p->mStates.mOwner);
    }
    p->mStates.mState = 0;
}

extern "C" {
void fn_8002FF78();                     // begins text drawing (main.dol)
void fn_8002FFD4();                     // (main.dol)
void fn_8002F36C();                     // begins box drawing (main.dol)
void fn_8002F674(int x, int y, int a, u16 w, int h, int r, const TextColor* color); // a box (main.dol)
int fn_8002D72C(const char* text);      // a text's width (main.dol)
void fn_80039B68(void* pos);            // projects a point to the screen (main.dol)
void fn_8002DF28(s16 x, s16 y, int color, const char* format, ...);
void GXSetChanMatColor(u32 chan, TextColor color);
u8 fn_3_55D5C(void* settings);          // whether icons are on (placeholder)
void fn_3_59D98(int x, int y, CCreature* player, int alpha, int a); // a player's icon (placeholder)
extern s16 lbl_804D7CDC;                // the font size << 4
extern s16 lbl_804D7CE6;
extern TextColor lbl_804D5C88;          // white
extern TextColor lbl_804D5CA0;          // cyan
extern int lbl_804D6DA4;                // (placeholder)
}
u8 IsDrawn(CCreature* creature);

struct ScreenPos {
    f32 x, y, z;
};

static TextColor sNameBack = {0, 0, 0x40, 0xFF};

// Draws the names over the creatures.
#pragma push
#pragma opt_propagation off
void DrawNames() {
    static TextColor sHighlight = lbl_804D5CA0;
    fn_8002FF78();
    lbl_804D7CDC = 20 << 4;
    lbl_804D7CE6 = 2;
    u8 icons = 0;
    u8* list = (u8*)((CControllablePlayer*)gLocalPlayer)->GetData() + 0x820;
    if (list && fn_3_55D5C(list)) {
        icons = 1;
    }
    ObjectRange range = ObjectRange(&gCamera);
    while (range.mCur < range.mEnd) {
        CCreature* c = *range.mCur;
        if (IsDrawn(c)) {
            const u8 alpha = c->m36C;
            if (alpha) {
                Vec3 p = c->mModel->Position();
                ScreenPos pos = {0.0f, 0.0f, 0.0f};
                pos.x = p.x;
                pos.y = p.y;
                pos.z = p.z;
                fn_80039B68(&pos);
                const char* name = c->GetName();
                int width = fn_8002D72C(name);
                f32 half = 8.0f + 0.5f * width;
                if (pos.z >= 0.0f) {
                    pos.x = 640.0f - pos.x;
                    pos.y = 480.0f - pos.y;
                }
                pos.x -= 320.0f;
                pos.y -= 240.0f;
                f32 x = pos.x;
                if (x != 0.0f) {
                    f32 limit = 304.0f - half;
                    if (x < -limit) {
                        pos.x = -limit;
                    } else if (x > limit) {
                        pos.x = limit;
                    }
                    pos.y = pos.y * (pos.x / x);
                }
                f32 y = pos.y;
                if (y != 0.0f) {
                    f32 limit = 182.0f;
                    if (y < -limit) {
                        pos.y = -limit;
                    } else if (y > limit) {
                        pos.y = limit;
                    }
                    pos.x = pos.x * (pos.y / y);
                }
                pos.x += 320.0f;
                pos.y += 240.0f;
                sNameBack.a = 0.5019608f * alpha;
                fn_8002F36C();
                int halfWidth = width / 2;
                fn_8002F674(pos.x - halfWidth, pos.y - 10.0f, 0, width, 20, 8, &sNameBack);
                fn_8002FFD4();
                TextColor color = lbl_804D5C88;
                CCreature* remote = c->mType == 0x4013 ? c : 0;
                if (remote && !((s8*)remote)[0x411] && ((s8*)remote)[0x412]) {
                    color.r = sHighlight.r;
                    color.g = sHighlight.g;
                    color.b = sHighlight.b;
                    color.a = sHighlight.a;
                }
                color.a = alpha;
                GXSetChanMatColor(4, color);
                fn_8002DF28(pos.x - halfWidth, pos.y - 10.0f, 0, name);
                if (remote && icons) {
                    // Two tests of the same flag, as the original has them (the
                    // first branch is always taken when 0x413 is set).
                    if ((((s8*)remote)[0x413] && lbl_804D6DA4 == 0) || lbl_804D6DA4 != 0) {
                        fn_3_59D98(pos.x - halfWidth - 10.0f, pos.y - 32.0, remote, (f32)(alpha * 0.7), 0);
                    }
                }
            }
        }
        range.Next();
    }
}
#pragma pop

extern "C" {
void fn_3_1F720(CCreature* c, int a, int b, int c2, f32 d, f32 e, int f); // the status (CCreature.cpp)
void fn_3_243A8(CCreature* c);           // (CCreature.cpp)
void fn_3_24880(CCreature* c);           // (CCreature.cpp)
void fn_3_245F0(CCreature* c, u8 a);     // (CCreature.cpp)
void fn_3_1FCA8(CCreature* c, int a);    // (CCreature.cpp)
void fn_3_214B8(CCreature* c, int a);    // (CCreature.cpp)
void fn_3_213D4(CCreature* c, int a, int b); // (CCreature.cpp)
extern int lbl_804D6D48;                 // the game mode (main.dol)
extern int lbl_804D6DD8;                 // (main.dol)
extern int lbl_8017C838[4];              // parts (main.dol)
}
u8 ApplyTransform(CCreature* c, u8 kind, u16 a); // (placeholder)

class StateCCPNormal : public ActionStateCCP {
public:
    virtual void Update(CControllablePlayer* owner);
    virtual void Enter(CControllablePlayer* owner);
    virtual void Exit(CControllablePlayer* owner);
    virtual int GetId();
};

static inline int PartOf(int i) {
    if (i >= 4) {
        while (true) {
        }
    }
    return lbl_8017C838[i];
}

// Creates the local player from the host's message.
extern "C" void fn_3_29804(const u8* msg) {
    CMyPlayer* p = (CMyPlayer*)CreateMyPlayer(*(const u16*)msg, *(const u16*)(msg + 0x10), (int)(msg + 4),
                                              (int)(msg + 0xC), *(const int*)(msg + 0x14), *(const s16*)(msg + 0x24),
                                              *(const s16*)(msg + 0x26), msg[0x28], *(const int*)(msg + 0x2C),
                                              (int)(msg + 0x34));
    if (!p) {
        while (true) {
        }
    }
    fn_3_1F720(p, msg[0x18], ((const s8*)msg)[0x19], ((const s8*)msg)[0x1A], *(const f32*)(msg + 0x1C), *(const f32*)(msg + 0x20), 0);
    p->mBuffs = *(const u32*)(msg + 0x30);
    *(int*)((u8*)p + 0x77C) = *(const int*)(msg + 0x84);
    *(s16*)((u8*)p + 0x780) = *(const s16*)(msg + 0x88);
    p->mAnimOverride = msg[0x18];
    if (((const s8*)msg)[0x19] != -1) {
        p->SetExpression(((const s8*)msg)[0x19], -1);
    }
    if (((const s8*)msg)[0x1A]) {
        p->Knockback(((const s8*)msg)[0x1A], -1, *(const f32*)(msg + 0x1C), *(const f32*)(msg + 0x20));
    }
    if (((const s8*)msg)[0x7F]) {
        fn_3_243A8(p);
    }
    p->SetRank(msg[0x90]);
    *p->GetCharge() = *(const int*)(msg + 0x94);
    fn_3_245F0(p, msg[0x80]);
    p->mCondition.SetMask(*(const int*)(msg + 0x68));
    fn_3_1FCA8(p, 0);
    p->mCondition.SetLetters((const u16*)(msg + 0x6C), (const s8*)(msg + 0x7C));
    p->mActive49 = msg[0x8E];
    *((u8*)p + 0x782) = msg[0x8F];
    if (lbl_804D6D48 == 11) {
        int disguise = lbl_804D6DD8;
        if (disguise != 0xFF) {
            if ((u8)disguise >= 15) {
                while (true) {
                }
            }
            fn_3_214B8(p, disguise == 14 ? 0x1F3 : disguise + 1);
            if ((u8)disguise >= 15) {
                while (true) {
                }
            }
            bool parts = false;
            if (disguise >= 0 && disguise <= 13) {
                parts = true;
            }
            if (parts) {
                for (u32 i = 0; i < 4; i++) {
                    p->SetPart(i, PartOf(i));
                }
            }
        }
    } else if (!ApplyTransform(p, msg[0x8C], *(const u16*)(msg + 0x8A))) {
        for (u32 i = 0; i < 4; i++) {
            p->SetPart(i, msg[0x62 + i]);
        }
    }
    p->mModel->SetScale(1.0f);
    p->unk48 |= 2;
    if (((const s8*)msg)[0x8D]) {
        fn_3_213D4(p, 1, 0);
    }
    if (p->mHp > 0) {
        ChangeState(p, new (p) StateCCPNormal);
    } else {
        p->VA8();
    }
}

int* CMyPlayer::GetCharge() {
    return (int*)((u8*)this + 0x79C);
}

// Creates the sub player.
extern "C" void fn_3_29B20(const u8* msg) {
    CControllablePlayer* p = (CControllablePlayer*)CreateSubPlayer(
        *(const u16*)msg, *(const u16*)(msg + 0x10), (int)(msg + 4), (int)(msg + 0xC), *(const int*)(msg + 0x14),
        *(const s16*)(msg + 0x24), *(const s16*)(msg + 0x26), msg[0x28], (int)(msg + 0x29));
    if (!p) {
        while (true) {
        }
    }
    fn_3_1F720(p, msg[0x18], ((const s8*)msg)[0x19], ((const s8*)msg)[0x1A], *(const f32*)(msg + 0x1C), *(const f32*)(msg + 0x20), 12);
    p->mCondition.SetMask(*(const int*)(msg + 0x58));
    fn_3_1FCA8(p, 0);
    ChangeState(p, new (p) StateCCPNormal);
    p->mActive49 = msg[0x5C];
}

// Reads flags from a byte, one after another (7 at most).
struct FlagReader {
    bool Next() {
        if ((u32)mPos >= 7) {
            while (true) {
            }
        }
        int pos = mPos++;
        bool r = true;
        if (!((1 << (pos % 8)) & mBits[pos / 8])) {
            r = false;
        }
        return r;
    }

    s8 mBits[1];
    s8 mPos;
};

// Creates a remote player from the host's message.
extern "C" void fn_3_29C0C(const u8* msg) {
    // The original tests the result but goes on either way (its hang is unreachable).
    FindCreature(*(const u16*)msg);
    FlagReader flags;
    flags.mBits[0] = 0;
    flags.mPos = 0;
    flags.mBits[0] = 0;
    flags.mPos = 0;
    flags.mBits[0] = msg[0x57];
    bool f1;
    bool f0 = flags.Next();
    f1 = flags.Next();
    bool hold = flags.Next();
    bool f3 = flags.Next();
    bool f4 = flags.Next();
    bool f5 = flags.Next();
    bool active = flags.Next();
    CPlayer* p = (CPlayer*)CreateNetPlayer(*(const u16*)msg, *(const u16*)(msg + 0x10), (int)(msg + 4),
                                           (int)(msg + 0xC), *(const int*)(msg + 0x14), *(const s16*)(msg + 0x26),
                                           *(const s16*)(msg + 0x28), msg[0x2A], *(const int*)(msg + 0x2C),
                                           (int)(msg + 0x30), f0, f1, (int)(msg + 0x3E));
    if (!p) {
        while (true) {
        }
    }
    p->unk48 = msg[0x56];
    fn_3_1F720(p, msg[0x18], ((const s8*)msg)[0x19], ((const s8*)msg)[0x1A], *(const f32*)(msg + 0x1C), *(const f32*)(msg + 0x20), msg[0x24]);
    if (hold) {
        p->VFC((const f32*)(msg + 0xC));
    }
    if (f3) {
        fn_3_243A8(p);
    }
    if (f4) {
        fn_3_24880(p);
    }
    p->SetRank(msg[0x55]);
    fn_3_245F0(p, msg[0x50]);
    p->mCondition.SetMask(*(const int*)(msg + 0x4C));
    fn_3_1FCA8(p, 0);
    *p->GetCharge() = *(const int*)(msg + 0x44);
    if (!ApplyTransform(p, msg[0x54], *(const u16*)(msg + 0x52))) {
        for (u32 i = 0; i < 4; i++) {
            p->SetPart(i, msg[0x48 + i]);
        }
    }
    p->mModel->SetScale(1.0f);
    p->mActive49 = active;
    if (f5) {
        fn_3_213D4(p, 1, 0);
    }
    if (p->unk48 & 1) {
        p->mFlags36D |= 1;
    }
}

// A remote player's weapon charge (CNetPlayer's override, defined here).
int* CNetPlayer::GetCharge() {
    return &m414;
}

// Creates a monster from the host's message.
extern "C" void fn_3_2A088(const u8* msg) {
    CCreature* m = CreateMonster(*(const u16*)msg, *(const u16*)(msg + 0x14), (int)(msg + 4), (int)(msg + 0xC),
                                 *(const int*)(msg + 0x18), *(const s16*)(msg + 0x2A), *(const f32*)(msg + 0x10));
    if (!m) {
        while (true) {
        }
    }
    fn_3_1F720(m, msg[0x1C], ((const s8*)msg)[0x1D], ((const s8*)msg)[0x1E], *(const f32*)(msg + 0x20), *(const f32*)(msg + 0x24), msg[0x28]);
    if (((const s8*)msg)[0x30]) {
        fn_3_243A8(m);
    }
    if (((const s8*)msg)[0x31]) {
        fn_3_24880(m);
    }
    fn_3_245F0(m, msg[0x32]);
    m->mCondition.SetMask(*(const int*)(msg + 0x2C));
    fn_3_1FCA8(m, 0);
    ApplyTransform(m, msg[0x36], *(const u16*)(msg + 0x34));
    m->mActive49 = msg[0x37];
}

// Creates a citizen from the host's message.
extern "C" void fn_3_2A16C(const u8* msg) {
    CCreature* c = CreateCitizen(*(const u16*)msg, *(const u16*)(msg + 0x14), (int)(msg + 4), (int)(msg + 0xC),
                                 *(const int*)(msg + 0x18), *(const s16*)(msg + 0x2A), *(const f32*)(msg + 0x10));
    if (!c) {
        while (true) {
        }
    }
    fn_3_1F720(c, msg[0x1C], ((const s8*)msg)[0x1D], ((const s8*)msg)[0x1E], *(const f32*)(msg + 0x20), *(const f32*)(msg + 0x24), msg[0x28]);
    c->m3E = *(const u16*)(msg + 0x2C);
    if (((const s8*)msg)[0x37]) {
        fn_3_213D4(c, 1, 0);
    }
    c->mCondition.SetMask(*(const int*)(msg + 0x30));
    ApplyTransform(c, msg[0x36], *(const u16*)(msg + 0x34));
    c->mActive49 = msg[0x38];
}

CCreature* ToCreature(void* object); // (CCreature.cpp)
CControllablePlayer* ControllerOf(CCreature* creature); // (CPlayer.cpp)

// Creates a thought being from the host's message.
extern "C" void fn_3_2A234(const u8* msg) {
    CCreature* t = CreateThoughtBeing(*(const u16*)msg, *(const u16*)(msg + 0x10), (int)(msg + 4), (int)(msg + 0xC),
                                      *(const int*)(msg + 0x14));
    if (!t) {
        while (true) {
        }
    }
    fn_3_1F720(t, msg[0x18], ((const s8*)msg)[0x19], ((const s8*)msg)[0x1A], *(const f32*)(msg + 0x1C), *(const f32*)(msg + 0x20), msg[0x24]);
}

// Creates an abio from the host's message.
extern "C" void fn_3_2A2A4(const u8* msg) {
    CCreature* a = CreateAbio(*(const u16*)msg, *(const u16*)(msg + 0x10), (int)(msg + 4), (int)(msg + 0xC),
                              *(const int*)(msg + 0x14), *(const u16*)(msg + 0x28));
    if (!a) {
        while (true) {
        }
    }
    fn_3_1F720(a, msg[0x18], ((const s8*)msg)[0x19], ((const s8*)msg)[0x1A], *(const f32*)(msg + 0x1C), *(const f32*)(msg + 0x20), msg[0x24]);
    a->m3E = *(const u16*)(msg + 0x26);
}

// Links pairs of creatures, up to an 0xFFFF.
extern "C" void fn_3_2A328(mpsStream* stream) {
    while (true) {
        u16 a;
        stream->ReadU16(&a);
        if (a == 0xFFFF) {
            break;
        }
        u16 b;
        stream->ReadU16(&b);
        CCreature* first = FindCreature(a);
        CCreature* second = FindCreature(b);
        if (first && second) {
            first->VC8(second, 0);
        }
    }
}

// Players and the monsters binding them, each list ending in 0xFFFF.
extern "C" void fn_3_2A3C4(mpsStream* stream) {
    while (true) {
        u16 id;
        stream->ReadU16(&id);
        if (id == 0xFFFF) {
            break;
        }
        CCreature* c = FindCreature(id);
        if (!c) {
            while (true) {
            }
        }
        CControllablePlayer* player = ControllerOf(c);
        while (true) {
            u16 other;
            stream->ReadU16(&other);
            if (other == 0xFFFF) {
                break;
            }
            CCreature* m = FindCreature(other);
            if (!m) {
                while (true) {
                }
            }
            CCreature* binder = ToCreature(m);
            player->VF0(binder);
        }
    }
}

// Players and the monsters binding them from afar.
extern "C" void fn_3_2A470(mpsStream* stream) {
    while (true) {
        u16 id;
        stream->ReadU16(&id);
        if (id == 0xFFFF) {
            break;
        }
        CCreature* c = FindCreature(id);
        if (!c) {
            while (true) {
            }
        }
        CControllablePlayer* player = ControllerOf(c);
        while (true) {
            u16 other;
            stream->ReadU16(&other);
            if (other == 0xFFFF) {
                break;
            }
            CCreature* m = FindCreature(other);
            if (!m) {
                while (true) {
                }
            }
            CCreature* binder = ToCreature(m);
            player->VE8(binder);
        }
    }
}

// Monsters marked by the host.
extern "C" void fn_3_2A51C(mpsStream* stream) {
    while (true) {
        u16 id;
        stream->ReadU16(&id);
        if (id == 0xFFFF) {
            break;
        }
        CCreature* m = FindCreature(id);
        if (!m) {
            while (true) {
            }
        }
        ((CMonster*)ToCreature(m))->m3CC = 1;
    }
}
