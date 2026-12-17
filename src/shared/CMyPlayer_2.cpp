// CMyPlayer: the local player (client). Placeholder names.
// NONMATCHING: all 197 functions written (.text 92%); about 111 match.
// The .data and .bss layout is partly modeled: the item ring classes'
// methods sit in the next split (CNetPlayer.cpp), and the shared menu
// item vtables differ. The ring menu constructor calls are the furthest
// off (the arguments' temporaries are scheduled differently).
// Dead ends (2026-12-16):
// - TmiSpiral::GetColor: the original copies the returned colour as one word;
//   ours copies bytes. A word-copy copy constructor on Color (common.h) takes
//   it to 99.6 but costs 19 functions elsewhere and client.rel's SHA-1.
// - TmiSpiral::GetLabel: the lwz is scheduled before the stw; inline, const
//   and local forms make no change.
// - IsActing: the original keeps 0xE2 in r0 and runs GetTechnique's range
//   check unfolded. Only a const int& parameter reproduces it, and that adds a
//   rodata constant.
// - CMyPlayer::CMyPlayer: an extra extsh on the s16 passed as int, and the
//   sUnkRelPrefixData+0x24 address is not folded into the lbz.
// - fn_3_30F00: ItemListFree's result is narrowed to u8 before the call
//   (clrlwi in the argument registers); an inline u8 helper does not help.
// - fn_3_2C22C (alone): from/to registers swap; declaration orders tried.
#ifdef MODULE_ALONE
#include "alone/CMyPlayer_2.h"
#endif
// The head of the file's constants (see HostRodata.h): the header blocks and
// a size table this file never reads (the modules differ in a few words).
static const u32 sRodataMask[2] = {0xEBEBEBE6, 0x10101010};
static const u32 sRodataHead[2] = {0, 0};
static const u32 sRodataHead6[2] = {6, 0};
#ifdef MODULE_ALONE
static const u32 sSizeTable[510] = {
    0x1EC, 0x1EC, 0x1EC, 0x34, 0x1, 0x20, 0x1, 0x1EC,
    0x1, 0x1, 0x1, 0x1, 0x1, 0x2, 0xC, 0xC,
    0x2, 0x4, 0x4, 0x2, 0x2, 0x6, 0x18, 0x80,
    0x84, 0x4, 0x4, 0x2, 0xC, 0x2, 0x4, 0x8,
    0x4C, 0x4, 0x6, 0x80, 0x1C, 0x1C, 0x4, 0x4,
    0x8, 0x8, 0x4, 0xC, 0x2, 0x4, 0x2, 0x2,
    0x2, 0x8, 0x8, 0x8, 0x4, 0x4, 0x2, 0x2,
    0x10, 0x1EC, 0x10, 0x1EC, 0xC, 0x2, 0x4, 0x2E,
    0x2, 0x2E, 0x2, 0xC, 0x2, 0x4, 0x2, 0x4,
    0x8, 0x10, 0x8, 0xC, 0x2, 0x2, 0x4, 0x4,
    0x2, 0x2, 0x2, 0x4, 0x8, 0x8, 0x4, 0x8,
    0x4, 0x4, 0x4, 0x4, 0x4, 0x4, 0x4, 0x4,
    0x82, 0x4, 0x4, 0x20, 0x4, 0x1, 0x6, 0x4,
    0x1, 0x1, 0x1EC, 0x1070108, 0x109010A, 0x112012F, 0x1300140, 0xFFFF0000,
    0x1070108, 0x109010A, 0x12F0130, 0x140FFFF, 0x6000, 0x6000, 0xC000, 0x4000,
    0x10000, 0x4000, 0x14000, 0xC000, 0x1EC, 0x1EC, 0x1EC, 0x1,
    0x18, 0x10, 0x198, 0x4, 0x1, 0x4, 0x1, 0x4,
    0x1, 0xC, 0x1EC, 0x1EC, 0x1, 0x98, 0x60, 0x58,
    0x38, 0x3C, 0x28, 0x2C, 0x1EC, 0x1EC, 0x1EC, 0x1EC,
    0x2, 0x10, 0x1EC, 0x10, 0x1EC, 0x18, 0xC, 0x10,
    0x10, 0x10, 0x10, 0x1EC, 0x4, 0x4, 0x4, 0x4,
    0x4, 0x4, 0x8, 0x4, 0x4, 0xC, 0x8, 0x8,
    0xC, 0xC, 0x8, 0x2, 0x10, 0x20, 0x4, 0xA0,
    0xA0, 0xA0, 0xA4, 0xA0, 0x2, 0x2, 0x2, 0x2,
    0x4, 0xA0, 0x2, 0x2, 0x6, 0x28, 0x2, 0x4,
    0x4, 0x10, 0x24, 0x24, 0x28, 0x4, 0x1EC, 0x1EC,
    0x1EC, 0x6, 0x4, 0x2, 0x2, 0x4, 0x6, 0x4,
    0x6, 0x4, 0x2, 0xA, 0x8, 0x4, 0x4, 0x2,
    0x4, 0x4, 0x4, 0x4, 0x4, 0x4, 0x4, 0x24,
    0xC, 0xC8, 0x1EC, 0x68, 0x6, 0xA, 0x4, 0x4,
    0x4, 0x6, 0x2, 0x8, 0x4, 0x2, 0x4, 0x2,
    0x18, 0x14, 0x18, 0x8, 0x10, 0x10, 0x10, 0x2,
    0x2, 0x14, 0x4, 0x4, 0xC, 0x4, 0x28, 0x2,
    0x2, 0x8, 0x4, 0x10, 0x4, 0x4, 0x4, 0x2,
    0x4, 0x2E, 0x2E, 0x2, 0x10, 0x4, 0x34, 0x24,
    0x1EC, 0x4, 0x2, 0x4, 0x8, 0x4, 0x18, 0x2,
    0x8, 0x4, 0x20, 0x1C, 0x2, 0x10, 0x8, 0x24,
    0x6, 0x6, 0x6, 0x4, 0x4, 0x4, 0x2, 0x4,
    0x50, 0x2, 0x4, 0x1EC, 0x1EC, 0x2, 0x88, 0x6,
    0x2, 0x60, 0x2, 0x38, 0xD4, 0x14, 0xC4, 0x2,
    0xC4, 0x6, 0x4, 0x4, 0x2, 0x2, 0x2, 0x4,
    0x8, 0x6, 0x2, 0x8, 0xC, 0x4, 0x1EC, 0x1EC,
    0x1EC, 0x6, 0x2, 0x4, 0x4, 0x1EC, 0x2, 0xFE,
    0x4, 0x6, 0x2, 0x2, 0x2, 0x18, 0x18, 0xC,
    0x10, 0xC, 0x10, 0xC, 0x10, 0xC, 0x8, 0x4,
    0x40, 0x6, 0x2, 0x4, 0x4, 0x4, 0x4, 0x4,
    0x2, 0x4, 0x2, 0x4, 0x1E, 0x4, 0x8, 0x4,
    0x4, 0x2, 0x2, 0x4, 0x2, 0x4, 0x4, 0x1EC,
    0x2, 0x2, 0x2, 0x8, 0x6, 0x6, 0x1EC, 0x6,
    0x10, 0x18, 0x1, 0x8, 0xA, 0x2, 0x4, 0x8,
    0x4, 0xC, 0x2, 0x4, 0x1, 0x1, 0x2, 0x1,
    0x4, 0x1C, 0x14, 0x14, 0xC, 0x8, 0xC, 0x8,
    0xC, 0x8, 0xC, 0x4, 0x20, 0x8, 0xC, 0x4,
    0x8, 0x4, 0x1, 0x1, 0x1, 0x8, 0x4, 0x10,
    0x2, 0x4, 0x8, 0x4, 0x1EC, 0x4, 0x4, 0x4,
    0x4, 0x4, 0x4, 0x8, 0x10, 0x10, 0x10, 0x10,
    0xC, 0xC, 0x1, 0x1, 0x1, 0x1, 0x1, 0x1,
    0x1, 0x8, 0x8, 0x1C, 0x18, 0xC, 0x8, 0x1,
    0x1, 0x1, 0x1, 0x1, 0x1, 0x1, 0x2C, 0x1,
    0x1, 0x2C, 0x1, 0x1, 0x2C, 0x28, 0x2C, 0x28,
    0x24, 0x8, 0x8, 0x8, 0x1, 0x8, 0x8, 0x4,
    0x1, 0x4, 0x1, 0x1, 0x8, 0x4, 0x8, 0x2,
    0x1, 0x8, 0x4, 0x4, 0x1, 0x10, 0x1, 0x4,
    0x1, 0x8, 0x1, 0x1EC, 0x259FFFF, 0x259FFFF,
};
#else
static const u32 sSizeTable[510] = {
    0x1EC, 0x1EC, 0x1EC, 0x34, 0x1, 0x20, 0x1, 0x1EC,
    0x1, 0x1, 0x1, 0x1, 0x1, 0x2, 0xC, 0xC,
    0x2, 0x4, 0x4, 0x2, 0x2, 0x6, 0x18, 0x80,
    0x84, 0x4, 0x4, 0x2, 0xC, 0x2, 0x4, 0x8,
    0x4C, 0x4, 0x6, 0x80, 0x1C, 0x1C, 0x4, 0x4,
    0x8, 0x8, 0x4, 0xC, 0x2, 0x4, 0x2, 0x2,
    0x2, 0x8, 0x8, 0x8, 0x4, 0x4, 0x2, 0x2,
    0x10, 0x1EC, 0x10, 0x1EC, 0xC, 0x2, 0x4, 0x2E,
    0x2, 0x2E, 0x2, 0xC, 0x2, 0x4, 0x2, 0x4,
    0x8, 0x10, 0x8, 0xC, 0x2, 0x2, 0x4, 0x4,
    0x2, 0x2, 0x2, 0x4, 0x8, 0x8, 0x4, 0x8,
    0x4, 0x4, 0x4, 0x4, 0x4, 0x4, 0x4, 0x4,
    0x82, 0x4, 0x4, 0x20, 0x4, 0x1, 0x6, 0x4,
    0x1, 0x1, 0x1EC, 0x1070108, 0x109010A, 0x112012F, 0x1300140, 0xFFFF0000,
    0x1070108, 0x109010A, 0x12F0130, 0x140FFFF, 0x6000, 0x6000, 0xC000, 0x4000,
    0x10000, 0x4000, 0x14000, 0xC000, 0x1EC, 0x1EC, 0x1EC, 0x1,
    0x18, 0x10, 0x198, 0x4, 0x1, 0x4, 0x1, 0x4,
    0x1, 0xC, 0x1EC, 0x1EC, 0x1, 0x98, 0x60, 0x58,
    0x38, 0x3C, 0x28, 0x2C, 0x1EC, 0x1EC, 0x1EC, 0x1EC,
    0x2, 0x10, 0x1EC, 0x10, 0x1EC, 0x18, 0xC, 0x10,
    0x10, 0x10, 0x10, 0x1EC, 0x4, 0x4, 0x4, 0x4,
    0x4, 0x4, 0x8, 0x4, 0x4, 0xC, 0x8, 0x8,
    0xC, 0xC, 0x8, 0x2, 0x10, 0x20, 0x4, 0xA0,
    0xA0, 0xA0, 0xA4, 0xA0, 0x2, 0x2, 0x2, 0x2,
    0x4, 0xA0, 0x2, 0x2, 0x6, 0x28, 0x2, 0x4,
    0x4, 0x10, 0x24, 0x24, 0x28, 0x4, 0x1EC, 0x1EC,
    0x1EC, 0x6, 0x4, 0x2, 0x2, 0x4, 0x6, 0x4,
    0x6, 0x4, 0x2, 0xA, 0x8, 0x4, 0x4, 0x2,
    0x4, 0x4, 0x4, 0x4, 0x4, 0x4, 0x4, 0x24,
    0xC, 0x10C, 0x1EC, 0x8C, 0x6, 0xA, 0x4, 0x4,
    0x4, 0x6, 0x2, 0x8, 0x4, 0x2, 0x4, 0x2,
    0x18, 0x14, 0x18, 0x8, 0x10, 0x10, 0x10, 0x2,
    0x2, 0x14, 0x4, 0x4, 0xC, 0x4, 0x28, 0x2,
    0x2, 0x8, 0x4, 0x10, 0x4, 0x4, 0x4, 0x2,
    0x4, 0x2E, 0x2E, 0x2, 0x10, 0x4, 0x34, 0x24,
    0x1EC, 0x4, 0x2, 0x4, 0x8, 0x4, 0x18, 0x2,
    0x8, 0x4, 0x20, 0x1C, 0x2, 0x10, 0x8, 0x24,
    0x6, 0x6, 0x6, 0x4, 0x4, 0x4, 0x2, 0x4,
    0x50, 0x2, 0x4, 0x1EC, 0x1EC, 0x2, 0x88, 0x6,
    0x2, 0x60, 0x2, 0x38, 0xD4, 0x14, 0xC4, 0x2,
    0xC4, 0x6, 0x4, 0x4, 0x2, 0x2, 0x2, 0x4,
    0x8, 0x6, 0x2, 0x8, 0xC, 0x4, 0x1EC, 0x1EC,
    0x1EC, 0x6, 0x2, 0x4, 0x4, 0x1EC, 0x2, 0xFE,
    0x4, 0x6, 0x2, 0x2, 0x2, 0x18, 0x18, 0xC,
    0x10, 0xC, 0x10, 0xC, 0x10, 0xC, 0x8, 0x4,
    0x40, 0x6, 0x2, 0x4, 0x4, 0x4, 0x4, 0x4,
    0x2, 0x4, 0x2, 0x4, 0x1E, 0x4, 0x8, 0x4,
    0x4, 0x2, 0x2, 0x4, 0x2, 0x4, 0x4, 0x1EC,
    0x2, 0x2, 0x2, 0x8, 0x6, 0x6, 0x1EC, 0x6,
    0x10, 0x18, 0x1, 0x8, 0xA, 0x2, 0x4, 0x8,
    0x4, 0xC, 0x2, 0x4, 0x1, 0x1, 0x2, 0x1,
    0x4, 0x1C, 0x14, 0x14, 0xC, 0x8, 0xC, 0x8,
    0xC, 0x8, 0xC, 0x4, 0x20, 0x8, 0xC, 0x4,
    0x8, 0x4, 0x1, 0x1, 0x1, 0x8, 0x4, 0x10,
    0x2, 0x4, 0x8, 0x4, 0x1EC, 0x4, 0x4, 0x4,
    0x4, 0x4, 0x4, 0x8, 0x10, 0x10, 0x10, 0x10,
    0xC, 0xC, 0x1, 0x1, 0x1, 0x1, 0x1, 0x1,
    0x1, 0x8, 0x8, 0x1C, 0x18, 0xC, 0x8, 0x1,
    0x1, 0x1, 0x1, 0x1, 0x1, 0x1, 0x50, 0x1,
    0x1, 0x50, 0x1, 0x1, 0x50, 0x4C, 0x50, 0x4C,
    0x24, 0x8, 0x8, 0x8, 0x1, 0x8, 0x8, 0x4,
    0x1, 0x4, 0x1, 0x1, 0x8, 0x4, 0x8, 0x2,
    0x1, 0x8, 0x4, 0x4, 0x1, 0x10, 0x1, 0x4,
    0x1, 0x8, 0x1, 0x1EC, 0x259FFFF, 0x259FFFF,
};
#endif
#include "game/StateCCP.h"
#include "game/Item.h"
#include "game/common.h"
#include "game/RelMenu.h"
#include "game/RelFrame.h"
#include "game/NetMsg.h"
#include "game/Camera.h"
#include "game/StateCC.h"
#include "game/RelMenuItemRing.h"
#include "game/main/mpsStream.h"
#include "game/MenuBackpack.h"
#include "game/MenuTechnique.h"
extern "C" {
char* strcpy(char* dst, const char* src);
char* strncpy(char* dst, const char* src, u32 n);
double log10(double x);
}

extern "C" {
struct LocalPlayers;
LocalPlayers* fn_3_37ADC(int a);                                  // the local player list (unk_037A84)
void fn_3_37C1C(LocalPlayers* list, CControllablePlayer* player); // adds a player
void fn_3_37C44(LocalPlayers* list, CControllablePlayer* player); // removes a player
void* fn_80015538(int player);                                    // a player's menu stack (main.dol)
void fn_80015854(void* stack);                                    // closes its menus (main.dol)
const char* fn_80006B54();                                        // the player's name (main.dol)
void fn_3_9E374(void* object);                                    // (placeholder)
void fn_3_30244(CMyPlayer* player);
int fn_3_2BE9C(int id);
int fn_3_2BEF4(int id);
int fn_3_2BF4C(int id);
int fn_3_2BFA4(int id);
int fn_3_2BFFC(int id);
int fn_3_2C054(int id);
int fn_3_2C0A8(int id);
int fn_3_2C0FC(int id);
int fn_3_2C12C(CMyPlayer* player, int (*stat)(int id));
}

// File statics common to many units; sUnkC is a pad channel here.
static u32 sRed = 0xA40025FF;
static u32 sYellow = 0xFFD63FFF;
static u32 sGreen = 0x67CC67FF;
static u8 sUnkC = 1;
static f64 sUnk10 = 3.0;
static f64 sUnk18 = 0.5;

// Three item slots (unk_05C09C).
struct SlotArray3 {
    void Clear();
    void Set(int i, void* p);
    void* Get(int i);

    void* mSlots[3];
};

// The backpack (CBackpack.cpp).
class CBackpack : public CItem {
public:
    CBackpack(u16 netId, int id);

    /* 0x14 */ u8 unk14[0xC]; // mBagIndex and its item list (CBackpack.cpp): 0x20 bytes in all
};

// A pool of 0x504 bytes (placeholder).
struct Pool504 {
    Pool504() : mUsed(0) {}
    u8 mBuf[0x504];
    int mUsed;
};

static MenuPoint sCenter(320, 160);  // where item menus open
static MenuPoint sYesNoCenter(320, 160); // where yes/no rings open
static Pool504 sPool;
static u8 sPoolEnd[4];

static inline SlotArray3* SlotsOf(CMyPlayer* p) {
    return (SlotArray3*)p->mSlots;
}

CMyPlayer::CMyPlayer(int id, int a, int b, int c, int d, int e, s16 f, u8 level, int exp, int techs)
    : CControllablePlayer(id, 0x4011, a, b, c, d, e, f, (const u8*)techs) {
    m710 = 0;
    unk72C = 1;
    unk72D = 0;
    m764 = 0;
    m768 = 0;
    m788 = sPool.mBuf;
    m78C = sPoolEnd;
    SlotsOf(this)->Clear();
    m79C = 0;
    for (int i = 0; i < 3; i++) {
        m7A0[i] = 0;
    }
    mIdleTimer = 300;
    mExp = exp;
    *(int*)((u8*)this + 0x340) = mExp;
    mLevel = level;
    *((u8*)this + 0x346) = mLevel;
    ApplyStats();
    mDelayedMaxHp = GetMaxHp();
    mDelayedMaxPower = GetMaxPower();
    m7A6 = 0;
    mBindersDown = 0;
    SetInputMode(sUnkRelPrefixData[0x24]);
    fn_3_37C1C(fn_3_37ADC(0), this);
    mBag = (PlayerBag*)new CBackpack(0xFFFF, 0);
    if (!mBag) {
        while (true) {
        }
    }
    mMoney = 0;
    m6FB = 90;
    mLabel.SetText(GetName());
    *(int*)&mLabel = 20;
    fn_3_30244(this);
    mMenu = fn_80015538(0);
    mRemoteMenu = fn_80015538(2);
    mMenu724 = fn_80015538(3);
    mLevelUpTimer = 0;
    mLevelUp = 0;
    mBagObserver = 0;
    m77C = 0;
    m780 = 0;
    m782 = 0;
    m728 = 0;
    mTimeoutShown = 0;
    mTimeoutClosed = 0;
}

void CMyPlayer::V90() {
    fn_80015854(mMenu724);
    if (unk72D) {
        fn_3_9E374(&unk72C);
    }
    if (mBag) {
        delete (CItem*)mBag;
        mBag = 0;
    }
    fn_3_37C44(fn_3_37ADC(0), this);
    CControllablePlayer::V90();
}

#ifdef MODULE_ALONE
extern char lbl_8017CCD0[]; // the player's name (main.dol)
#endif

const char* CMyPlayer::GetName() {
#ifdef MODULE_ALONE
    return lbl_8017CCD0;
#else
    return fn_80006B54();
#endif
}

// An item's equipment stats, as laid out in gItemTable (placeholder names).
struct ItemStats {
    /* 0x00 */ u8 unk0[6];
    /* 0x06 */ s16 mAttack;  // weapons
    /* 0x08 */ s16 mDefense; // armour
    /* 0x0A */ s8 mForce;
    /* 0x0B */ s8 mAgility;
    /* 0x0C */ s8 mMind;
    /* 0x0D */ s8 mHit;      // to-hit bonus
    /* 0x0E */ s8 mEvade;
    /* 0x0F */ s8 mCritical; // critical-hit chance
    /* 0x10 */ u8 unk10[8];
};

static inline void CheckItem(int id) {
    if (id < 1 || id > 0x75) {
        while (true) {
        }
    }
}
// The table indexed by item ID (IDs start at 1).
#define STAT(id, f) (CheckItem(id), ((const ItemStats*)(gItemTable - 1))[(id)].f)

int CMyPlayer::GetHitBonus() {
    return fn_3_2C12C(this, fn_3_2BE9C);
}

extern "C" int fn_3_2BE9C(int id) {
    return STAT(id, mHit);
}

int CMyPlayer::GetEvadeBonus() {
    return fn_3_2C12C(this, fn_3_2BEF4);
}

extern "C" int fn_3_2BEF4(int id) {
    return STAT(id, mEvade);
}

int CMyPlayer::V24() {
    return fn_3_2C12C(this, fn_3_2BF4C);
}

extern "C" int fn_3_2BF4C(int id) {
    return STAT(id, mForce);
}

int CMyPlayer::V28() {
    return fn_3_2C12C(this, fn_3_2BFA4);
}

extern "C" int fn_3_2BFA4(int id) {
    return STAT(id, mAgility);
}

int CMyPlayer::V2C() {
    return fn_3_2C12C(this, fn_3_2BFFC);
}

extern "C" int fn_3_2BFFC(int id) {
    return STAT(id, mMind);
}

int CMyPlayer::V30() {
    return fn_3_2C12C(this, fn_3_2C054);
}

extern "C" int fn_3_2C054(int id) {
    return STAT(id, mAttack);
}

int CMyPlayer::V34() {
    return fn_3_2C12C(this, fn_3_2C0A8);
}

extern "C" int fn_3_2C0A8(int id) {
    return STAT(id, mDefense);
}

int CMyPlayer::V38() {
    return fn_3_2C12C(this, fn_3_2C0FC);
}

extern "C" int fn_3_2C0FC(int id) {
    return STAT(id, mCritical);
}

// Sums one stat over the equipped items.
extern "C" int fn_3_2C12C(CMyPlayer* player, int (*stat)(int id)) {
    int sum = 0;
    for (int i = 0; i < 3; i++) {
        Item* item = player->GetEquipped(i);
        if (item) {
            sum += stat(item->mId);
        }
    }
    return sum;
}

void CMyPlayer::V98(int a, int b) {
    CCreature::V98(a, b);
    if (GetInputMode() != 7) {
        if (mLevelUpTimer == 0) {
            mLevelFrom = a;
        }
        mLevelUpTimer = 50;
        mLevelTo = b;
    }
}

Item* CMyPlayer::GetEquipped(int slot) {
    return (Item*)SlotsOf(this)->Get(slot);
}

// MenuLevelUp_Strategy.cpp.
class MenuLevelUp : public Menu {
public:
    MenuLevelUp(MenuStack* stack);
    void SetLevel(u8 level);

    /* 0x10 */ u8 unk10[0x10];
    /* 0x20 */ u8 mFrom;
    /* 0x21 */ u8 unk21[0xBF];
};

// The level-up handler calls this through its own view of the player.
class CMenuOwner : public CCreature {
public:
    void UnlockMenus();
};

void CMenuOwner::UnlockMenus() {
    CMyPlayer* p = (CMyPlayer*)this;
    p->mLevelUp = 0;
    ((u8*)p->mMenu)[0x84] = 1;
}

extern "C" void fn_3_2C220(CMyPlayer* p) {
    p->mLevelUpTimer = 0;
}

#ifdef MODULE_ALONE
extern "C" {
extern int lbl_804D6DA4;                        // online (main.dol)
void fn_2_730B4(CCreature* c, u8 from, u8 to);  // shows a level-up (offline)
}
#endif

// Opens the level-up window once the delay runs out.
extern "C" void fn_3_2C22C(CMyPlayer* p) {
    if (p->mLevelUpTimer >= 1 && !p->unk48) {
        p->mLevelUpTimer--;
        if (p->mLevelUpTimer == 0) {
#ifdef MODULE_ALONE // (declared the other way round in alone)
            u8 to = p->mLevelTo;
            u8 from = p->mLevelFrom;
#else
            u8 from = p->mLevelFrom;
            u8 to = p->mLevelTo;
#endif
#ifdef MODULE_ALONE
            if (!lbl_804D6DA4) {
                if (p->mHp > 0 && to > from) {
                    fn_2_730B4(p, from, to);
                }
            } else
#endif
            if (p->mHp > 0) {
                if (!p->mLevelUp) {
                    if (to > from) {
                        ((u8*)p->mMenu)[0x84] = 0;
                        p->mLevelUp = new MenuLevelUp((MenuStack*)p->mMenu724);
                        if (!p->mLevelUp) {
                            while (true) {
                            }
                        }
                        p->mLevelUp->mFrom = from;
                        p->mLevelUp->SetLevel(to);
                    }
                } else {
                    p->mLevelUp->SetLevel(to);
                }
            }
        }
    }
}

// A flag and a value (unk_00C2A0).
struct FlagAndValue {
    u8 IsSet();
    void SetChecked(u16 value);
    u16 Get();
    void Set(u16 value);

    /* 0x0 */ s8 mFlag;
    /* 0x2 */ u16 mValue;
};

extern "C" {
extern s8 lbl_3_bss_5B78D;           // (placeholder)
u8 fn_3_87740(CCreature* creature);  // (placeholder)
}

// Moves the shown charge toward the real one.
extern "C" void fn_3_2C308(CMyPlayer* p) {
    if (lbl_3_bss_5B78D) {
        u16 target = 0;
        if (fn_3_87740(p)) {
            target = 100;
        } else if (p->V88()) {
            target = p->V88()->Get();
        }
        if (target > p->m728) {
            p->m728++;
        } else if (target < p->m728) {
            p->m728 = target;
        }
    }
}

extern "C" u32 lbl_804D784C;                       // frames without input (main.dol)
// The socket's interface (SocketBase.h, which can't be included beside RelFrame.h).
class SocketBase {
public:
    /* 0x00 */ u8 unk0[0x14];
    virtual ~SocketBase();
    virtual void Update();
    virtual bool Unk10() = 0;
    virtual bool IsConnected() = 0;
    virtual void Connect(int a, int b, const char* host, int d) = 0;
    virtual void OnError(int code) = 0;
};
extern u8 lbl_3_bss_54BE0[]; // the socket (NetMsg.cpp)
extern const char* const lbl_3_rodata_26E30;       // the time-out message (placeholder)
extern "C" int fn_3_2C534(CMyPlayer* p, int result);

// A player's menu stacks, read through a call: the menus then load them
// before building their points.
template <class T> static inline MenuStack* PlayerMenu(T* p) { return (MenuStack*)p->mMenu; }
template <class T> static inline MenuStack* PlayerRemoteMenu(T* p) { return (MenuStack*)p->mRemoteMenu; }

// Shows the time-out message after 15 minutes without input; after 90
// seconds, tells the host the player is idle every 300 frames.
extern "C" void fn_3_2C3BC(CMyPlayer* p) {
#ifndef MODULE_ALONE
    if (lbl_804D784C > 54000) {
        ((SocketBase*)lbl_3_bss_54BE0)->OnError(0);
        MenuPoint pos = MenuText::Place(MenuPoint(MenuPoint(320, 240)), lbl_3_rodata_26E30, 20);
        MenuText* text = new MenuText(pos, p, PlayerRemoteMenu(p), (MenuText::Callback)fn_3_2C534, 0);
        if (!text) {
            while (true) {
            }
        }
        if (text) {
            strcpy(text->mText, lbl_3_rodata_26E30);
            int h = MenuText::TextHeight(text->mText, text->mFrame->mFontSize);
            int w = MenuText::TextWidth(text->mText, text->mFrame->mFontSize);
            ((Frame*)text->mFrame)->SetSize(w, h);
        }
        p->mTimeoutShown = 1;
    } else if (lbl_804D784C > 5400) {
        if (p->mIdleTimer < 0) {
            u16 id = p->mId;
            if (NetMsgBegin(0x113)) {
                NetMsgWriteU16(id);
                NetMsgEnd();
            }
            p->mIdleTimer = 300;
        }
        p->mIdleTimer--;
    }
#endif
}

#ifndef MODULE_ALONE
extern "C" int fn_3_2C534(CMyPlayer* p, int result) {
    p->mTimeoutClosed = 1;
    return 1;
}
#endif

extern "C" void fn_3_2C544(CMyPlayer* p, int amount) {
    p->mMoney->SetAmount(amount);
}

extern "C" void fn_3_2C568(CMyPlayer* p, int amount, s16 delay) {
    p->mMoney->Set(amount, delay);
}

int CMyPlayer::GetMoney() {
    return mMoney->GetAmount();
}

extern CCreature* gSubPlayer;
extern "C" {
extern int lbl_804D6DA4;          // (main.dol)
}

int ItemPowerCost(int id); // Item.cpp

// The power read as an int (the original narrows it back to an s16).
static inline int PowerOf(CCreature* c) {
    return c->mPower;
}

// Whether the player can use an item now.
extern "C" u8 fn_3_2C5B0(CMyPlayer* p, const ItemUse* use, CItem* item) {
    u8 held = 0;
    u8 bound = 0;
    if (p->V74() || p->V78()) {
        bound = 1;
    }
    if (bound && p->V74()) {
        held = 1;
    }
    if (!item->CanUse(use)) {
        return 0;
    }
    if (((Condition*)(p->V4C()))->IsActionLocked() || ((u8*)p->GetStatus())[2] == 3) {
        return 0;
    }
    switch (*(const int*)use) {
    case 0:
        if ((item->mFlags & 0x80) && p->CanGuard()) {
            return 0;
        }
        switch (item->mId) {
        case 0x84:
        case 0x85:
        case 0x86:
        case 0x87:
        case 0x88:
        case 0x89:
            if (lbl_804D6DA4 || gSubPlayer) {
                return 0;
            }
            break;
        case 0x8A:
            if (p->CanGuard()) {
                return 0;
            }
            break;
        case 0x78:
        case 0x79:
            return 1;
        case 0x91:
        case 0xA3:
            return p->mHp > 0;
        case 0x98:
            if (fn_3_87740(p)) {
                return 0;
            }
            break;
        case 0x30:
        case 0x31:
            if (*p->GetCharge() == 0) {
                return 0;
            }
            break;
        default:
            s16 power = PowerOf(p);
            if (power < (s16)ItemPowerCost(item->mId)) {
                return 0;
            }
            break;
        }
        break;
    case 5:
    case 6:
        if (p->CanGuard()) {
            return 0;
        }
        break;
    }
    u8 ok = 0;
    if (p->mHp > 0 && !held) {
        ok = 1;
    }
    return ok;
}

// Warps the player (sending the warp to the host); with wait set, it
// first waits for the host's reply.
extern "C" void fn_3_2C880(CMyPlayer* p, u16 target, int unused, u8 wait, f32 angle) {
    gCamera.GetField();
    if (wait) {
        ChangeState(p, new (p) StateCCPWaitMessage);
        p->SetControl(0, 0, 0, 0);
    }
    f32 facing = p->mFacing;
    Vec2 pos = p->mPos;
    u16 id = p->mId;
    if (NetMsgBegin(0x116)) {
        NetMsgWriteU16(id);
        NetMsgWriteU16(target);
        NetMsgWriteFloat(angle);
        NetMsgWriteS8(wait);
        NetMsgWriteVec2(&pos);
        NetMsgWriteFloatPtr(&facing);
        NetMsgEnd();
    }
}

class CSubPlayer : public CControllablePlayer {
public:
    void SetWaiting(u8 waiting);
};

// The host's answer to a wait: wait for its message, or carry on.
extern "C" void fn_3_2C9A8(CMyPlayer* p, const u8* msg) {
    if (((const s8*)msg)[2]) {
        ChangeState(p, new (p) StateCCPWaitMessage);
    } else {
        p->ReturnToNormal();
    }
    if (gSubPlayer) {
        ((CSubPlayer*)gSubPlayer)->SetWaiting(((const s8*)msg)[2] != 0);
    }
}

// Ends a scripted control mode for both local players.
extern "C" void fn_3_2CA5C(CMyPlayer* p) {
    if (p->GetInputMode() == 8) {
        p->ReturnToNormal();
    }
    CControllablePlayer* sub = (CControllablePlayer*)gSubPlayer;
    if (sub && sub->GetInputMode() == 8) {
        sub->ReturnToNormal();
    }
}

// The host's camera messages.
struct CameraMoveMsg {
    /* 0x00 */ u8 unk0[4];
    /* 0x04 */ Vec3 mPos;
    /* 0x10 */ int mFrames;
    /* 0x14 */ int mA;
};
struct CameraFollowMsg {
    /* 0x00 */ u8 unk0[2];
    /* 0x02 */ u16 mTarget;
    /* 0x04 */ int mFrames;
    /* 0x08 */ int mA;
};
struct CameraValueMsg {
    /* 0x00 */ u8 unk0[4];
    /* 0x04 */ f32 mValue;
    /* 0x08 */ int mFrames;
    /* 0x0C */ int mA;
};
struct CameraResetMsg {
    /* 0x00 */ u8 unk0[4];
    /* 0x04 */ int mFrames;
    /* 0x08 */ int mA;
};

static inline CameraFollow* Follow() {
    return &gCamera.mFollow;
}

extern "C" void fn_3_2CAC0(CMyPlayer* p, const CameraMoveMsg* msg) {
    Follow()->MoveTo(&msg->mPos, msg->mFrames, msg->mA);
}

extern "C" void fn_3_2CAF8(CMyPlayer* p, const CameraMoveMsg* msg) {
    CameraFollow* f = Follow();
    Vec3 to(f->mCur.mTarget.x + msg->mPos.x, f->mCur.mTarget.y + msg->mPos.y, f->mCur.mTarget.z + msg->mPos.z);
    f->MoveTo(&to, msg->mFrames, msg->mA);
}

extern "C" void fn_3_2CB64(CMyPlayer* p, const CameraFollowMsg* msg) {
    CameraFollow* f = Follow();
    CCreature* c = FindCreature(msg->mTarget);
    f32 z = c->mPos.y;
    f32 height = f->mHeight;
    Vec3 root = c->mModel->Position();
    Vec3 focus;
    focus.x = c->mPos.x;
    focus.y = root.y + height;
    focus.z = z;
    f->Follow(FindCreature(msg->mTarget), &focus, msg->mFrames, msg->mA);
}

extern "C" void fn_3_2CC18(CMyPlayer* p, const CameraValueMsg* msg) {
    Follow()->SetDistance(msg->mValue, msg->mFrames, msg->mA);
}

extern "C" void fn_3_2CC54(CMyPlayer* p, const CameraResetMsg* msg) {
    CameraFollow* f = Follow();
    f->SetDistance(f->mSaved.mDistance, msg->mFrames, msg->mA);
}

extern "C" void fn_3_2CC90(CMyPlayer* p, const CameraValueMsg* msg) {
    Follow()->SetPitch(msg->mValue, msg->mFrames, msg->mA);
}

extern "C" void fn_3_2CCCC(CMyPlayer* p, const CameraResetMsg* msg) {
    CameraFollow* f = Follow();
    f->SetPitch(f->mSaved.mPitch, msg->mFrames, msg->mA);
}

extern "C" void fn_3_2CD08(CMyPlayer* p, const CameraValueMsg* msg) {
    Follow()->SetRoll(msg->mValue, msg->mFrames, msg->mA);
}

extern "C" void fn_3_2CD44(CMyPlayer* p, const CameraResetMsg* msg) {
    Follow()->SetRoll(0.0f, msg->mFrames, msg->mA);
}

extern "C" void fn_3_178B4(CameraFollow* follow, f32 value); // (placeholder)

extern "C" u16 fn_3_16AB0(CameraField* field, const Vec2* pos); // the area at pos (placeholder)

extern "C" void fn_3_2CD84(CMyPlayer* p, const CameraValueMsg* msg) {
    fn_3_178B4(Follow(), msg->mValue);
}

extern "C" void fn_80029D18(int sound); // plays a system sound (main.dol)

extern "C" void fn_3_2CDB4(CMyPlayer* p, const s16* msg) {
    fn_80029D18(msg[1]);
}

extern "C" void fn_3_162E8(CameraField* field, const Vec2* pos, s8 dir, f32 radius, f32 speed, void* out); // (placeholder)

// Updates the walk for the player's facing (16 directions).
// The camera's current field.
static inline CameraField* CurField() {
    return gCamera.GetField();
}

extern "C" void fn_3_2CDD8(CMyPlayer* p) {
    CameraField* field = CurField();
    f32 speed = p->WalkSpeed(0);
    s8 dir = (int)(0.19634955f + 16.0f * p->mFacing / 6.2831855f) % 16;
    fn_3_162E8(field, &p->mPos, dir, p->mRadius, speed, (u8*)p + 0x700);
}

// CEquipment.cpp.
class CEquipment : public CItem {
public:
    void Equip(CControllablePlayer* owner, u8 on);
};

static inline CEquipment* ToEquipment(Item* item) {
    if (!item) {
        while (true) {
        }
    }
    if (item->mKind != 4) {
        while (true) {
        }
    }
    return (CEquipment*)item;
}

// An item's kind id, read through a const accessor.
static inline u16 ItemIdOf(const Item* item) {
    return item->mId;
}

// The equipment slot an item goes in.
static inline int EquipSlot(CEquipment* e) {
    return ItemSubtype(e->mId);
}

// Puts on an item, taking off what was in its slot.
extern "C" void fn_3_2CEAC(CMyPlayer* p, Item* item, s16 frames) {
    CEquipment* const e = ToEquipment(item);
    int slot = EquipSlot(e);
    if (!(e->mState & 1)) {
        CEquipment* cur = (CEquipment*)p->GetEquipped(slot);
        if (cur) {
            cur->Equip(p, 0);
        }
        e->Equip(p, 1);
        ((AppearanceCPlayer*)p->mModel)->SetSlotTimer(slot, frames);
    }
}

// Takes off an item.
extern "C" void fn_3_2CF58(CMyPlayer* p, Item* item, s16 frames) {
    CEquipment* const e = ToEquipment(item);
    int slot = EquipSlot(e);
    if (e->mState & 1) {
        e->Equip(p, 0);
        ((AppearanceCPlayer*)p->mModel)->SetSlotTimer(slot, frames);
    }
}

// Toggles an item; returns the item taken off, if any.
extern "C" Item* fn_3_2CFE4(CMyPlayer* p, CEquipment* item) {
    Item* off = 0;
    int slot = ItemSubtype(ItemIdOf(item));
    if (item->mState & 1) {
        item->Equip(p, 0);
        off = item;
    } else {
        CEquipment* cur = (CEquipment*)p->GetEquipped(slot);
        if (cur) {
            cur->Equip(p, 0);
            off = cur;
        }
        item->Equip(p, 1);
    }
    return off;
}

// CBackpack.cpp.
extern "C" void fn_3_5BA98(Backpack* bag, CItem* item); // CBackpack::Delete (client symbols.txt)

// Removes an item from the bag (the item stays in r4 through to Delete).
extern "C" void fn_3_2D080(CMyPlayer* p, CItem* item) {
    fn_3_5BA98((Backpack*)p->mBag, item);
    if (p->mBagObserver) {
        p->mBagObserver->OnChanged();
    }
}

extern "C" s8 lbl_3_bss_5B78B; // (placeholder)

extern "C" u8 fn_3_2D0CC() {
    return lbl_3_bss_5B78B != 0;
}

extern "C" {
extern const u32 lbl_3_rodata_367D8;          // a float text color (placeholder)
u8 fn_80022E50(u8 chan);                      // (main.dol)
void fn_8000C728(void* frame, const char* text, int a); // shows a message (main.dol)
extern void* lbl_804D6FB8;                    // the message window (main.dol)
}
extern const char* const lbl_3_rodata_26BE4; // (placeholder)
extern const char* const lbl_3_rodata_26B10; // (placeholder)

// Whether a technique item can be used now.
extern "C" u8 fn_3_2D0E8(CMyPlayer* p, CItem* item) {
    if ((item->mFlags & 0x80) && (p->CanGuard() || p->V70())) {
        { FloatText* ft = &p->mFloatText; ft->ShowColored(lbl_3_rodata_26BE4, lbl_3_rodata_367D8); }
        return 0;
    }
    switch (item->mId) {
    case 0x84:
    case 0x85:
    case 0x86:
    case 0x87:
    case 0x88:
    case 0x89:
        if (!fn_80022E50(sUnkC)) {
            fn_8000C728(lbl_804D6FB8, lbl_3_rodata_26B10, 1);
            return 0;
        }
        break;
    }
    return 1;
}

// The place the HUD points at, or the field area the player stands in.
static inline u16 PointedPlace(CMyPlayer* p) {
    PlayerData* d = p->GetData();
    u16 place;
    if (d->mHud.mTarget.mMode == 2) {
        place = d->mHud.mTarget.mPlace;
    } else {
        place = 0xFFFF;
    }
    if (place == 0xFFFF) {
        place = fn_3_16AB0(p->GetCamera()->GetField(), &p->mPos);
    }
    return place;
}

void CMyPlayer::UseItemTechnique(CControllablePlayer* owner, CItem* item, int a, int choice) {
    if (fn_3_2D0E8(this, item)) {
        u16 ownerId = owner ? owner->mId : (u16)0xFFFF;
        CCreature* t = GetData()->mHud.Target();
        u16 targetId = t ? t->mId : (u16)0xFFFF;
        u16 itemId = item->mNetId;
        u16 id = mId;
        if (NetMsgBegin(0x149)) {
            NetMsgWriteU16(id);
            NetMsgWriteU16(itemId);
            NetMsgWriteU16(a);
            NetMsgWriteU16(ownerId);
            NetMsgWriteU16(targetId);
            NetMsgWriteU32(choice);
            NetMsgEnd();
        }
        ChangeState(this, new (this) StateCCPWaitMessage);
    }
}

// Uses an item on the creature or place pointed at.
extern "C" void fn_3_2D31C(CMyPlayer* p, CItem* item) {
    if (fn_3_2D0E8(p, item)) {
        CCreature* t = p->GetData()->mHud.Target();
        if (t) {
            u16 targetId = t->mId;
            u16 itemId = item->mNetId;
            u16 id = p->mId;
            if (NetMsgBegin(0x14A)) {
                NetMsgWriteU16(id);
                NetMsgWriteU16(itemId);
                NetMsgWriteU16(0xFFFF);
                NetMsgWriteU16(targetId);
                NetMsgEnd();
            }
        } else {
            u16 place = PointedPlace(p);
            u16 itemId = item->mNetId;
            u16 id = p->mId;
            if (NetMsgBegin(0x14A)) {
                NetMsgWriteU16(id);
                NetMsgWriteU16(itemId);
                NetMsgWriteU16(place);
                NetMsgWriteU16(0xFFFF);
                NetMsgEnd();
            }
        }
        ChangeState(p, new (p) StateCCPWaitMessage);
    }
}

extern "C" void fn_3_83E94(); // (placeholder)

void CMyPlayer::VC8(CCreature* other, int a) {
    CCreature::VC8(other, a);
    fn_3_83E94();
}

u8 CControllablePlayer::CanStartTalk() {
    u8 can = 0;
    if (lbl_804D6DA4 && mCondition.mSlots[2] != 4 && mCondition.mSlots[6] != 10) {
        can = 1;
    }
    return can;
}

extern "C" {
void fn_8001BCF4(int maxLength, int port, void (*onChange)(), void (*onDone)(), int a, const char* text, int b,
                 int c);       // opens the software keyboard (main.dol)
void fn_8001BF98(int port);    // closes it (main.dol)
void fn_3_2D7D0(const u16* text);
void fn_3_2D8A8(int result);
}

// Opens the keyboard for a chat line.
void CControllablePlayer::StartTalk() {
    fn_8001BCF4(20, mPad.mPort, (void (*)())fn_3_2D7D0, (void (*)())fn_3_2D8A8, 0, 0, -1, 3);
    Balloon* b = GetBalloon();
    ((NameLabel*)b)->SetText(GetName());
    b->Set("");
    b->unk104 = 1;
    b->unk100 = 0;
    u16 id = mId;
    if (NetMsgBegin(0x13D)) {
        NetMsgWriteU16(id);
        NetMsgEnd();
    }
}

// A chat line.
struct ChatLine {
    char mText[0x78];
};
static const ChatLine sEmptyLine = {0};

extern "C" {
void fn_3_AE54(Balloon* b); // (placeholder)
void fn_3_BA9C(Balloon* b); // (placeholder)
void fn_3_AEDC(Balloon* b, ChatLine* line); // the typed text (placeholder)
u32 strlen(const char* s);
}

// A player message with only the player id.
static inline void SendPlayerMsg(CMyPlayer* p, u16 type) {
    u16 id = p->mId;
    if (NetMsgBegin(type)) {
        NetMsgWriteU16(id);
        NetMsgEnd();
    }
}

// Closes the keyboard and sends the line typed, to the creature pointed
// at or to everyone around.
extern "C" void fn_3_2D5DC(CMyPlayer* p) {
    Balloon* b = p->GetBalloon();
    fn_3_AE54(b);
    fn_3_BA9C(b);
    fn_8001BF98(p->mPad.mPort);
    SendPlayerMsg(p, 0x140);
    ChatLine line = sEmptyLine;
    fn_3_AEDC(b, &line);
    if (line.mText[0]) {
        CCreature* t = p->GetData()->mHud.Target();
        if (t && ((t->mType & 0x40) || (t->mType & 0x20) || (t->mType & 0x80))) {
            u16 targetId;
            int len = strlen(line.mText) + 1;
            targetId = t->mId;
            u16 me = p->mId;
            if (NetMsgBegin(0x117)) {
                NetMsgWriteU16(me);
                NetMsgWriteU16(targetId);
                NetMsgWriteS32(len);
                NetMsgWriteData(line.mText, len);
                NetMsgEnd();
            }
        } else {
            u16 place = PointedPlace(p);
            u16 me;
            int len = strlen(line.mText) + 1;
            me = p->mId;
            if (NetMsgBegin(0x118)) {
                NetMsgWriteU16(me);
                NetMsgWriteS32(place);
                NetMsgWriteS32(len);
                NetMsgWriteData(line.mText, len);
                NetMsgEnd();
            }
        }
    }
}

extern "C" void fn_3_35B14(CCreature* player, const u16* text); // (CPlayer.cpp)
extern CCreature* gLocalPlayer;

// The keyboard's text changed: show it (and send it) as typed so far.
#pragma push
#pragma opt_propagation off
extern "C" void fn_3_2D7D0(const u16* text) {
    CCreature* me = gLocalPlayer;
    u16 buf[0x15];
    u16 id;
    int n = 0;
    int i;
    for (i = 0; text[i]; n++, i++) {
        u16 c = text[i];
        if (c == 0x8140) {
            c = 0x20;
        } else if (me->mCondition.IsSealed(c)) {
            c = 0x817E;
        }
        buf[i] = c;
    }
    buf[i] = 0;
    n++;
    fn_3_35B14(me, buf);
    id = me->mId;
    if (NetMsgBegin(0x13F)) {
        NetMsgWriteU16(id);
        NetMsgWriteS16(n);
        NetMsgWriteU16Array(buf, (s16)n);
        NetMsgEnd();
    }
}
#pragma pop

extern "C" void fn_3_2D8A8(int result) {
    CMyPlayer* me = (CMyPlayer*)gLocalPlayer;
    fn_3_2D5DC(me);
    if (result == 2) {
        fn_80015854(me->mMenu);
    }
}

extern "C" u8 fn_3_2D8F8(CMyPlayer* p) {
    if (p->GetInputMode() == 7) {
        return ((u8*)p->mStates.Get())[7];
    }
    return 0;
}

void CMyPlayer::V108() {
    CControllablePlayer::V108();
    if (unk72D) {
        fn_3_9E374(&unk72C);
    }
}

// The current game mode (ModeManager.cpp).
struct ModeHeader {
    /* 0x0 */ int mId;
};
extern ModeHeader* gCurrentMode;
extern "C" void fn_3_5E74C(ModeHeader* mode); // (placeholder)

// Leaves the mode after the time-out message.
extern "C" void fn_3_2D98C() {
    ModeHeader* mode = gCurrentMode->mId == 11 ? gCurrentMode : 0;
    if (!mode) {
        while (true) {
        }
    }
    fn_3_5E74C(mode);
}

extern "C" {
void fn_3_30580(CMyPlayer* p);
void fn_3_302BC(CMyPlayer* p);
}

void CMyPlayer::VDC() {
    if (mTimeoutShown) {
        if (mTimeoutClosed) {
            fn_3_2D98C();
        }
    } else {
        fn_3_2C3BC(this);
        CControllablePlayer::VDC();
        fn_3_2C22C(this);
        mMoney->Tick();
    }
    fn_3_30580(this);
    fn_3_302BC(this);
}

void CMyPlayer::StartWalk() {}

// A gate on the field (placeholder).
struct FieldGate {
    /* 0x0 */ u8 unk0[4];
    /* 0x4 */ int mKind; // 1, 2: wait for the host
};

extern "C" {
u16 fn_3_16394(CameraField* field, const Vec2* from, const Vec2* to, u8 a, f32 radius, f32 speed, f32* angle,
               void* out); // the first gate crossed (placeholder)
u16 fn_3_163D0(CameraField* field, u16 gate, const Vec2* from, const Vec2* to, u8 a, f32 radius, f32 speed,
               f32* angle, void* out); // the next gate crossed (placeholder)
}

static inline FieldGate* GatesOf(CameraField* field) {
    return *(FieldGate**)((u8*)field + 0x170);
}

// Walks, warping through the gates crossed on the way.
#pragma push
#pragma opt_common_subs off
#pragma push
#pragma opt_loop_invariants off
void CMyPlayer::Walk(const Vec2* from, const Vec2* to, u8 a) {
    if (mTurning || V74()) {
        return;
    }
    CameraField* field = gCamera.GetField();
    if (!field) {
        return;
    }
    f32 angle;
    u16 gate = fn_3_16394(field, from, to, a, mRadius, WalkSpeed(0), &angle, (u8*)this + 0x700);
    while (gate != 0xFFFF) {
        int kind = GatesOf(field)[gate].mKind;
        u8 wait = 1;
        if (!((u32)(kind - 1) <= 1)) {
            wait = 0;
        }
        fn_3_2C880(this, gate, kind, wait, angle);
        gate = fn_3_163D0(field, gate, from, to, a, mRadius, WalkSpeed(0), &angle, (u8*)this + 0x700);
    }
}
#pragma pop
#pragma pop

f32 CreatureDistance(CCreature* a, CCreature* b); // (placeholder)

void CMyPlayer::VE8(CCreature* monster) {
    CPlayer::VE8(monster);
    CameraFollow* f = &gCamera.mFollow;
    if (f->mZoomed && CreatureDistance(this, monster) >= 8.0f) {
        u8 keep = 0;
        if (unk72D && unk730 >= 4) {
            keep = 1;
        }
        if (!keep) {
            f->ResetDistance();
        }
    }
}

void CMyPlayer::VEC(CCreature* monster) {
    CPlayer::VEC(monster);
}

extern "C" int sprintf(char* out, const char* format, ...);
extern const char* const lbl_3_rodata_26914; // "%s was defeated" (placeholder)

// Defeated: says so (unless hidden) before the base class handles it.
void CMyPlayer::VA8() {
    if (!(unk48 & 2)) {
        char text[0x80];
        sprintf(text, lbl_3_rodata_26914, GetName());
        fn_8000C728(lbl_804D6FB8, text, 1);
    }
    CControllablePlayer::VA8();
    fn_3_83E94();
}

void CMyPlayer::VAC(s16 hp, s16 power) {
    CControllablePlayer::VAC(hp, power);
    fn_3_83E94();
}

class CControllablePlayer::BmiRingAttack : public MenuItemRing {
public:
    BmiRingAttack();
    virtual const char* GetLabel(void* user);
    virtual int IsEnabled(void* user);
    virtual int Run(void* user, Menu* menu);
    virtual const char* GetHelp(void* user);
};
class CControllablePlayer::BmiRingDefense : public MenuItemRing {
public:
    BmiRingDefense();
    virtual const char* GetLabel(void* user);
    virtual int IsEnabled(void* user);
    virtual int Run(void* user, Menu* menu);
};
class CControllablePlayer::BmiRingEscape : public MenuItemRing {
public:
    BmiRingEscape();
    virtual const char* GetLabel(void* user);
    virtual int IsEnabled(void* user);
    virtual int Run(void* user, Menu* menu);
};

// A ring menu's layout and the menu (main.dol Menu.h).
struct MenuLayout {
    /* 0x00 */ void* mItems[8];
    /* 0x20 */ void* mCallback;
    /* 0x24 */ f32 mRadius;
};
class MenuRing : public Menu {
public:
    MenuRing(const MenuPoint& center, void* user, MenuStack* stack, MenuLayout* layout, int dir, u8 flag,
             const MenuPoint& offset, const char* caption);
    void Lock();
};

// Menu window frame parts (AmiRingSingleCS.cpp).
struct MenuPart {
    u32 unk0;
    u32 unk4;
};
extern MenuPart gMenuPartA, gMenuPartB, gMenuPartC, gMenuPartD, gMenuPartE, gMenuPartF, gMenuPartG;
extern u8 lbl_3_bss_45FBC[]; // the main ring's top item (placeholder)
#ifdef MODULE_ALONE
#define RING_TOP_ITEM 0 // alone has no single-CS ring (its table slot is null)
#else
#define RING_TOP_ITEM lbl_3_bss_45FBC
#endif

extern "C" int fn_3_2DEB0(CMyPlayer* p);

static CControllablePlayer::BmiRingAttack sRingAttack;
static CControllablePlayer::BmiRingDefense sRingDefense;
static CControllablePlayer::BmiRingEscape sRingEscape;

// The hand ring items (MIRingSingleCS.cpp).
static MIRingCHConnect sConnect;
static MIRingCHDisconnect sDisconnect;
static MIRingCHTurn sTurn;

static MenuLayout sMainLayout = {
    {0, RING_TOP_ITEM, &gMenuPartB, &gMenuPartD, &gMenuPartF, &gMenuPartA, &gMenuPartC, &gMenuPartE},
    0,
    96.0f,
};
static MenuLayout sBindLayout = {
    {&sRingEscape, &sRingDefense, &gMenuPartB, &gMenuPartD, &sRingAttack, &gMenuPartA, &gMenuPartC, &gMenuPartE},
    fn_3_2DEB0,
    96.0f,
};

Menu* CMyPlayer::OpenMainMenu() {
    return new MenuRing(MenuPoint(320, 240), this, PlayerMenu(this), &sMainLayout, 4, 1, MenuPoint(0, 0), "");
}

extern "C" int lbl_804D7628; // (main.dol)

// The player's pad, read through an accessor: the original computes &mPad
// afresh where a cached pointer would be reused, and keeps it in a register.
static inline PlayerPad* PadOf(CMyPlayer* p) {
    return &p->mPad;
}

// The bind ring; once closed, it waits for the button.
Menu* CMyPlayer::V128() {
    if (lbl_804D7628 == 1) {
        return 0;
    }
    if (mBindersDown && !PadConfirmHeld(PadOf(this))) {
        return 0;
    }
    MenuRing* menu =
        new MenuRing(MenuPoint(320, 240), this, PlayerMenu(this), &sBindLayout, 4, 1, MenuPoint(0, 0), "");
    fn_80029D18(20);
    menu->Lock();
    MenuFrame* frame = menu->mFrame;
    *(s16*)((u8*)frame + 0x6C) = 0x7E; // the help box position
    *(s16*)((u8*)frame + 0x6E) = 0x186;
    *((u8*)menu->mFrame + 3) = 3;
    mBindersDown = 0;
    return menu;
}

extern "C" int fn_3_2DEB0(CMyPlayer* p) {
    p->mBindersDown = 1;
    return 1;
}

// Opens the backpack.
extern "C" void fn_3_2DEC0(CMyPlayer* p) {
    MenuGrid grid = {((Backpack*)p->mBag)->mList.mCount, 0x14, 0xEC, 0x124, 0xC, 1};
    new MenuBackpack(MenuPoint(20, 0x56), (BackpackOwner*)p, PlayerMenu(p), &grid);
}

class StateCCPMenuJintoriStatus : public ActionStateCCP {
public:
    virtual void Update(CControllablePlayer* owner);
    virtual void Enter(CControllablePlayer* owner);
    virtual void Exit(CControllablePlayer* owner);
    virtual int GetId();

    /* 0x4 */ CControllablePlayer* mOwner;
};

struct ItemChoice {
    /* 0x0 */ u8 unk0[4];
    /* 0x4 */ int mChoice;
};

extern "C" {
void fn_3_2F524(CMyPlayer* p, CItem* item);
void fn_3_2E660(CMyPlayer* p, int choice, CItem* item);
}

// Uses an item picked from the backpack.
extern "C" int fn_3_2DF48(CMyPlayer* p, const ItemChoice* choice, CItem* item) {
    int id = item->mId;
    if (id == 0xA3) {
        ChangeState(p, new (p) StateCCPMenuJintoriStatus);
        return 0;
    }
    if (id == 0x91) {
        fn_3_2F524(p, item);
        return 0;
    }
    fn_3_2E660(p, choice->mChoice, item);
    return 0;
}

// The god technique chase menu's strategy (MenuGodTechChase.cpp).
class MenuGodTechChaseStrategy {
public:
    u16 SelectedId() const;
};

#ifndef MODULE_ALONE
extern "C" int fn_3_2DFE8(CMyPlayer* p, Menu* menu) {
    u16 selected = ((MenuGodTechChaseStrategy*)((u8*)menu + 0x14))->SelectedId();
    u16 id = p->mId;
    if (NetMsgBegin(0x12D)) {
        NetMsgWriteU16(id);
        NetMsgWriteU16(selected);
        NetMsgEnd();
    }
    return 1;
}
#endif

static MenuLayout sConnectLayout = {{0, 0, &sDisconnect, 0, &sTurn, 0, &sConnect, 0}, 0, 116.0f};

extern "C" Menu* fn_3_2E050(CMyPlayer* p) {
    return new MenuRing(MenuPoint(320, 240), p, PlayerMenu(p), &sConnectLayout, 6, 1, MenuPoint(0, 0), "");
}

// MenuStatusMy's constructor (MenuStrategyStatusMy.cpp).
extern "C" void* __ct__12MenuStatusMyFP9CCreatureP9MenuStack(void* menu, CMyPlayer* p, void* stack);

Menu* CMyPlayer::V11C() {
    void* menu = fn_80013694(0x38);
    if (menu) {
        menu = __ct__12MenuStatusMyFP9CCreatureP9MenuStack(menu, this, mMenu);
    }
    return (Menu*)menu;
}

// An entry of a spiral menu (main.dol; its weak functions are kept elsewhere).
class MenuItemSpiral {
public:
    MenuItemSpiral() : m0(0) {}

    /* 0x0 */ int m0;

    virtual const char* GetLabel(void* user) = 0;
    virtual Color GetColor(void* user) { return COLOR_WHITE; }
    virtual u8 IsEnabled(void* user) const { return 1; }
    virtual int Run(void* user, Menu* menu) = 0;
    virtual const char* GetHelp(void* user) { return 0; }
};

// An entry of the technique spiral: a technique (m0).
class TmiSpiral : public MenuItemSpiral {
public:
    TmiSpiral() {}
    virtual const char* GetLabel(void* user);
    virtual Color GetColor(void* user);
    virtual u8 IsEnabled(void* user) const;
    virtual int Run(void* user, Menu* menu);
    virtual const char* GetHelp(void* user);
};

// The technique spiral's description (placeholder names).
struct SpiralDesc {
    /* 0x0 */ u32 mCount;
    /* 0x4 */ TmiSpiral** mItems;
    /* 0x8 */ int (*mCallback)(CMyPlayer* p, Menu* menu);
};

// The technique spiral (main.dol).
class MenuSpiral : public Menu {
public:
    MenuSpiral(const void* center, void* user, MenuStack* stack, void* desc, int sel, int offset);
};

extern "C" s8 lbl_804D6DFF; // (main.dol)
extern "C" int fn_3_2E2C0(CMyPlayer* p, Menu* menu);

// Opens the technique spiral at the last technique used.
Menu* CMyPlayer::V120() {
    static TmiSpiral sItems[40];
    static TmiSpiral* sTechPtrs[40];
    static SpiralDesc sSpiral = {0, sTechPtrs, fn_3_2E2C0};
    TechniqueArray* techs = (TechniqueArray*)((u8*)this + 0x480);
    techs->Sort();
    sSpiral.mCount = techs->mCount;
    if (sSpiral.mCount >= 40) {
        while (true) {
        }
    }
    int cur = m4BC;
    int sel = 0;
    for (int i = 0; i < sSpiral.mCount; i++) {
        if (i < 0 || i >= techs->mCount) {
            while (true) {
            }
        }
        int id = techs->mIds[i];
        sItems[i].m0 = id;
        sTechPtrs[i] = &sItems[i];
        if (id == cur) {
            sel = i;
        }
    }
    if (!lbl_804D6DFF) {
        sel = 0;
    }
    Menu* menu = new MenuSpiral(&(const MenuPoint&)MenuPoint(320, 0x130), this, PlayerMenu(this), &sSpiral, sel,
                                (int)&(const MenuPoint&)MenuPoint(0x5E, 0x186));
    mBindersDown = 0;
    return menu;
}

// The spiral's choice: remembered for the next time.
extern "C" int fn_3_2E2C0(CMyPlayer* p, Menu* menu) {
    MenuFrame* f = menu->mFrame;
    p->m4BC = ((TmiSpiral**)*(void**)((u8*)f + 0x48))[*(int*)((u8*)f + 0x58)]->m0;
    return 1;
}

#ifndef MODULE_ALONE
extern const char* const lbl_3_rodata_26F20;
extern const char* const lbl_3_rodata_26F24;
extern const char* const lbl_3_rodata_26F28;
extern const char* const lbl_3_rodata_26F2C;
extern const char* const lbl_3_rodata_26F30;
extern const char* const lbl_3_rodata_26F34;
extern const char* const lbl_3_rodata_26F38;
extern const char* const lbl_3_rodata_26F3C;
static MIRingSingleCS sCommand0(0xC, lbl_3_rodata_26F20);
static MIRingSingleCS sCommand1(0xD, lbl_3_rodata_26F24);
static MIRingSingleCS sCommand2(0xE, lbl_3_rodata_26F28);
static MIRingSingleCS sCommand3(0xF, lbl_3_rodata_26F2C);
static MIRingSingleCS sCommand4(0x10, lbl_3_rodata_26F30);
static MIRingSingleCS sCommand5(0x11, lbl_3_rodata_26F34);
static MIRingSingleCS sCommand6(0x12, lbl_3_rodata_26F38);
static MIRingSingleCS sCommand7(0x13, lbl_3_rodata_26F3C);
extern "C" int fn_3_2FA68(CMyPlayer* p, Menu* menu, int choice);
static MenuLayout sCommandLayout = {
    {&sCommand0, &sCommand4, &sCommand2, &sCommand3, &sCommand1, &sCommand5, &sCommand6, &sCommand7},
    (void*)fn_3_2FA68,
    96.0f,
};

extern "C" Menu* fn_3_2E2E4(CMyPlayer* p) {
    return new MenuRing(sCenter, p, PlayerMenu(p), &sCommandLayout, 4, 1, MenuPoint(0, 0), "");
}
#endif

// The button shortcuts (the ring items, by button mask; offline, no
// command ring).
#ifdef MODULE_ALONE
#define SHORTCUT_COUNT 6
extern "C" u8 gModeUpdateType; // (main.dol)
#define SHORTCUT_LAST_OK !gModeUpdateType &&
#else
#define SHORTCUT_COUNT 7
#define SHORTCUT_LAST_OK
#endif
static MenuItemRing* sShortcuts[SHORTCUT_COUNT] = {
    (MenuItemRing*)&gMenuPartB, (MenuItemRing*)&gMenuPartD, (MenuItemRing*)&gMenuPartF,
    (MenuItemRing*)&gMenuPartA, (MenuItemRing*)&gMenuPartC, (MenuItemRing*)&gMenuPartE,
#ifndef MODULE_ALONE
    (MenuItemRing*)lbl_3_bss_45FBC,
#endif
};

extern "C" {
CCreature* fn_3_84CF4(const int* cls, CControllablePlayer* player); // the default target
struct MenuGame* fn_3_69F90();                                      // (MenuGame.cpp)
}

// The shown techniques, read through an accessor like the pad (PadOf).
static inline TechniqueArray* TechsOf(CMyPlayer* p) {
    return &p->mTechsShown;
}

static inline u8 PadButton10Held(PlayerPad* pad) {
    return fn_80022DE0(pad) ? (lbl_8030A138[pad->mPort].mButtons >> 10) & 1 : 0;
}

static inline u8 PadButton12Held(PlayerPad* pad) {
    return fn_80022DE0(pad) ? (lbl_8030A138[pad->mPort].mButtons >> 12) & 1 : 0;
}

static inline int TechniqueClassOf(int id) {
    int cls = GetTechnique(id).mClass;
    if (cls >= 0x1F) {
        while (true) {
        }
    }
    return cls;
}

// Runs a shortcut whose button is pressed.
u8 CMyPlayer::IsActing() {
    for (u32 i = 0; i < SHORTCUT_COUNT; i++) {
        MenuItemRing* item = sShortcuts[i];
        u32 mask = item->m0;
        if (PadButtonsHeld(PadOf(this), mask) && strlen(item->GetLabel(this)) && (u8)item->IsEnabled(this)) {
            CancelInput();
            SetControl(0, 0, 0, 0);
            fn_80029D18(20);
            item->Run(this, 0);
            return 1;
        }
    }
    if (PadButton10Held(PadOf(this)) && TechsOf(this)->IndexOf(0xE2) >= 0 &&
        ((CTechniqueUser*)this)->CanUseTechnique(0xE2)) {
        CancelInput();
        SetControl(0, 0, 0, 0);
        int cls = TechniqueClassOf(0xE2);
        f32 facing = mFacing;
        CCreature* target = fn_3_84CF4(&cls, this);
        UseTechnique(0xE2, &cls, target, *(int*)&facing);
        return 1;
    }
    if (SHORTCUT_LAST_OK PadButton12Held(PadOf(this)) && fn_3_69F90()) {
        CancelInput();
        SetControl(0, 0, 0, 0);
        fn_80029D18(20);
        return 1;
    }
    return 0;
}

// The picked item's ring menu (MenuRingPC.cpp).
class MenuRingPC : public MenuRing {
public:
    MenuRingPC(const MenuPoint& center, CMyPlayer* p, MenuStack* stack, int dir);

    /* 0x10 */ void* mInfo;
};

// The item menu for a picked item (kind 2 for unusable equipment).
extern "C" void fn_3_2E660(CMyPlayer* p, int choice, CItem* item) {
    p->m714 = item->mIndex;
    int kind = 4;
    if (item->mKind == 4 && !item->IsFlag0()) {
        kind = 2;
    }
    new MenuRingPC(sCenter, p, (MenuStack*)choice, kind);
}

struct ItemPool;
extern "C" Item* fn_8001983C(ItemPool* pool, u16 index); // the pool's item at index (main.dol)
extern ItemPool gItemPool;

// The picked item, which must exist.
extern "C" CItem* fn_3_2E6F4(const CMyPlayer* p) {
    CItem* item = (CItem*)fn_8001983C(&gItemPool, (u16)(int)p->m714);
    if (!item) {
        while (true) {
        }
    }
    return item;
}

// The picked item, if it still exists.
extern "C" CItem* fn_3_2E72C(const CMyPlayer* p) {
    return (CItem*)fn_8001983C(&gItemPool, (u16)(int)p->m714);
}

class StateCCPWindMigration : public ActionStateCCP {
public:
    StateCCPWindMigration(u16 item) {
        mDests = 0;
        mRemote = 0;
        mItem = item;
    }
    virtual void Update(CControllablePlayer* owner);
    virtual void Enter(CControllablePlayer* owner);
    virtual void Exit(CControllablePlayer* owner);
    virtual int GetId();

    /* 0x4 */ s16 mChoice;
    /* 0x6 */ u8 mDests;
    /* 0x8 */ int mPhase;
    /* 0xC */ s8 mRemote;
    /* 0xE */ u16 mItem; // 0xFFFF: the technique
};

class MenuRingYesNo;
typedef int (*MenuRingYesNoCallback)(void* user, int choice, MenuRingYesNo* menu);
class MenuRingYesNo {
public:
    static void* operator new(unsigned long size) { return fn_80013694(size); }
    MenuRingYesNo(const MenuPoint& center, void* user, MenuStack* stack, MenuRingYesNoCallback callback, u8 flag,
                  u8 swap, const MenuPoint& offset, const char* caption);

    /* 0x00 */ u32 mFlags;
    /* 0x04 */ MenuStack* mStack;
    /* 0x08 */ void* mFrame;
    /* 0x0C */ u8 unkC[4];
    /* 0x10 */ MenuRingYesNoCallback mCallback; // the rest of Menu.h's MenuRingYesNo (0x14 bytes)
};

#include "game/MenuMoney.h"
#include "game/MenuNumber.h"

// A menu's callback pair (placeholder names).
struct MenuCallbacks {
    int (*mOnChoose)(CMyPlayer* p, Menu* menu, CCreature* target);
    int (*mOnCancel)();
};

extern "C" {
void fn_80012418(void* frame);                 // (main.dol)
const char* fn_3_205EC();                      // why it can't (CCreature.cpp)
extern s8 lbl_3_data_1B0F0;                    // (placeholder)
u8 fn_3_84C70(const int* cls);                 // whether the class needs a target menu
void fn_3_6B458(void* menu, CControllablePlayer* player, void* stack, const void* callback, const int* a,
                CControllablePlayer* user);
int fn_3_2EE3C(CMyPlayer* p, int choice, MenuRingYesNo* menu);
int fn_3_2EF38(CMyPlayer* p, int choice, MenuRingYesNo* menu);
int fn_3_2F24C(CMyPlayer* p, Menu* menu, CCreature* target);
int fn_3_2F2B8();
int fn_3_2F2C0(MenuMoney* menu, CMyPlayer* p);
int fn_3_2F3F8(MenuMoney* menu, CMyPlayer* p);
int fn_3_2F51C();
}
extern const char* const lbl_3_rodata_26BC4;
extern const char* const lbl_3_rodata_26BC8;
extern const char* const lbl_3_rodata_26BCC;
extern const char* const lbl_3_rodata_26C64;
extern const char* const lbl_3_rodata_26C6C;

// A menu's stack, read through a call (loaded before the points are built).
static inline MenuStack* MenuStackOf(Menu* menu) { return menu->mStack; }

static MoneySpec sGiveMoney = {0x10, 8, fn_3_2F2C0, fn_3_2F51C};
static MoneySpec sDropMoney = {0x10, 8, fn_3_2F3F8, fn_3_2F51C};

// The technique class of an item kind.
static inline int ItemTechniqueClass(int id) {
    int cls = gItemKind[id].mTechniqueClass;
    if (cls >= 0x1F) {
        while (true) {
        }
    }
    return cls;
}

// An item menu's choice: use, equip, take off, throw away, give or drop.
extern "C" int fn_3_2E758(CMyPlayer* p, Menu* menu, CItem* item, const int* choice) {
    switch (*choice) {
    case 0: {
        int id = item->mId;
        if (id == 0x8D) {
            ChangeState(p, new (p) StateCCPWindMigration(item->mNetId));
            return 0;
        }
        if (id == 0x8E) {
            if (!lbl_3_data_1B0F0) {
                MenuRingYesNo* m = new MenuRingYesNo(sYesNoCenter, p, MenuStackOf(menu), (MenuRingYesNoCallback)fn_3_2EF38, 1,
                                                     0, MenuPoint(0, 0), lbl_3_rodata_26BC8);
                fn_80012418(m->mFrame);
                return 0;
            }
            p->mFloatText.ShowColored(fn_3_205EC(), gFloatTextColor);
            return 0;
        }
        if (id == 0x8F) {
            if (lbl_3_data_1B0F0 == 1) {
                MenuRingYesNo* m = new MenuRingYesNo(sYesNoCenter, p, MenuStackOf(menu), (MenuRingYesNoCallback)fn_3_2EF38, 1,
                                                     0, MenuPoint(0, 0), lbl_3_rodata_26BC4);
                fn_80012418(m->mFrame);
                return 0;
            }
            p->mFloatText.ShowColored(fn_3_205EC(), gFloatTextColor);
            return 0;
        }
        if (id == 0x90) {
            MenuRingYesNo* m = new MenuRingYesNo(sYesNoCenter, p, MenuStackOf(menu), (MenuRingYesNoCallback)fn_3_2EF38, 1,
                                                 0, MenuPoint(0, 0), lbl_3_rodata_26BCC);
            fn_80012418(m->mFrame);
            return 0;
        }
        if (id == 0x33) {
            MenuRingYesNo* m = new MenuRingYesNo(sYesNoCenter, p, MenuStackOf(menu), (MenuRingYesNoCallback)fn_3_2EF38, 1,
                                                 0, MenuPoint(0, 0), lbl_3_rodata_26C64);
            fn_80012418(m->mFrame);
            return 0;
        }
        if (id == 0x55) {
            MenuRingYesNo* m = new MenuRingYesNo(sYesNoCenter, p, MenuStackOf(menu), (MenuRingYesNoCallback)fn_3_2EF38, 1,
                                                 0, MenuPoint(0, 0), lbl_3_rodata_26C6C);
            fn_80012418(m->mFrame);
            return 0;
        }
        if (item->mFlags & 0x80) {
            fn_3_2D31C(p, item);
            return 3;
        }
        if (p->mActive49) {
            p->UseItemTechnique(p, item, 1, 0);
            return 3;
        }
        int cls = ItemTechniqueClass(id);
        if (fn_3_84C70(&cls)) {
            MenuCallbacks callbacks = {fn_3_2F24C, fn_3_2F2B8};
            void* m = fn_80013694(0x2C);
            if (m) {
                fn_3_6B458(m, p, menu->mStack, &callbacks, &cls, p);
            }
            return 0;
        }
        CCreature* target = fn_3_84CF4(&cls, p);
        p->UseItemTechnique((CControllablePlayer*)target, item, cls, 0);
        return 3;
    }
    case 2: {
        u16 itemId = item->mNetId;
        u16 id = p->mId;
        if (NetMsgBegin(0x115)) {
            NetMsgWriteU16(id);
            NetMsgWriteU16(itemId);
            NetMsgWriteS8(1);
            NetMsgEnd();
        }
        ChangeState(p, new (p) StateCCPWaitMessage);
        return 3;
    }
    case 3: {
        u16 itemId = item->mNetId;
        u16 id = p->mId;
        if (NetMsgBegin(0x115)) {
            NetMsgWriteU16(id);
            NetMsgWriteU16(itemId);
            NetMsgWriteS8(0);
            NetMsgEnd();
        }
        ChangeState(p, new (p) StateCCPWaitMessage);
        return 3;
    }
    case 4: {
        char text[0x100];
        sprintf(text, "%s\x82\xf0\x82\xb7\x82\xc4\x82\xdc\x82\xb7\x82\xa9\x81\x48", item->GetName());
        MenuRingYesNo* m = new MenuRingYesNo(sCenter, p, MenuStackOf(menu), (MenuRingYesNoCallback)fn_3_2EE3C, 1, 0,
                                             MenuPoint(0, 0), text);
        fn_80012418(m->mFrame);
        return 0;
    }
    case 5:
        if (item->mKind == 1) {
            new MenuMoney(MenuPoint(0x168, 0x8C), p, MenuStackOf(menu), &sGiveMoney, 0, p->GetMoney());
        } else {
            fn_3_2F2C0(0, p);
        }
        return 0;
    case 6:
        if (item->mKind == 1) {
            new MenuMoney(MenuPoint(0x168, 0x8C), p, MenuStackOf(menu), &sDropMoney, 0, p->GetMoney());
        } else {
            fn_3_2F3F8(0, p);
        }
        return 0;
    case 1:
        return 1;
    }
    return 0;
}

extern const char* const lbl_3_rodata_26BF8; // "%s was thrown away" (placeholder)

// An item thrown away.
struct ItemState {
    static const u8 kThrown = 2; // (placeholder)
};

// The answer to "throw it away?".
extern "C" int fn_3_2EE3C(CMyPlayer* p, int choice, MenuRingYesNo* menu) {
    CItem* item = fn_3_2E6F4(p);
    int kind = item->mId;
    switch (choice) {
    case 1: {
        char text[0x20];
        sprintf(text, lbl_3_rodata_26BF8, gItemNames[kind]);
        { FloatText* ft = &p->mFloatText; ft->ShowColored(text, gFloatTextColor); }
        u16 itemId = item->mNetId;
        u16 id = p->mId;
        if (NetMsgBegin(0x112)) {
            NetMsgWriteU16(id);
            NetMsgWriteU16(itemId);
            NetMsgEnd();
        }
        item->mState |= ItemState::kThrown;
        return 2;
    }
    case 2:
        return 2;
    }
    return 1;
}

extern const char* const lbl_3_rodata_26C60; // (placeholder)
extern const char* const lbl_3_rodata_26C68; // (placeholder)
extern "C" CCreature* fn_3_24074(CCreature* c, int condition); // (placeholder)

// Where a text window centred on the screen goes.
static inline MenuPoint PlaceCentred(const char* text) {
    MenuPoint center(320, 240);
    return MenuText::Place(center, text, 20);
}

static inline void ShowText(CMyPlayer* p, const char* text) {
    MenuPoint pos = PlaceCentred(text);
    MenuText* m = new MenuText(pos, p, PlayerMenu(p), 0, 0);
    strcpy(m->mText, text);
    int h = MenuText::TextHeight(m->mText, m->mFrame->mFontSize);
    int w = MenuText::TextWidth(m->mText, m->mFrame->mFontSize);
    ((Frame*)m->mFrame)->SetSize(w, h);
}

// The answer to "use it?".
extern "C" int fn_3_2EF38(CMyPlayer* p, int choice, MenuRingYesNo* menu) {
    switch (choice) {
    case 0:
    case 2:
        break;
    case 1: {
        CItem* item = fn_3_2E6F4(p);
        if (item) {
            if ((int)item->mId == 0x33) {
                if (p->mExp < 16000) {
                    ShowText(p, lbl_3_rodata_26C60);
                    return 1;
                }
                if (p->V68(0x68)) {
                    p->UseItemTechnique((CControllablePlayer*)fn_3_24074(p, 0x68), item, 4, 0);
                } else {
                    p->UseItemTechnique(0, item, 0x16, 0);
                }
            } else {
                if ((int)item->mId == 0x55 && p->mExp < 16000) {
                    ShowText(p, lbl_3_rodata_26C68);
                    return 1;
                }
                int cls = ItemTechniqueClass(item->mId);
                int arg = cls;
                if (fn_3_84C70(&arg)) {
                    MenuCallbacks callbacks = {fn_3_2F24C, fn_3_2F2B8};
                    void* m = fn_80013694(0x2C);
                    if (m) {
                        fn_3_6B458(m, p, menu->mStack, &callbacks, &arg, p);
                    }
                    return 1;
                }
                CCreature* target = fn_3_84CF4(&arg, p);
                p->UseItemTechnique((CControllablePlayer*)target, item, cls, 0);
                return 3;
            }
        }
        return 3;
    }
    }
    return 1;
}

// The target chosen for an item.
extern "C" int fn_3_2F24C(CMyPlayer* p, Menu* menu, CCreature* target) {
    CItem* item = fn_3_2E72C(p);
    if (item) {
        p->UseItemTechnique((CControllablePlayer*)target, item, gItemKind[item->mId].mTechniqueClass, 0);
    }
    return 3;
}

extern "C" int fn_3_2F2B8() {
    return 1;
}

class StateCCPShowGift : public ActionStateCCP {
public:
    StateCCPShowGift(CCreature* giver) {
        mGiver = giver;
        mWaiting = 0;
    }
    virtual void Update(CControllablePlayer* owner);
    virtual void Enter(CControllablePlayer* owner);
    virtual void Exit(CControllablePlayer* owner);
    virtual int GetId();

    /* 0x4 */ CCreature* mGiver;
    /* 0x8 */ s16 mTimer;
    /* 0xA */ s8 mWaiting;
};

// Gives the picked item (or an amount of money) to the creature pointed at.
extern "C" int fn_3_2F2C0(MenuMoney* menu, CMyPlayer* p) {
    int amount = 0;
    if (menu) {
        amount = menu->mStrategy.mInput.mValue;
    }
    CItem* item = fn_3_2E72C(p);
    if (!item) {
        return 1;
    }
    if ((int)item->mId == 0x77 && amount == 0) {
        return 1;
    }
    CCreature* t = p->GetData()->mHud.Target();
    u16 targetId = t ? t->mId : (u16)0xFFFF;
    u16 itemId = item->mNetId;
    u16 id = p->mId;
    if (NetMsgBegin(0x10E)) {
        NetMsgWriteU16(id);
        NetMsgWriteU16(itemId);
        NetMsgWriteS32(amount);
        NetMsgWriteU16(targetId);
        NetMsgEnd();
    }
    ChangeState(p, new (p) StateCCPShowGift(t));
    return 1;
}

// Puts the picked item (or an amount of money) into the creature pointed at.
extern "C" int fn_3_2F3F8(MenuMoney* menu, CMyPlayer* p) {
    int amount = 0;
    if (menu) {
        amount = menu->mStrategy.mInput.mValue;
    }
    CItem* item = fn_3_2E72C(p);
    if (!item) {
        return 1;
    }
    if ((int)item->mId == 0x77 && amount == 0) {
        return 1;
    }
    CCreature* t = p->GetData()->mHud.Target();
    u16 node = t ? t->mBeamNode : (u16)0xFFFF;
    u16 targetId = t ? t->mId : (u16)0xFFFF;
    if (node == 0xFFFF || targetId == 0xFFFF) {
        return 1;
    }
    u16 itemId = item->mNetId;
    u16 id = p->mId;
    if (NetMsgBegin(0x10F)) {
        NetMsgWriteU16(id);
        NetMsgWriteU16(itemId);
        NetMsgWriteS32(amount);
        NetMsgWriteU16(targetId);
        NetMsgEnd();
    }
    return 1;
}

extern "C" int fn_3_2F51C() {
    return 1;
}

class MenuBondItem;
extern "C" {
int fn_3_2F5A4(CControllablePlayer* player, MenuBondItem* menu);
void fn_3_2F69C(CControllablePlayer* player, MenuBondItem* menu);
}

// The bond item menu (MenuBondItem_Strategy.cpp, which owns its vtable,
// RTTI and destructor). This view is a plain class with the same layout, so
// this unit emits none of them: GetResult is really the class's inline
// virtual (the weak copy the link keeps is this one), and defining it as a
// virtual here made it the key function, a second strong vtable that broke
// the --link-all build.
class MenuBondItem {
public:
    typedef int (*ConfirmHandler)(CControllablePlayer* player, MenuBondItem* menu);
    typedef void (*CloseHandler)(CControllablePlayer* player, MenuBondItem* menu);
    MenuBondItem(const MenuPoint& pos, CControllablePlayer* player, MenuStack* stack, CCreature* target,
                 ConfirmHandler onConfirm, CloseHandler onClose);
    int GetResult();
    /* 0x00 */ u8 mMenu[0x10]; // the Menu base (vtable pointer and fields)
#ifdef MODULE_ALONE
    /* 0x10 */ u8 unk10[0x168]; // fewer bond entries (MenuBondItem_Strategy.cpp)
#else
    /* 0x10 */ u8 unk10[0x298];
#endif
};

// Opens the bond item menu for a bond item.
extern "C" void fn_3_2F524(CMyPlayer* p, CItem* item) {
    p->mBondMenu = (Menu*)new MenuBondItem(MenuPoint(240, 120), p, PlayerMenu(p), (CCreature*)item,
                                           fn_3_2F5A4, fn_3_2F69C);
}

class MenuBondSub : public Menu {
public:
    MenuBondSub(CCreature* owner, MenuStack* stack, void* bond);
    /* 0x10 */ u8 unk10[0x18];
};

// A bond item chosen: none (-1) starts a talk; otherwise its sub menu opens.
extern "C" int fn_3_2F5A4(CControllablePlayer* player, MenuBondItem* menu) {
    if (((Menu*)menu)->GetResult() == -1) {
        ChangeState(player, new (player) StateCCPWaitTalk(0, 1));
        StateCCPWaitTalk::sB = 0xFFFF;
        return 3;
    }
    new MenuBondSub(player, PlayerMenu(player), menu);
    return 0;
}

int MenuBondItem::GetResult() {
    return *(int*)((u8*)this + 0x10); // mStrategy.mResult
}

extern "C" void fn_3_2F69C(CControllablePlayer* player, MenuBondItem* menu) {
    CMyPlayer* p = (CMyPlayer*)player;
    p->mBondMenu = 0;
}

// The bond item menu's caller (MenuBondItem_Strategy.cpp).
class CBondPlayer : public CMyPlayer {
public:
    void UseBondItem(CControllablePlayer* player, CCreature* target, u16 item);
};

void CBondPlayer::UseBondItem(CControllablePlayer* player, CCreature* target, u16 item) {
    ((CMyPlayer*)player)->UseItemTechnique(player, (CItem*)target, 1, item);
}

class MenuBackpackFeatImbibeItem : public Menu {
public:
    MenuBackpackFeatImbibeItem(const MenuPoint& pos, BackpackOwner* owner, MenuStack* stack, const MenuGrid* grid);

    /* 0x10 */ u8 unk10[0x34 - 0x10]; // the strategy (see its unit)
};
class MenuBackpackFeatDuplicateItem : public Menu {
public:
    MenuBackpackFeatDuplicateItem(const MenuPoint& pos, BackpackOwner* owner, MenuStack* stack,
                                  const MenuGrid* grid);

    /* 0x10 */ u8 unk10[0x34 - 0x10]; // the strategy (see its unit)
};

// Opens the backpack to imbibe an item (the imbibe feat).
extern "C" void fn_3_2F6D8(CMyPlayer* p) {
    MenuGrid grid = {((Backpack*)p->mBag)->mList.mCount, 0x14, 0xEC, 0x124, 0xC, 1};
    new MenuBackpackFeatImbibeItem(MenuPoint(20, 0x56), (BackpackOwner*)p, PlayerMenu(p), &grid);
}

// Sends the imbibe feat on an item.
int ImbibeItem(BackpackOwner* owner, Item* item) {
    if (!item) {
        while (true) {
        }
    }
    const u16 id = owner->mId;
    u16 target = id;
    u32 itemId = item->mNetId;
    if (NetMsgBegin(0x14B)) {
        NetMsgWriteU16(id);
        NetMsgWriteU8(0x26);
        NetMsgWriteU16(1);
        NetMsgWriteU16(target);
        NetMsgWriteU32(itemId);
        NetMsgEnd();
    }
    ChangeState((CControllablePlayer*)owner, new ((CControllablePlayer*)owner) StateCCPWaitMessage);
    return 3;
}

// Opens the backpack to duplicate an item (the duplicate feat).
extern "C" void fn_3_2F828(CMyPlayer* p) {
    MenuGrid grid = {((Backpack*)p->mBag)->mList.mCount, 0x14, 0xEC, 0x124, 0xC, 1};
    new MenuBackpackFeatDuplicateItem(MenuPoint(20, 0x56), (BackpackOwner*)p, PlayerMenu(p), &grid);
}

extern "C" void fn_8001B56C(int value, char* out); // formats a number (main.dol)
extern const char* const lbl_3_rodata_26B04;       // "duplicate for %s?" (placeholder)
extern "C" int fn_3_2F998(void* user, int choice);

// Asks before duplicating an item (for twice its price).
int DuplicateItem(BackpackOwner* owner, Item* item, Menu* menu) {
    ((CMyPlayer*)owner)->mDuplicated = item->mNetId;
    char text[0x64];
    char price[0x64];
    fn_8001B56C(*(const u16*)&gItemKind[item->mId] * 2, price);
    sprintf(text, lbl_3_rodata_26B04, price);
    if (strlen(text) >= 100) {
        while (true) {
        }
    }
    MenuRingYesNo* m = new MenuRingYesNo(sYesNoCenter, owner, MenuStackOf(menu), (MenuRingYesNoCallback)fn_3_2F998, 1, 0,
                                         MenuPoint(0, 0), text);
    fn_80012418(m->mFrame);
    return 0;
}

// The answer to "duplicate it?".
extern "C" int fn_3_2F998(void* user, int choice) {
    if (choice == 1) {
        CMyPlayer* p = (CMyPlayer*)gLocalPlayer;
        const u16 id = p->mId;
        u32 item = p->mDuplicated;
        u16 target = id;
        if (NetMsgBegin(0x14B)) {
            NetMsgWriteU16(id);
            NetMsgWriteU8(0x27);
            NetMsgWriteU16(1);
            NetMsgWriteU16(target);
            NetMsgWriteU32(item);
            NetMsgEnd();
        }
        ChangeState(p, new (p) StateCCPWaitMessage);
        return 3;
    }
    return 1;
}

static inline void SendShopReply(u16 id, int value) {
    if (NetMsgBegin(0x11F)) {
        NetMsgWriteU16(id);
        NetMsgWriteS32(value);
        NetMsgEnd();
    }
}

// The shop's ring menu callback: cancelled (-1) or closed (-2).
extern "C" int fn_3_2FA68(CMyPlayer* p, Menu* menu, int choice) {
    switch (choice) {
    case -1:
        SendShopReply(p->mId, -1);
        break;
    case -2:
        SendShopReply(p->mId, -3);
        break;
    }
    return 1;
}

extern "C" int fn_3_2FAFC(CMyPlayer* p, int choice) {
    int reply;
    if (choice == 1) {
        reply = 1;
    } else if (choice == 2) {
        reply = 0;
    } else if (choice == 0) {
        reply = -1;
    } else {
        reply = -3;
    }
    SendShopReply(p->mId, reply);
    return 1;
}

extern "C" int fn_3_2FB88(MenuMoney* menu, CMyPlayer* p) {
    int amount = menu->mStrategy.mInput.mValue;
    u16 id = p->mId;
    SendShopReply(id, amount);
    return 1;
}

extern "C" int fn_3_2FBE4(Menu* menu, CMyPlayer* p) {
    int amount = *(int*)((u8*)menu + 0x10);
    u16 id = p->mId;
    SendShopReply(id, amount);
    return 1;
}

extern "C" int fn_3_2FC40(CMyPlayer* p, int choice) {
    int reply;
    switch (choice) {
    case -1:
        reply = -1;
        break;
    case -3:
        reply = -3;
        break;
    default:
        reply = 0;
        break;
    }
    SendShopReply(p->mId, reply);
    return 1;
}

extern "C" int fn_3_2FCCC(MenuNumber* menu, CMyPlayer* p) {
    int amount = menu->mStrategy.mInput.mValue;
    u16 id = p->mId;
    SendShopReply(id, amount);
    return 1;
}

extern "C" int fn_3_2FD28(Menu* menu, CMyPlayer* p) {
    SendShopReply(p->mId, 0xFA0A1EFF);
    return 1;
}

void BuyItems(BackpackOwner* owner, u8 count, u16* ids, int total) {
    u16 id = owner->mId;
    if (NetMsgBegin(0x124)) {
        NetMsgWriteU16(id);
        s8 n = count;
        NetMsgWriteS8(n);
        NetMsgWriteU16Array(ids, n);
        NetMsgWriteS32(total);
        NetMsgEnd();
    }
}

void SellItems(BackpackOwner* owner, u8 count, u16* ids, int total) {
    u16 id = owner->mId;
    if (NetMsgBegin(0x125)) {
        NetMsgWriteU16(id);
        s8 n = count;
        NetMsgWriteS8(n);
        NetMsgWriteU16Array(ids, n);
        NetMsgWriteS32(total);
        NetMsgEnd();
    }
}

void BackOutOfShop(BackpackOwner* owner) {
    SendShopReply(owner->mId, -1);
}

void LeaveShop(BackpackOwner* owner) {
    SendShopReply(owner->mId, -3);
}

#ifdef MODULE_ALONE
// Offline shop messages (placeholder names).
extern "C" void fn_2_4B4FC(BackpackOwner* owner, int a) {
    u16 id = owner->mId;
    if (NetMsgBegin(0x126)) {
        NetMsgWriteU16(id);
        NetMsgWriteU8(a);
        NetMsgEnd();
    }
}

extern "C" void fn_2_4B554(BackpackOwner* owner, int a) {
    u16 id = owner->mId;
    if (NetMsgBegin(0x127)) {
        NetMsgWriteU16(id);
        NetMsgWriteU8(a);
        NetMsgEnd();
    }
}

extern "C" void fn_2_4B5AC(BackpackOwner* owner, int a) {
    u16 id = owner->mId;
    if (NetMsgBegin(0x128)) {
        NetMsgWriteU16(id);
        NetMsgWriteS32(a);
        NetMsgEnd();
    }
}
#endif

extern "C" void fn_3_2FF04(BackpackOwner* owner) {
    SendShopReply(owner->mId, -1);
}

extern "C" void fn_3_2FF50(BackpackOwner* owner) {
    SendShopReply(owner->mId, -1);
}

extern "C" void fn_3_2FF9C(BackpackOwner* owner) {
    SendShopReply(owner->mId, -3);
}

// The shortcuts while the HP is zero.
static MenuItemRing* sHPZeroShortcuts[7] = {
    (MenuItemRing*)&gMenuPartB, (MenuItemRing*)&gMenuPartD, (MenuItemRing*)&gMenuPartF,
    (MenuItemRing*)&gMenuPartA, (MenuItemRing*)&gMenuPartC, (MenuItemRing*)&gMenuPartE,
    (MenuItemRing*)&gMenuPartG,
};

// Runs a shortcut whose button is pressed, with the HP at zero.
u8 CMyPlayer::OnHPZero() {
    for (u32 i = 0; i < 7; i++) {
        MenuItemRing* item = sHPZeroShortcuts[i];
        u32 mask = item->m0;
        if (PadButtonsHeld(PadOf(this), mask) && strlen(item->GetLabel(this)) && (u8)item->IsEnabled(this)) {
            CancelInput();
            SetControl(0, 0, 0, 0);
            fn_80029D18(20);
            item->Run(this, 0);
            return 1;
        }
    }
    if (SHORTCUT_LAST_OK PadButton12Held(PadOf(this)) && fn_3_69F90()) {
        CancelInput();
        SetControl(0, 0, 0, 0);
        fn_80029D18(20);
        return 1;
    }
    return 0;
}

extern "C" void fn_3_301B4(CMyPlayer* p) {
    u16 id = p->mId;
    if (NetMsgBegin(0x114)) {
        NetMsgWriteU16(id);
        NetMsgEnd();
    }
    ChangeState(p, new (p) StateCCPWaitMessage);
}

// The camera's look-at point (CameraFollow+0xD8).
static inline f32* LookAt(CameraFollow* f) {
    return (f32*)((u8*)f + 0xD8);
}

// Points the camera at the player.
#pragma push
#pragma opt_propagation off
extern "C" void fn_3_30244(CMyPlayer* p) {
    Camera* cam = &gCamera;
    f32 z = p->mPos.y;
    Vec3 pos = p->GetPosition();
    Vec3 to(p->mPos.x, pos.y, z);
    if (cam->mFollow.mCur.mMode != 3) {
        f32* at = LookAt(&cam->mFollow);
        at[0] = to.x;
        at[1] = to.y;
        at[2] = to.z;
    }
}
#pragma pop

// A screen layer (main.dol fades.cpp).
struct ScreenLayer {
    /* 0x00 */ int mType;
    /* 0x04 */ int mGroup;
    /* 0x08 */ u8 unk8[0x24];
};
extern "C" {
extern ScreenLayer lbl_804605AC[4];
Color* fn_80030D2C(int layer);                              // the layer's color
void fn_80031090(int layer, const Color* to, s16 duration); // fades the layer to a color
void fn_3_9D98C(void* object);                              // (placeholder)
}
void UpdateFieldShown(); // FieldShown.cpp
extern "C" {
void fn_3_17478(CameraFollow* follow);                      // (placeholder)
void fn_3_17074(CameraField* field, f32 height);            // (placeholder)
}

static inline u8 SameColor(const Color& a, const Color& b) {
    u8 same = 0;
    if (a.r == b.r && a.g == b.g && a.b == b.b && a.a == b.a) {
        same = 1;
    }
    return same;
}

// The camera and the screen tint (darker while the player is inactive).
#pragma push
#pragma optimization_level 2
extern "C" void fn_3_302BC(CMyPlayer* p) {
    p->mModel->Position();
    CameraFollow* f = &gCamera.mFollow;
    CCreature* followed = f->mFollowed;
    if (followed) {
        f32 z = followed->mModel->Position().z;
        AppearanceCCreature* model = followed->mModel;
        f32 ground = p->GroundHeight();
        f32 y = model->Position().y - ground;
        f32 x = followed->mModel->Position().x;
        if (f->mCur.mMode != 3) {
            f32* at = LookAt(f);
            at[0] = x;
            at[1] = y;
            at[2] = z;
        }
    } else if ((u8)f->mCur.mMode != 3 && (u8)f->mCur.mMode != 2) {
        Vec3 pos = p->GetPosition();
        f32 x = pos.x;
        f32 y = pos.y;
        f32 z = pos.z;
        f32 ground = p->GroundHeight();
        if (f->mCur.mMode != 3) {
            f32* at = LookAt(f);
            at[0] = x;
            at[1] = y - ground;
            at[2] = z;
        }
    }
    fn_3_9D98C(&p->unk72C);
    fn_3_17478(f);
    if (!f->mOverride) {
        f32 height = f->mRoll;
        fn_3_17074(gCamera.GetField(), height);
    }
    UpdateFieldShown();
    if (lbl_804605AC[2].mType != 6) {
        // Copy-constructed colours are copied as words in the original.
        Color cur;
        *(u32*)&cur = *(const u32*)fn_80030D2C(2);
        if (p->mActive49) {
            Color to;
            *(u32*)&to = *(const u32*)&Color(0, 0, 0, 0xA0);
            if (!SameColor(to, cur)) {
                lbl_804605AC[2].mGroup = 1;
                fn_80031090(2, &to, 10);
            }
        } else {
            Color to;
            *(u32*)&to = *(const u32*)&Color(0, 0, 0, 0);
            if (!SameColor(to, cur)) {
                lbl_804605AC[2].mGroup = 1;
                fn_80031090(2, &to, 10);
            }
        }
    }
}
#pragma pop

extern "C" {
const u16* fn_8001C28C(); // the text typed so far (main.dol)
u32 fn_3_B9C0(Balloon* b); // its line count (Balloon.cpp)
}

// The chat line typed so far (n characters with the terminator).
static inline void SendChatLine(CMyPlayer* p, s16 n, u16* buf) {
    u16 id = p->mId;
    if (NetMsgBegin(0x141)) {
        NetMsgWriteU16(id);
        NetMsgWriteS16(n);
        NetMsgWriteU16Array(buf, n);
        NetMsgEnd();
    }
}

// Every 90 frames while typing, sends the text typed so far (or that the
// keyboard is open or closed).
#pragma push
#pragma opt_propagation off
extern "C" void fn_3_30580(CMyPlayer* p) {
    if (!lbl_804D6DA4) {
        return;
    }
    if (--p->m6FB != 0) {
        return;
    }
    const u16* text = fn_8001C28C();
    if (text && p->GetBalloon()->unk104) {
        u16 buf[0x15];
        int n = 0;
        int i;
        for (i = 0; text[i]; n++, i++) {
            u16 c = text[i];
            if (c == 0x8140) {
                c = 0x20;
            } else if (p->mCondition.IsSealed(c)) {
                c = 0x817E;
            }
            buf[i] = c;
        }
        buf[i] = 0;
        n++;
        SendChatLine(p, n, buf);
    } else if (p->GetBalloon()->unk104) {
        Balloon* b = p->GetBalloon();
        u8 open = 0;
        if (b->unk104 && fn_3_B9C0(b) == 0) {
            open = 1;
        }
        if (open) {
            SendPlayerMsg(p, 0x13D);
        }
    } else {
        SendPlayerMsg(p, 0x142);
    }
    p->m6FB = 90;
}
#pragma pop

// The host's backpack message (placeholder names).
struct BackpackMsg {
    /* 0x00 */ u8 unk0[2];
    /* 0x02 */ u16 mBagId;
    /* 0x04 */ int mMoney;
    /* 0x08 */ u8 mCount;
    /* 0x09 */ u8 unk9;
    /* 0x0A */ u16 mNetIds[14];
    /* 0x26 */ u16 mIds[14];
    /* 0x42 */ u8 mStates[14];
};

extern "C" {
Item* fn_3_5B640(u16 netId, u16 id); // creates an item (placeholder)
}
void SortItems(const ItemList* list); // (Item.cpp)
CItem* FindItem(u16 id);              // (placeholder)

// The backpack, as the host sends it.
extern "C" void fn_3_30720(CMyPlayer* p, const BackpackMsg* msg) {
    if (p->mBag) {
        delete (CItem*)p->mBag;
        p->mBag = 0;
    }
    p->mBag = (PlayerBag*)new CBackpack(msg->mBagId, 0);
    int count = msg->mCount;
    for (int i = 0; i < count; i++) {
        const u16* id = &msg->mIds[i];
        Item* item = fn_3_5B640(msg->mNetIds[i], *id);
        if (!item) {
            while (true) {
            }
        }
        if ((int)*id == 0x77) {
            p->mMoney = (CMoneyItem*)item;
            fn_3_2C544(p, msg->mMoney);
        }
        item->mState = msg->mStates[i];
        ItemListAdd(&((Backpack*)p->mBag)->mList, item);
        if (item->mState & 1) {
            ((CEquipment*)item)->Equip(p, 1);
        }
    }
    if (((u8*)p->GetStatus())[0xB] == 0x21) {
        for (int i = 0; i < 3; i++) {
            ((AppearanceCPlayer*)p->mModel)->SetSlotTimer(i, 0);
        }
    }
}

extern "C" void fn_3_3087C(CMyPlayer* p) {
    SortItems(&((Backpack*)p->mBag)->mList);
    if (p->mBagObserver) {
        p->mBagObserver->OnChanged();
    }
}

extern "C" void fn_3_308CC(CMyPlayer* p, const u16* msg) {
    CItem* item = FindItem(msg[1]);
    if (item) {
        ItemListMoveToSecond(&((Backpack*)p->mBag)->mList, item);
        if (p->mBagObserver) {
            p->mBagObserver->OnChanged();
        }
    }
}

extern "C" void fn_3_30934(CMyPlayer* p, const u8* msg) {
    if (!msg[2]) {
        p->ReturnToNormal();
    }
}

// The talk window (CMyPlayer+0x788; MenuTalk*.cpp). Placeholder names.
extern "C" {
void fn_8001878C(mpsStream* s, void* out, u32 size); // reads bytes (main.dol)
void fn_3_6F2E8(void* window, const MenuPoint* pos, CMyPlayer* user, void* stack, int a, int length,
                const char* text, u8 b);              // opens it
void fn_3_6F5D8(void* window, int a, int b, const char* text); // its caption
void fn_3_6F614(void* window, int frames, int a);              // its time-out
void fn_3_6F644(void* window, s16 a, s16 b, const void* c);    // (placeholder)
void fn_3_6F6AC(void* window);                                 // closes it
}

static char sTalkText[0x7D0];
static char sTalkCaption[0x7C];

// Opens the talk window with the host's text.
extern "C" void fn_3_30960(CMyPlayer* p, mpsStream* s) {
    u16 id;
    f32 timeout;
    u32 x;
    u32 y;
    u8 b;
    u32 a;
    u32 length;
    s->ReadU16(&id);
    s->ReadU32((u32*)&timeout);
    s->ReadU32(&x);
    s->ReadU32(&y);
    s->ReadU8(&b);
    s->ReadU32(&a);
    s->ReadU32(&length);
    fn_8001878C(s, sTalkText, length);
    int captionLength;
    u32 c;
    u32 d;
    s->ReadU32(&c);
    s->ReadU32(&d);
    s->ReadU32((u32*)&captionLength);
    if (captionLength) {
        fn_8001878C(s, sTalkCaption, captionLength);
    }
    void* stack = p->mRemoteMenu;
    MenuPoint pos;
    pos.x = x;
    pos.y = y;
    fn_3_6F2E8(p->m788, &pos, p, stack, a, length, sTalkText, b);
    if (captionLength) {
        fn_3_6F5D8(p->m788, c, d, sTalkCaption);
    }
    if (timeout > 0.0f) {
        fn_3_6F614(p->m788, (int)(30.0f * timeout), 1);
    } else if (lbl_804D6DA4) {
        fn_3_6F614(p->m788, 300, 0);
    }
}

// An entry of the host's ring menus: a line of text.
class MIRingAme : public MenuItemRing {
public:
    MIRingAme() : mIndex(0) {}
    virtual const char* GetLabel(void* user);
    virtual int Run(void* user, Menu* menu);

    /* 0x08 */ char mText[0x20];
    /* 0x28 */ int mIndex;
};

static MenuLayout sTextRingLayout = {{0, 0, 0, 0, 0, 0, 0, 0}, (void*)fn_3_2FA68, 96.0f};

// Opens a ring menu of the host's lines.
// The ring's radius is a MAX of an expression: it is evaluated twice, which
// gives the original's branch shape.
#ifndef MAX
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#endif

extern "C" void fn_3_30AF4(CMyPlayer* p, mpsStream* s) {
    u16 id;
    u32 x;
    u32 y;
    u8 captionLength;
    char caption[0x7C];
    u32 ox;
    u32 oy;
    u8 dir;
    u32 length;
    char lines[0x7D0];
    s->ReadU16(&id);
    s->ReadU32(&x);
    s->ReadU32(&y);
    s->ReadU8(&captionLength);
    fn_8001878C(s, caption, captionLength);
    s->ReadU32(&ox);
    s->ReadU32(&oy);
    s->ReadU8(&dir);
    s->ReadU32(&length);
    fn_8001878C(s, lines, length);
    static MIRingAme sItems[8];
    const char* line = lines;
    u32 widest = 0;
    for (u32 i = 0; i < 8; i++) {
        u32 n = strlen(line);
        if (widest < n) {
            widest = n;
        }
        MIRingAme* item = &sItems[i];
        sTextRingLayout.mItems[i] = item;
        item->mIndex = i;
        if (strlen(line) + 1 > 0x20) {
            while (true) {
            }
        }
        strcpy(item->mText, line);
        line += n + 1;
    }
    sTextRingLayout.mRadius = MAX(16.0f + (f32)(widest * 10), 96.0f);
    MenuRing* m = new MenuRing(MenuPoint(x, y), p, PlayerRemoteMenu(p), &sTextRingLayout, dir, 1, MenuPoint(ox, oy), caption);
    if (lbl_804D6DA4) {
        m->SetTimeout(300, 0);
    }
}

extern "C" void fn_3_32234(CMyPlayer* p);

extern "C" void fn_3_30D64(CMyPlayer* a) {
    fn_3_32234(a);
}

extern "C" int fn_3_2FAFC(CMyPlayer* p, int choice);
static char sQuestion[0x3C4];
static const char* sQuestions[1] = {sQuestion};

// The host's yes/no question.
struct QuestionMsg {
    /* 0x00 */ u8 unk0[2];
    /* 0x02 */ s16 mX;
    /* 0x04 */ s16 mY;
    /* 0x06 */ u8 unk6[2];
    /* 0x08 */ int mLength;
    /* 0x0C */ char mText[1];
};

extern "C" void fn_3_30D84(CMyPlayer* p, const QuestionMsg* msg) {
    strncpy(sQuestion, msg->mText, msg->mLength);
    sQuestion[msg->mLength] = 0;
    MenuPoint pos(msg->mX, msg->mY);
    MenuYesNo* m = new MenuYesNo(pos, p, PlayerRemoteMenu(p), (MenuYesNoCallback)fn_3_2FAFC, 1, sQuestions, 1, 1);
    if (lbl_804D6DA4) {
        m->SetTimeout(300, 0);
    }
}

// The host's position message.
struct PosMsg {
    /* 0x00 */ u8 unk0[2];
    /* 0x02 */ s16 mX;
    /* 0x04 */ s16 mY;
};

extern "C" {
int fn_3_2FB88(MenuMoney* menu, CMyPlayer* p);
int fn_3_2FBE4(Menu* menu, CMyPlayer* p);
}
static MoneySpec sShopMoney = {0x10, 8, (int (*)(MenuMoney*, CMyPlayer*))fn_3_2FB88, (int (*)())fn_3_2FBE4};

// Asks the player for an amount of money.
extern "C" void fn_3_30E58(CMyPlayer* p, const PosMsg* msg) {
    MenuMoney* m = new MenuMoney(MenuPoint(msg->mX, msg->mY), p, PlayerRemoteMenu(p), &sShopMoney, 0, p->GetMoney());
    if (lbl_804D6DA4) {
        m->SetTimeout(300, 0);
    }
}

class MenuShopBuy : public Menu {
public:
    MenuShopBuy(BackpackOwner* owner, MenuStack* stack, s8 count, const u16* ids, const int* prices, int max);
    /* 0x10 */ u8 unk10[0x90];
};
class MenuShopSell : public Menu {
public:
    MenuShopSell(BackpackOwner* owner, MenuStack* stack);
    /* 0x10 */ u8 unk10[0x4C];
};
class MenuMasterTechList : public Menu {
public:
    typedef void (*Handler)(void* user);
    MenuMasterTechList(void* user, MenuStack* stack, int count, const u8* ids, Handler onConfirm, Handler onCancel,
                       Handler onClose);
    /* 0x10 */ u8 unk10[0x50];
};


// The shop's goods.
struct ShopMsg {
    /* 0x00 */ u8 unk0[2];
    /* 0x02 */ s8 mCount;
    /* 0x03 */ u8 unk3;
    /* 0x04 */ u16 mIds[16];
    /* 0x24 */ int mPrices[16];
};

extern "C" void fn_3_30F00(CMyPlayer* p, const ShopMsg* msg) {
    Menu* m = new MenuShopBuy((BackpackOwner*)p, (MenuStack*)p->mRemoteMenu, msg->mCount, msg->mIds, msg->mPrices,
                              (u8)ItemListFree(&((Backpack*)p->mBag)->mList));
    if (lbl_804D6DA4) {
        m->SetTimeout(300, 0);
    }
}

extern "C" void fn_3_30F9C(CMyPlayer* p) {
    Menu* m = new MenuShopSell((BackpackOwner*)p, PlayerRemoteMenu(p));
    if (lbl_804D6DA4) {
        m->SetTimeout(300, 0);
    }
}

// The techniques a master teaches.
struct MasterMsg {
    /* 0x00 */ u8 unk0[4];
    /* 0x04 */ int mCount;
    /* 0x08 */ u8 mIds[1];
};

extern "C" {
void fn_3_2FF04(BackpackOwner* owner);
void fn_3_2FF50(BackpackOwner* owner);
void fn_3_2FF9C(BackpackOwner* owner);
}

extern "C" void fn_3_31004(CMyPlayer* p, const MasterMsg* msg) {
    Menu* m = new MenuMasterTechList(p, PlayerRemoteMenu(p), msg->mCount, msg->mIds,
                                     (MenuMasterTechList::Handler)fn_3_2FF04, (MenuMasterTechList::Handler)fn_3_2FF50,
                                     (MenuMasterTechList::Handler)fn_3_2FF9C);
    if (lbl_804D6DA4) {
        m->SetTimeout(300, 0);
    }
}

typedef void (*TextEntryCallback)(void* context);
void TextEntryOpen(const MenuPoint* pos, const u8* port, TextEntryCallback callback, void* context,
                   const char* caption, char* buffer, int maxLength, const char* text, int a);
void TextEntryClose();
void TextEntrySetCancel(int a, int b);

static char sEntered[0x44];

// The text typed for the host.
extern "C" void fn_3_31098(CMyPlayer* p) {
    TextEntryClose();
    int length = strlen(sEntered);
    u16 id = p->mId;
    if (NetMsgBegin(0x120)) {
        NetMsgWriteU16(id);
        NetMsgWriteS32(length);
        NetMsgWriteData(sEntered, length);
        NetMsgEnd();
    }
}

// The host's number input.
struct NumberMsg {
    /* 0x00 */ u8 unk0[2];
    /* 0x02 */ s16 mX;
    /* 0x04 */ s16 mY;
    /* 0x06 */ u8 unk6[2];
    /* 0x08 */ int mMin;
    /* 0x0C */ int mMax;
    /* 0x10 */ int mValue;
};

// A number input's description (placeholder names).

extern "C" {
int fn_3_2FCCC(MenuNumber* menu, CMyPlayer* p);
int fn_3_2FD28(Menu* menu, CMyPlayer* p);
}
static NumberSpec sNumber = {0x10, 4, (int)0xFA0A1F01, 99999999, 0, 8, fn_3_2FCCC, fn_3_2FD28};

static inline int Digits(int n) {
    if (n == 0) {
        return 1;
    }
    f32 l = log10((f32)(n < 0 ? -n : n));
    return (int)l + 1;
}

extern "C" void fn_3_31114(CMyPlayer* p, const NumberMsg* msg) {
    int digits = Digits(msg->mMin);
    int maxDigits = Digits(msg->mMax);
    if (digits < maxDigits) {
        digits = maxDigits;
    }
    sNumber.mDigits = digits;
    sNumber.mMin = msg->mMin;
    sNumber.mMax = msg->mMax;
    sNumber.mWidth = (u32)(digits + 1) / 2;
    sNumber.mValue = msg->mValue;
    Menu* m = new MenuNumber(MenuPoint(msg->mX, msg->mY), p, PlayerRemoteMenu(p), &sNumber);
    if (lbl_804D6DA4) {
        m->SetTimeout(300, 0);
    }
}

// The host's text entry.
struct EntryMsg {
    /* 0x00 */ u8 unk0[4];
    /* 0x04 */ f32 mTimeout;
    /* 0x08 */ s16 mX;
    /* 0x0A */ s16 mY;
    /* 0x0C */ int mMaxLength;
    /* 0x10 */ u8 unk10[4];
    /* 0x14 */ char mCaption[0x80];
    /* 0x94 */ char mText[0x3D];
    /* 0xD1 */ u8 mA;
};

extern "C" void fn_3_31290(CMyPlayer* p, const EntryMsg* msg) {
    MenuPoint pos(msg->mX, msg->mY);
    PlayerPad pad = *(PlayerPad*)((u8*)p->mRemoteMenu + 0x7C);
    TextEntryOpen(&pos, (const u8*)&pad, (TextEntryCallback)fn_3_31098, p, msg->mCaption, sEntered, msg->mMaxLength,
                  msg->mText, msg->mA);
    if (msg->mTimeout > 0.0f) {
        TextEntrySetCancel((int)(30.0f * msg->mTimeout), 1);
    } else if (lbl_804D6DA4) {
        TextEntrySetCancel(300, 0);
    }
}

extern "C" void fn_3_31364(CMyPlayer* p, const PosMsg* msg) {
    fn_3_6F644(p->m788, msg->mX, msg->mY, (const u8*)msg + 0xC);
}

extern "C" void fn_3_31398(CMyPlayer* p) {
    fn_3_6F6AC(p->m788);
}

// The host's message window.
struct TextMsg {
    /* 0x00 */ u8 unk0[2];
    /* 0x02 */ s16 mX; // negative: centred
    /* 0x04 */ s16 mY;
    /* 0x06 */ u8 unk6[6];
    /* 0x0C */ char mText[1];
};

extern "C" int fn_3_2FC40(CMyPlayer* p, int choice);

extern "C" void fn_3_313BC(CMyPlayer* p, const TextMsg* msg) {
    MenuPoint pos = PlaceCentred(msg->mText);
    if (msg->mX >= 0) {
        pos.x = msg->mX;
    }
    if (msg->mY >= 0) {
        pos.y = msg->mY;
    }
    MenuText* m = new MenuText(pos, p, PlayerRemoteMenu(p), (MenuText::Callback)fn_3_2FC40, 5);
    if (!m) {
        while (true) {
        }
    }
    if (m) {
        strcpy(m->mText, msg->mText);
        int h = MenuText::TextHeight(m->mText, m->mFrame->mFontSize);
        int w = MenuText::TextWidth(m->mText, m->mFrame->mFontSize);
        ((Frame*)m->mFrame)->SetSize(w, h);
        if (lbl_804D6DA4) {
            m->SetTimeout(600, 0);
        }
    }
}

// The map menu (MenuMap_Strategy.cpp).
class MenuMap : public Menu {
public:
    MenuMap(void* user, MenuStack* stack, s16 x, s16 y, int (*callback)(void* user, int result));

    /* 0x10 */ u8 mStrategy[0x18];
};

extern "C" void fn_3_314E8(CMyPlayer* p, const PosMsg* msg) {
    Menu* m = new MenuMap(p, PlayerMenu(p), msg->mX, msg->mY, (int (*)(void*, int))fn_3_2FC40);
    if (!m) {
        while (true) {
        }
    }
    if (m && lbl_804D6DA4) {
        m->SetTimeout(900, 0);
    }
}

#include "game/BitArray.h"

extern BitArray<15> lbl_804D6DF4; // (main.dol)
extern BitArray<60> lbl_804D6DE8; // (main.dol)
extern BitArray<60> lbl_804D6DE0; // (main.dol)

// Sets a flag after checking it (the setter checks again).
template <int N>
static inline void SetFlag(BitArray<N>& flags, u32 i) {
    if (i >= N) {
        while (true) {
        }
    }
    flags.Set(i, 1);
}

extern "C" void fn_3_3157C(CMyPlayer* p, const u8* msg) {
    SetFlag(lbl_804D6DF4, msg[2]);
}

extern "C" void fn_3_315BC(CMyPlayer* p, const u8* msg) {
    u8 i = msg[2];
    SetFlag(lbl_804D6DE8, i);
    lbl_804D6DE0.Set(i, 1);
}

#ifdef MODULE_ALONE
// Offline menus (placeholder names).
extern "C" {
void* fn_2_87BAC(void* menu, void* stack, CMyPlayer* p);
void* fn_2_884F8(void* menu, void* stack, CMyPlayer* p);
void* fn_2_88F0C(void* menu, void* stack, CMyPlayer* p);
}

extern "C" void fn_3_31618(CMyPlayer* p) {
    void* m = fn_80013694(0x64);
    if (m) {
        fn_2_87BAC(m, p->mRemoteMenu, p);
    }
}

extern "C" void fn_3_3161C(CMyPlayer* p) {
    void* m = fn_80013694(0x64);
    if (m) {
        fn_2_884F8(m, p->mRemoteMenu, p);
    }
}

extern "C" void fn_3_31620(CMyPlayer* p) {
    void* m = fn_80013694(0x84);
    if (m) {
        fn_2_88F0C(m, p->mRemoteMenu, p);
    }
}
#else
extern "C" void fn_3_31618() {}

extern "C" void fn_3_3161C() {}

extern "C" void fn_3_31620() {}
#endif

extern "C" s8 lbl_3_bss_5B78A;  // (placeholder)
extern u8 lbl_3_data_1452C;     // the draw setup flag (TaskDrawManager.cpp)

extern "C" void fn_3_31624(CMyPlayer* p, const u8* msg) {
    u8 on = 0;
    if (((const s8*)msg)[2] && !lbl_3_bss_5B78A) {
        on = 1;
    }
    lbl_3_data_1452C = on;
}

// An item the host gives the player.
struct NewItemMsg {
    /* 0x0 */ u8 unk0[2];
    /* 0x2 */ u16 mNetId;
    /* 0x4 */ u16 mId;
    /* 0x6 */ u8 mState;
};

extern "C" void fn_3_31654(CMyPlayer* p, const NewItemMsg* msg) {
    Item* item = fn_3_5B640(msg->mNetId, msg->mId);
    if (!item) {
        while (true) {
        }
    }
    if (item) {
        item->mState = msg->mState;
        ItemListAdd(&((Backpack*)p->mBag)->mList, item);
        if (p->mBagObserver) {
            p->mBagObserver->OnChanged();
        }
    }
}

extern const char* const lbl_3_rodata_26BD0; // (placeholder)

// The host's answer to equipping.
struct EquipMsg {
    /* 0x0 */ u8 unk0[2];
    /* 0x2 */ u16 mNetId;
    /* 0x4 */ s8 mOk;
};

extern "C" void fn_3_316D8(CMyPlayer* p, const EquipMsg* msg) {
    if (msg->mOk) {
        CItem* item = FindItem(msg->mNetId);
        if (item) {
            fn_3_2D080(p, item);
        }
    } else {
        CItem* item = FindItem(msg->mNetId);
        if (item) {
            item->mState &= ~2;
        }
        fn_8000C728(lbl_804D6FB8, lbl_3_rodata_26BD0, 1);
    }
}

extern "C" void fn_3_5BAF8(Backpack* bag); // (placeholder)

extern "C" void fn_3_31764(CMyPlayer* p) {
    fn_3_5BAF8((Backpack*)p->mBag);
    if (p->mBagObserver) {
        p->mBagObserver->OnChanged();
    }
}

struct MoneyMsg {
    /* 0x0 */ u8 unk0[4];
    /* 0x4 */ int mAmount;
};

extern "C" void fn_3_317B0(CMyPlayer* p, const MoneyMsg* msg) {
    fn_3_2C544(p, msg->mAmount);
}

class StateCCPEvent : public ActionStateCCP {
public:
    StateCCPEvent(u16 event, u8 skippable) : mEvent(event), mSkippable(skippable), unk7(0), mMessage(10) {
        if (skippable && !event) {
            while (true) {
            }
        }
    }
    virtual void Update(CControllablePlayer* owner);
    virtual void Enter(CControllablePlayer* owner);
    virtual void Exit(CControllablePlayer* owner);
    virtual int GetId();
    void SetSkippable(u8 a);

    /* 0x4 */ u16 mEvent;
    /* 0x6 */ u8 mSkippable;
    /* 0x7 */ u8 unk7;
    /* 0x8 */ u8 mKeepCamera;
    /* 0xC */ u32 mMessage;
};

struct EventMsg {
    /* 0x0 */ u8 unk0[2];
    /* 0x2 */ u16 mEvent;
    /* 0x4 */ s8 mSkippable;
};

extern "C" void fn_3_317D4(CMyPlayer* p, const EventMsg* msg) {
    ChangeState(p, new (p) StateCCPEvent(msg->mEvent, msg->mSkippable != 0));
}

extern "C" void fn_3_31888(CMyPlayer* p) {
    p->ReturnToNormal();
}

extern "C" void fn_3_318A8(CMyPlayer* p, const u8* msg) {
    if (p->GetInputMode() == 7) {
        ((StateCCPEvent*)p->mStates.Get())->SetSkippable(((const s8*)msg)[2] != 0);
    }
}

extern "C" void fn_3_31914(CMyPlayer* p, const u8* msg) {
    if (p->GetInputMode() == 7) {
        u8 on = ((const s8*)msg)[2] != 0;
        ((StateCCPEvent*)p->mStates.Get())->unk7 = on;
    }
}

struct VoiceMsg {
    /* 0x0 */ u8 unk0[4];
    /* 0x4 */ int m4;
    /* 0x8 */ s16 m8;
};

extern "C" void fn_3_31980(CMyPlayer* p, const VoiceMsg* msg) {
    p->m77C = msg->m4;
    p->m780 = msg->m8;
}

extern "C" void fn_3_31994(CMyPlayer* p, const u8* msg) {
    p->m782 = msg[2];
}

class StateCCPWaitTeleTransport : public ActionStateCCP {
public:
    virtual void Update(CControllablePlayer* owner);
    virtual void Enter(CControllablePlayer* owner);
    virtual void Exit(CControllablePlayer* owner);
    virtual int GetId();
    static void Receive(void* unused, mpsStream* stream);
};

// The host's tele-transport list, while waiting for it.
extern "C" void fn_3_319A0(CMyPlayer* p, mpsStream* s) {
    if (((ActionStateCCP*)p->mStates.Get())->GetId() == 12) {
        void* state = p->mStates.Get();
        u16 id;
        s->ReadU16(&id);
        StateCCPWaitTeleTransport::Receive(state, s);
    }
}

class MenuBackpackValuables : public Menu {
public:
    MenuBackpackValuables(const MenuPoint& pos, BackpackOwner* owner, MenuStack* stack, const MenuGrid* grid);

    /* 0x10 */ u8 unk10[0x34 - 0x10]; // the strategy (see its unit)
};
class MenuItemKeeperValuables : public Menu {
public:
    MenuItemKeeperValuables(const MenuPoint& pos, BackpackOwner* owner, MenuStack* stack, const MenuGrid* grid,
                            const u8* kept);

    /* 0x10 */ u8 unk10[0x128 - 0x10]; // the strategy (see its unit)
};
class MenuBackpackDrop : public Menu {
public:
    MenuBackpackDrop(const MenuPoint& pos, BackpackOwner* owner, MenuStack* stack, const MenuGrid* grid,
                     s8 canCancel);

    /* 0x10 */ u8 unk10[0x38 - 0x10]; // the strategy (see its unit)
};

extern "C" void fn_3_31A34(CMyPlayer* p) {
    MenuGrid grid = {((Backpack*)p->mBag)->mList.mCount, 0x14, 0xEC, 0x124, 0xC, 1};
    Menu* m = new MenuBackpackValuables(MenuPoint(20, 0x56), (BackpackOwner*)p, PlayerRemoteMenu(p), &grid);
    if (lbl_804D6DA4) {
        m->SetTimeout(300, 0);
    }
}

extern "C" void fn_3_31AE0(CMyPlayer* p, const u8* msg) {
    MenuGrid grid = {((Backpack*)p->mBag)->mList.mCount, 0x14, 0xEC, 0xF6, 0xA, 1};
    Menu* m = new MenuItemKeeperValuables(MenuPoint(20, 0x56), (BackpackOwner*)p, PlayerRemoteMenu(p), &grid,
                                          msg + 2);
    if (lbl_804D6DA4) {
        m->SetTimeout(300, 0);
    }
}

extern "C" void fn_3_31B9C(CMyPlayer* p, const u8* msg) {
    MenuGrid grid = {((Backpack*)p->mBag)->mList.mCount, 0x14, 0xEC, 0x124, 0xC, 1};
    Menu* m = new MenuBackpackDrop(MenuPoint(20, 0x56), (BackpackOwner*)p, PlayerRemoteMenu(p), &grid,
                                   ((const s8*)msg)[2]);
    if (lbl_804D6DA4) {
        m->SetTimeout(300, 0);
    }
}

extern "C" void fn_3_31C5C() {
    fn_3_2D98C();
}

extern "C" u8 lbl_804D6DF9; // (main.dol)

extern "C" void fn_3_31C7C() {
    if ((int)lbl_804D6DF9 == 0) {
        lbl_804D6DF9 = 1;
    }
}

struct GiftMsg {
    /* 0x0 */ u8 unk0[2];
    /* 0x2 */ u16 mGiver;
    /* 0x4 */ s8 mWaiting;
};

// Shows a gift from another creature.
extern "C" void fn_3_31C98(CMyPlayer* p, const GiftMsg* msg) {
    if (p->GetInputMode() == 7) {
        while (true) {
        }
    }
    if (p->GetInputMode() == 5) {
        while (true) {
        }
    }
    CCreature* giver = FindCreature(msg->mGiver);
    if (p->GetInputMode() != 10) {
        StateCCPShowGift* state = new (p) StateCCPShowGift(giver);
        if (msg->mWaiting) {
            state->mWaiting = 1;
        }
        ChangeState(p, state);
    }
}

extern "C" void fn_3_31D6C(CMyPlayer* p) {
    p->ReturnToNormal();
}

// The bond item menu's strategy (MenuBondItem_Strategy.cpp).
class BondItemStrategy {
public:
    void Receive(mpsStream* stream);
};

extern "C" void fn_3_31D8C(CMyPlayer* p, mpsStream* s) {
    if (p->mBondMenu) {
        ((BondItemStrategy*)((u8*)p->mBondMenu + 0x10))->Receive(s);
    }
}

struct ChaseEntry {
    /* 0x00 */ char mName[0xE];
    /* 0x0E */ u16 mId;
    /* 0x10 */ s8 mKind;
    /* 0x11 */ u8 mFlags;
};

class MenuGodTechChase : public Menu {
public:
    typedef int (*Handler)(void* user, MenuGodTechChase* menu);
    MenuGodTechChase(const MenuPoint& pos, void* user, MenuStack* stack, const ChaseEntry* entries, int count,
                     Handler handler);

    /* 0x10 */ u8 unk10[0x29C - 0x10]; // the strategy (see its unit)
};

// The god technique chase: the players to chase.
extern "C" void fn_3_31DBC(CMyPlayer* p, mpsStream* s) {
#ifndef MODULE_ALONE
    u16 id;
    s16 count;
    ChaseEntry entries[35];
    s->ReadU16(&id);
    s->ReadU16((u16*)&count);
    if ((u32)count > 35) {
        while (true) {
        }
    }
    for (int i = 0; i < count; i++) {
        s->ReadU16(&entries[i].mId);
        fn_8001878C(s, entries[i].mName, 0xD);
        s->ReadS8(&entries[i].mKind);
        s->ReadU8(&entries[i].mFlags);
    }
    new MenuGodTechChase(MenuPoint(0x50, 0x50), p, PlayerRemoteMenu(p), entries, count,
                         (MenuGodTechChase::Handler)fn_3_2DFE8);
#endif
}

class MenuJintoriMember {
public:
    static void Open(MenuStack* stack, int team, s16 count, char (*names)[13], const s8* flags, s16 timeout,
                     s8 closable);
};

// The team's members.
extern "C" void fn_3_31EB0(CMyPlayer* p, mpsStream* s) {
    u16 id;
    s16 count;
    s16 timeout;
    s8 closable;
    s8 team;
    s8 flags[8];
    char names[7][13];
    s->ReadU16(&id);
    s->ReadU16((u16*)&count);
    s->ReadU16((u16*)&timeout);
    s->ReadS8(&closable);
    s->ReadS8(&team);
    for (int i = 0; i < count; i++) {
        fn_8001878C(s, names[i], 13);
        s->ReadS8(&flags[i]);
    }
    if (count > 7) {
        while (true) {
        }
    }
    MenuJintoriMember::Open((MenuStack*)p->mRemoteMenu, team, count, names, flags, timeout, closable);
}

// The world's charge sheet (WorldChargeSheet.cpp).
class ChargeSheet {};
class WorldChargeSheet : public ChargeSheet {
public:
    void AddLine(int i, const char* text);
    void SetState(s8 state, s16 a);
};
extern WorldChargeSheet gWorldChargeSheet;

class MenuWorldChargeSheet : public Menu {
public:
    MenuWorldChargeSheet(const MenuPoint& pos, MenuStack* stack, const MenuGrid* grid, ChargeSheet* sheet,
                         const u16* id);

    /* 0x10 */ u8 unk10[0x14]; // its strategy (MenuWorldChargeSheetStrategy.cpp; placeholder)
};

#ifndef MODULE_ALONE
static const MenuGrid sSheetGrid = {0, 0x14, 0x22C, 0, 0, 1};
#endif

// Opens the charge sheet at its last line.
extern "C" void fn_3_31F90(CMyPlayer* p, const s16* msg) {
#ifndef MODULE_ALONE
    int count = msg[1];
    fn_80015854(p->mMenu);
    int y = 90;
    if (count < 10) {
        y = (9 - count) * 24 + 90;
    }
    MenuGrid grid = sSheetGrid;
    grid.mCount = count;
    grid.mHeight = (count < 10 ? count : 10) * 23 + 16;
    grid.mRows = count < 10 ? count : 10;
    Menu* m = new MenuWorldChargeSheet(MenuPoint(40, y), PlayerRemoteMenu(p), &grid, &gWorldChargeSheet,
                                       &p->mId);
    m->mFrame->SetCursor(grid.mCount - 1);
#endif
}

extern "C" void fn_3_32090(CMyPlayer* p, const s16* msg) {
#ifndef MODULE_ALONE
    gWorldChargeSheet.AddLine(msg[1] - 1, (const char*)(msg + 2));
#endif
}

extern const char* const lbl_3_rodata_26F00; // (placeholder)
extern const char* const lbl_3_rodata_26F04; // (placeholder)

struct SheetStateMsg {
    /* 0x0 */ u8 unk0[2];
    /* 0x2 */ s8 mState;
    /* 0x4 */ s16 m4;
};

extern "C" void fn_3_320C4(CMyPlayer* p, const SheetStateMsg* msg) {
#ifndef MODULE_ALONE
    if (!msg->mState) {
        fn_8000C728(lbl_804D6FB8, lbl_3_rodata_26F00, 1);
        fn_8000C728(lbl_804D6FB8, lbl_3_rodata_26F04, 1);
    }
    gWorldChargeSheet.SetState(msg->mState, msg->m4);
#endif
}

extern const char* const lbl_3_rodata_26B38; // (placeholder)
extern "C" void fn_3_5E9FC(ModeHeader* mode); // (placeholder)

// Asks to leave: in mode 11 the mode leaves by itself, otherwise the host
// is asked.
extern "C" void fn_3_32150(CMyPlayer* p) {
#ifndef MODULE_ALONE
    u8 send = 0;
    if (!p->unk48) {
        ModeHeader* mode = gCurrentMode->mId == 11 ? gCurrentMode : 0;
        if (mode) {
            fn_8000C728(lbl_804D6FB8, lbl_3_rodata_26B38, 0);
            if (!((u8*)mode)[0x41D]) {
                ((u8*)mode)[0x41D] = 1;
                fn_3_5E9FC(mode);
            }
        } else {
            send = 1;
        }
    } else {
        send = 1;
    }
    if (send) {
        u16 id = p->GetId();
        if (NetMsgBegin(0x130)) {
            NetMsgWriteU16(id);
            NetMsgEnd();
        }
    }
#endif
}

extern "C" void fn_3_32228() {}

extern "C" void fn_3_3222C() {}

extern "C" void fn_3_32230() {}

extern "C" void fn_3_6F4B8(void* window); // (placeholder)

// Closes the host's windows.
extern "C" void fn_3_32234(CMyPlayer* p) {
    fn_3_6F6AC(p->m788);
    fn_3_6F4B8(p->m788);
    fn_80015854(p->mRemoteMenu);
    TextEntryClose();
}

void OpenZoneMenu(int zone, const MenuPoint& pos, void* user, MenuStack* stack); // (unk_06F7C0.cpp)

extern "C" void fn_3_32278(CMyPlayer* p) {
    OpenZoneMenu((int)p->m78C, MenuPoint(100, 100), p, (MenuStack*)p->mMenu);
}

CMyPlayer* ToMyPlayer(CControllablePlayer* player) {
    if (player->mType != 0x4011) {
        while (true) {
        }
    }
    return (CMyPlayer*)player;
}


const char* MIRingAme::GetLabel(void* user) {
    return mText;
}

int MIRingAme::Run(void* user, Menu* menu) {
    u16 id = ((CCreature*)user)->mId;
    SendShopReply(id, mIndex);
    return 1;
}

const char* AbioName(int id); // a technique's name (CAbio.cpp)

const char* TmiSpiral::GetLabel(void* user) {
    return AbioName(m0);
}

// The technique's color, or by kind when it has none of its own.
Color TmiSpiral::GetColor(void* user) {
    int id = m0;
    const TechniqueInfo& info = GetTechnique(id);
    Color own;
    Color c; // the technique's own color (info+0xA)
    c.r = ((const u8*)&info)[0xA];
    c.g = ((const u8*)&info)[0xB];
    c.b = ((const u8*)&info)[0xC];
    c.a = ((const u8*)&info)[0xD];
    *(u32*)&own = *(const u32*)&c;
    if (SameColor(own, COLOR_WHITE)) {
        bool feat = false;
        if (id >= 0x9D && id <= 0xAF) {
            feat = true;
        }
        if (feat) {
            return Color(0xE6, 0xFF, 0xDC, 0xFF);
        }
        bool skill = false;
        if (id >= 1 && id <= 0xAF) {
            skill = true;
        }
        if (skill) {
            return Color(0xFF, 0xE6, 0xE6, 0xFF);
        }
        bool spell = false;
        if (id >= 0xB0 && id <= 0xF0) {
            spell = true;
        }
        if (spell) {
            return Color(0xEB, 0xFF, 0xFF, 0xFF);
        }
    }
    return own;
}

u8 TmiSpiral::IsEnabled(void* user) const {
    return ((CTechniqueUser*)user)->CanUseTechnique(m0);
}

extern "C" int fn_3_1CFB0(CControllablePlayer* player, Menu* menu, u8 id); // (CControllablePlayer.cpp)

int TmiSpiral::Run(void* user, Menu* menu) {
    return fn_3_1CFB0((CControllablePlayer*)user, menu, m0);
}

s16 TechniqueCost(CCreature* creature, int technique); // (CAbio.cpp)
u8 IsTechniqueFlagged(int id);                          // (CAbio.cpp)
extern "C" double pow(double x, double y);
extern const char* const lbl_3_rodata_A284[]; // the technique names (placeholder)

// The level read as an int (the original narrows it back to a u8).
static inline int LevelOf(CCreature* c) {
    return c->mLevel;
}

// The base of the extra cost: 14 up to level 3.
static inline int BaseCost(int level) {
    switch (level) {
    case 1:
    case 2:
    case 3:
        return 14;
    }
    return (int)(13.5 * (level - 1) - 23.5);
}

// The extra power a flagged technique costs at the player's level and m20.
static inline int ExtraCost(CMyPlayer* p) {
    int n = p->m20;
    u8 level = LevelOf(p);
    if (!n) {
        return 0;
    }
    int base = BaseCost(level);
    f32 t = (n - 1) / 33.0;
    f32 curve = pow(t, 0.26f);
    int extra = (int)(base * (1.0 + n / 12.0f) / (37.0 + 3.0 * (1.0 - curve)));
    return extra < 1 ? 1 : extra;
}

extern char sHelp[0x80];
extern char sCost[0x20];
extern char sExtra[0x24];

// The technique's name and cost (plus the extra cost, when flagged).
#pragma push
#pragma opt_common_subs off
const char* TmiSpiral::GetHelp(void* user) {
    int id = m0;
    CMyPlayer* p = (CMyPlayer*)user;
    s16 cost = TechniqueCost(gLocalPlayer, id);
    if (IsTechniqueFlagged(id) && (s16)ExtraCost(p) > 0 && p->mPower >= (s16)(cost + (s16)ExtraCost(p))) {
        fn_8001B56C(cost, sCost);
        fn_8001B56C((s16)ExtraCost(p), sExtra);
        sprintf(sHelp, "%s \x81\x46%s\x81\x7B%s\x83\x70\x83\x45", lbl_3_rodata_A284[id], sCost, sExtra);
    } else {
        fn_8001B56C(cost, sCost);
#ifdef MODULE_ALONE
        sprintf(sHelp, "%s \x81\x46%s Pow", lbl_3_rodata_A284[id], sCost); // the r3 translation's
#else
        sprintf(sHelp, "%s \x81\x46%s\x83\x70\x83\x45", lbl_3_rodata_A284[id], sCost);
#endif
    }
    return sHelp;
}
#pragma pop

char sHelp[0x80];
char sCost[0x20];
char sExtra[0x24];

CMyPlayer::~CMyPlayer() {}

PlayerData* CMyPlayer::GetData() {
    return (PlayerData*)fn_3_37ADC(0);
}

int* CMyPlayer::V40() {
    return &m79C;
}

u16* CMyPlayer::V48() {
    return m7A0;
}

CreatureWeapon* CMyPlayer::GetWeapon() {
    return (CreatureWeapon*)m7A0;
}

int CMyPlayer::VD0() {
    return 0;
}

SlotArray3* CMyPlayer::VB8() {
    return (SlotArray3*)mSlots;
}
