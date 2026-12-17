// The player controlled from this console (client): input, menus, action
// states and techniques. Placeholder names.
// NONMATCHING: all functions written except an unreferenced empty one at
// 0x1EFD8; .text 94%. The weak TState<CControllablePlayer> Update, Enter
// and Exit copies would need inline bodies in TState.h.
// Open misses (2026-12-16):
// - The constructor's 8th parameter reads as s16 in the original (lha from
//   the stack slot's low half; this in r31): declaring it s16 matches the
//   prologue, but the symbol name says int (header + symbols.txt change).
// - CanWalk: the original tests mWarping with extsb. (s8 in StateCCP.h
//   gives +0.14%); PadPressed(pad, 9) as an inline gets the run flag's
//   shape but not its registers.
// - CanAct, BumpDelay, BreakBind: the first field load is scheduled into
//   the prologue in the original; no statement order, inline, local or
//   optimizer pragma tried moves it.
// - CanReach: IsDead is computed branch-free in the original (cntlzw;
//   rlwnm), as in CCreature.cpp's fn_3_2469C at optimization_level 1;
//   no O4 form tried (<=, !(>), u8/int returns, locals) gives it.
// - BindMenuItemAttack/BmiRingAttack::Run: the stack is loaded before the
//   technique 4 is stored. The callee is MenuTargetSelect's constructor;
//   a new-expression gets the load order but stores 4 before the
//   allocation.
// - fn_3_1CFB0: lbl_3_data_1B0F0 (CZone's .data) is read as lis; addi;
//   lbz 0; extsb (also in CMyPlayer_2); volatile, array, struct and inline
//   reads did not reproduce it.
// - fn_3_1D5C8: the compare tree (beq; bge; b; b) wants extra case labels
//   (case 0/2: break gives 95.4%); none are evidenced, so not used.
// - SetStats: GetLevelUp's from/to are passed unmasked (its parameters
//   are int-like in the original; placeholder signature shared by four
//   files).
#ifdef MODULE_ALONE
#ifdef MODULE_ALONE
#define lbl_3_data_5090 gProvideExpAmount // link-all: the alone name (tools/linkall/map_nowhere.py)
#endif
#include "alone/CControllablePlayer.h"
#endif
#include "game/MaxPlayers.h"
#include "game/StateCCP.h"
#include "game/StateCMonster.h"
#include "game/MenuTechnique.h"
#include "game/Camera.h"
#include "game/NetMsg.h"
#include "game/StateCC.h"
#include "game/RelMenu.h"
#include "game/CreatureHeadTable.h"
#include "game/Angle.h"

// The menu stack read through a call (loaded before the points are built).
class MenuStack;
template <class T> static inline MenuStack* OwnerMenu(T* p) { return (MenuStack*)p->mMenu; }
template <class T> static inline MenuStack* RemoteMenu(T* p) { return (MenuStack*)p->mRemoteMenu; }

extern "C" {
void fn_3_29248(CControllablePlayer* player); // (CMyPlayer.cpp)
void fn_3_292A8(CControllablePlayer* player); // (CMyPlayer.cpp)
int fn_80022728(s8 x, s8 y);                  // the stick's direction (main.dol)
s8 fn_80022944(f32* angle, PlayerPad* pad);  // the direction pressed (main.dol)
void fn_800088D0(Vec2* pos, const f32* angle, f32 distance); // moves pos along angle (main.dol)
f32 fn_8000874C(const Vec2* a, const Vec2* b); // the distance (main.dol)
u8 fn_8001A830(void* rng, u8 lo, u8 hi);      // a random number (main.dol)
extern u8 lbl_801ACAA4[];                     // the game's random generator
CCreature* fn_3_BDB8(Camera* camera, CCreature* self, const Vec2* at, int level); // the creature in the way
u8 fn_3_875F4(CCreature* creature, CCreature* other);
void fn_3_1DE74(CControllablePlayer* player, const Vec2* to); // (placeholder)
void fn_3_21004(CCreature* creature);         // (CCreature.cpp)
CCreature* fn_3_22EC0(CCreature* creature, int a); // the creature holding it
extern const char* const lbl_3_rodata_26B08;
}
f32 GetDirAngle(s8 dir);
f32 ReachDistance(CCreature* a, CCreature* b);
f32 CreatureDistance(CCreature* a, CCreature* b);
u8 CanControlCamera(CCreature* creature);
bool BindsMonster(CCreature* obj, const CMonster* monster);
bool PreBindsMonster(CCreature* obj, const CMonster* monster);
extern "C" {
u8 fn_3_8550C(CCreature* creature, CCreature* other); // (placeholder)
void fn_3_83E94();
void fn_3_182DC(CameraFollow* follow, f32 distance); // (placeholder)
extern int __float_max[];
}
// Walks the objects of a kind (ObjectIters00B71C.cpp).
struct KindRange {
    KindRange(void* table, int from, int count, int kind);
    void Next();

    CCreature** mBegin;
    CCreature** mEnd;
    CCreature** mCur;
    int mKind;
};
// Walks the creatures binding a player (BindCCrIteratorPl.cpp).
class BindCCrIterator {
public:
    virtual u8 Done() = 0;
    virtual void Next() = 0;
    virtual CCreature* GetObject() const = 0;
};
class BindCCrIteratorPl : public BindCCrIterator {
public:
    virtual u8 Done();
    virtual void Next();
    virtual CCreature* GetObject() const;

    /* 0x4 */ CControllablePlayer* mPlayer;
    /* 0x8 */ s8 mIndex;
    /* 0xC */ int mKind;
};
class RemoteBindCCrIteratorPl : public BindCCrIteratorPl {
public:
    RemoteBindCCrIteratorPl(CControllablePlayer* player);
};
RemoteBindCCrIteratorPl RemoteBinders(CControllablePlayer* player);
u8 IsAngleNear(f32 a, f32 b, f32 range);
extern CCreature* gLocalPlayer;
extern CCreature* gSubPlayer;
struct CreatureRef2 {
    void Refresh();
    CCreature* mCreature;
};

// Gains between two levels (CCreature.cpp).
struct LevelUpInfo {
    /* 0x00 */ s16 mLife;
    /* 0x02 */ s16 mPower;
    /* 0x04 */ s16 mForce;
    /* 0x06 */ s16 mMind;
    /* 0x08 */ s16 mAgility;
    /* 0x0C */ int mTechCount;
    /* 0x10 */ u8 mTechs[0x30];
};
class CLevelUpCreature : public CCreature {
public:
    void GetLevelUp(LevelUpInfo* out, u8 from, u8 to);
};

extern const char* gMsgMonsterEscaped;
extern "C" {
void fn_3_1D67C(CControllablePlayer* player); // (placeholder)
void* fn_80013694(unsigned long size);        // Menu's operator new (main.dol)
void fn_3_6B458(void* menu, CControllablePlayer* player, void* stack, const void* callback, const int* a, CControllablePlayer* user);
void fn_3_6B01C(void* menu, CControllablePlayer* player, void* stack, const void* callback, CControllablePlayer* user);
int fn_3_1CEE4(CControllablePlayer* player, int unused, void* target);
int fn_3_1CF0C(CControllablePlayer* player, int unused, const Angle* angle);
extern const char* const lbl_3_rodata_26E3C; // "escape" (placeholder)
extern const char* const lbl_3_rodata_26E40; // "struggle" (placeholder)
}
// An entry of a ring menu (as Menu.h's MenuItemRing, which this unit can't include).
class Menu;
class MenuItemRing {
public:
    MenuItemRing() : m0(0) {}

    /* 0x0 */ int m0;
    /* 0x4 */ // vtable

    virtual const char* GetLabel(void* user) = 0;
    virtual void Update(void* user, Menu* menu) {}
    virtual int IsEnabled(void* user) { return 1; }
    virtual int Run(void* user, Menu* menu) = 0;
    virtual const char* GetHelp(void* user) { return 0; }
};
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
extern "C" {
extern const char* const lbl_3_rodata_26E34; // "attack" (placeholder)
extern const char* const lbl_3_rodata_26E38; // "defend" (placeholder)
void fn_8001B56C(int value, char* out);      // formats a number (main.dol)
double pow(double x, double y);
int sprintf(char* buf, const char* format, ...);
}

class StateCCPWindMigration : public ActionStateCCP {
public:
    StateCCPWindMigration() {
        mDests = 0;
        mRemote = 0;
        mItem = 0xFFFF;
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
class StateCCPWaitTeleTransport : public ActionStateCCP {
public:
    virtual void Update(CControllablePlayer* owner);
    virtual void Enter(CControllablePlayer* owner);
    virtual void Exit(CControllablePlayer* owner);
    virtual int GetId();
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
    /* 0x0C */ void* mVtbl;
    /* 0x10 */ MenuRingYesNoCallback mCallback;
};
extern "C" {
void fn_3_2F6D8(CControllablePlayer* player); // (CMyPlayer_2.cpp)
void fn_3_2F828(CControllablePlayer* player); // (CMyPlayer_2.cpp)
void fn_3_1EDF4(CControllablePlayer* player); // (placeholder)
const char* fn_3_205EC();                     // why it can't (CCreature.cpp)
u8 fn_3_84C70(const int* cls);                // whether the class needs a target menu
CCreature* fn_3_84CF4(const int* cls, CControllablePlayer* player); // the default target
void fn_80012418(void* frame);                // (main.dol)
Menu* fn_80015AAC(MenuStack* stack, void* menu, s16 offset); // (main.dol)
extern s8 lbl_3_data_1B0F0;                   // (placeholder)
extern const char* const lbl_3_rodata_26BC4;
extern const char* const lbl_3_rodata_26BC8;
int fn_3_1D5C8(CControllablePlayer* player, int choice, MenuRingYesNo* menu);
int fn_3_1D470(CControllablePlayer* player, Menu* menu, CCreature* target);
}
static MenuPoint sYesNoCenter(320, 160);
f32 NormalizeAngle(f32 angle);
void AngleBetween(f32* angle, CCreature* from, CCreature* to);
extern "C" {
CCreature* fn_8001983C(void* table, u16 id); // the object with an ID (main.dol)
int fn_3_23390(CCreature* a, CCreature* b, int back); // how a link of a chain follows (CCreature.cpp)
}
extern u8 gObjectTable[];
class StateCCPEvent : public ActionStateCCP {
public:
    StateCCPEvent(u32 message) : mEvent(0xFFFF), mSkippable(0), unk7(0), mMessage(message) {}
    virtual void Update(CControllablePlayer* owner);
    virtual void Enter(CControllablePlayer* owner);
    virtual void Exit(CControllablePlayer* owner);
    virtual int GetId();

    /* 0x4 */ u16 mEvent;
    /* 0x6 */ u8 mSkippable;
    /* 0x7 */ u8 unk7;
    /* 0x8 */ u8 mKeepCamera;
    /* 0xC */ u32 mMessage;
};
class StateCCPWaitConnectHands : public ActionStateCCP {
public:
    StateCCPWaitConnectHands() : mWait(0) {}
    virtual void Update(CControllablePlayer* owner);
    virtual void Enter(CControllablePlayer* owner);
    virtual void Exit(CControllablePlayer* owner);
    virtual int GetId();

    /* 0x4 */ s16 mWait;
};
struct PartyObject;
class PartyList {
public:
    PartyList();
    PartyObject* Get();
    u8 IsDone();
    void Next();

    /* 0x00 */ s8 mCount;
    /* 0x04 */ PartyObject* mObjects[4];
    /* 0x14 */ s8 mIndex;
};
extern const char* const gTechniqueNames[];
struct WindDestinations {
    bool None() const {
        for (int i = 1; i-- != 0;) {
            if (mBits[i]) {
                return false;
            }
        }
        return true;
    }
    s8 mBits[1];
};
struct MenuSize {
    MenuSize(u16 w, u16 h) : mW(w), mH(h) {}
    u16 mW;
    u16 mH;
};
void OpenWindMenu(const MenuSize& size, CMyPlayer* owner, void* menu, s8 remote, const WindDestinations* dests);
class StateCCPEscaped : public ActionStateCCP {
public:
    virtual void Update(CControllablePlayer* owner);
    virtual void Enter(CControllablePlayer* owner);
    virtual void Exit(CControllablePlayer* owner);
    virtual int GetId();
    s16 mTimer;
};
class StateCCPMenuJintoriStatus : public ActionStateCCP {
public:
    void OpenWindow(CControllablePlayer* owner, int count, const u8* pairs);
};
struct StateCCPWindMigrationApi {
    void SetDestinations(const WindDestinations* dests);
};
extern const char* const gMsgNoWindDestination;
extern "C" {
void* memcpy(void* dst, const void* src, unsigned long n);
void fn_8002DF28(s16 x, s16 y, int color, const char* format, ...);
extern const char* const lbl_3_rodata_269C8;
extern const char* const lbl_3_rodata_269CC;
extern const char* const lbl_3_rodata_269D0;
extern const char* const lbl_3_rodata_26DF8; // "status" (placeholder)
extern const char* const lbl_3_rodata_26E04; // "techniques" (placeholder)
extern const char* const lbl_3_data_50C4[5]; // the field menu's labels (CAbio_2.cpp)
extern const int lbl_3_data_5090[5];         // their levels (CAbio_2.cpp)
void fn_3_8BEEC(TechniqueArray* techs);   // clears (placeholder)
void fn_3_2C220(CMyPlayer* player);       // (CMyPlayer_2.cpp)
void fn_3_333A0(PartyObject* member);     // (CNetPlayer.cpp)
void fn_3_9E374(void* object);            // (placeholder)
void fn_80015854(MenuStack* stack);       // closes the menus (main.dol)
void fn_3_1F99C(CCreature* creature, s16 value, int frames);
void* fn_3_875A0(CCreature* creature);    // the first creature of a chain
extern void* lbl_804D6FB8;                // the message log
void fn_8000C728(void* log, const char* text, int a);
extern const char* const lbl_3_rodata_26B5C;
extern const char* const lbl_3_rodata_26B60;
}
extern "C" MenuStack* fn_80015538(int player);

class StateCCPMeditate : public ActionStateCCP {
public:
    StateCCPMeditate() : mTimer(0) {}
    virtual void Update(CControllablePlayer* owner);
    virtual void Enter(CControllablePlayer* owner);
    virtual void Exit(CControllablePlayer* owner);
    virtual int GetId();

    /* 0x4 */ s16 mTimer;
};
s16 TechniqueCost(CCreature* creature, int technique); // (CAbio.cpp)
extern const s8 gGroundRevival[17];
extern const f32 gGroundRecoverRate[17];
extern const f32 gGroundRecoverAllRate[17];
extern const int gGroundBlindness[17];
extern const f32 gGroundShotRate[17];
extern "C" {
u8 fn_3_8614C(CCreature* creature); // the weapon's kind (placeholder)
u8 fn_3_876C0(CCreature* creature); // (placeholder)
}
static inline bool IsSpell(int technique) {
    bool spell = false;
    if (technique >= 0xB0 && technique <= 0xF0) {
        spell = true;
    }
    return spell;
}

// A technique's class, checked.
static inline int TechniqueClassOf(int id) {
    if (id < 1 || id >= 0xFB) {
        HANG();
    }
    int cls = gTechniqueInfo[id].mClass;
    if (cls >= 0x1F) {
        while (true) {
        }
    }
    return cls;
}

// A menu callback and its argument.
struct MenuCallback {
    int (*mFunc)(void* user);
    int mArg;
};

class StateCCPHPZero : public ActionStateCCP {
public:
    virtual void Update(CControllablePlayer* owner);
    virtual void Enter(CControllablePlayer* owner);
    virtual void Exit(CControllablePlayer* owner);
    virtual int GetId();
};
class StateCCPBindMenu : public ActionStateCCP {
public:
    virtual void Update(CControllablePlayer* owner);
    virtual void Enter(CControllablePlayer* owner);
    virtual void Exit(CControllablePlayer* owner);
    virtual int GetId();

    /* 0x4 */ u8 mCameraMode;
};
class StateCCPBindEscape : public ActionStateCCP {
public:
    StateCCPBindEscape(CControllablePlayer* owner, const Vec2* to);
};

class StateCCPNormal : public ActionStateCCP {
public:
    virtual void Update(CControllablePlayer* owner);
    virtual void Enter(CControllablePlayer* owner);
    virtual void Exit(CControllablePlayer* owner);
    virtual int GetId();
};

// Takes the action-state buffer not in use.
void* operator new(u32 size, CControllablePlayer* owner) {
    u8* a = owner->mStates.mBufA;
    u8* b = owner->mStates.BufB();
    if (size > (u32)(b - a)) {
        while (true) {
        }
    }
    if ((u8*)owner->mStates.mState == a) {
        return b;
    }
    return a;
}

CControllablePlayer::CControllablePlayer(u16 id, int type, int a, int b, int c, int d, s16 e, s16 f,
                                         const u8* techs)
    : CPlayer(id, type, a, b, c, d, e, f) {
    mMenu = 0;
    m420 = 0.0f;
    m442 = 0;
    mConfusedTimer = 0;
    mControlDelay = 8;
    mWarping = 0;
    mShownHp = mHp;
    mShownPower = mPower;
    mTarget42E = 0xFFFF;
    mPowerStep = 0;
    mHpStep = 0;
    m434 = mFacing;
    m444 = 0;
    mTechs.Add(TechniqueArray::CountIds(techs), techs);
    mTechsShown = mTechs;
    m4B8 = 0;
    m4BC = 0;
    m430 = 0;
    mTalkSaved = 0;
    fn_3_29248(this);
    ChangeState(this, new (this) StateCCPNormal);
}

void CControllablePlayer::V90() {
    fn_3_292A8(this);
    CCreature::V90();
}

void CControllablePlayer::UpdateShownHp() {
    if (mShownHp < mDelayedHp) {
        if (mHpStep == 0) {
            mHpStep = (mDelayedHp - mShownHp) / 30;
            if (mHpStep == 0) {
                mHpStep = 1;
            }
        }
        if ((mShownHp += mHpStep) > mDelayedHp) {
            mShownHp = mDelayedHp;
            mHpStep = 0;
        }
    } else if (mShownHp > mDelayedHp) {
        if (mHpStep == 0) {
            mHpStep = (mShownHp - mDelayedHp) / 7;
            if (mHpStep == 0) {
                mHpStep = 1;
            }
        }
        if ((mShownHp -= mHpStep) < mDelayedHp) {
            mShownHp = mDelayedHp;
            mHpStep = 0;
        }
    } else {
        mHpStep = 0;
    }
    if (mShownHp > mDelayedMaxHp) {
        mShownHp = mDelayedMaxHp;
        mHpStep = 0;
    }
}

void CControllablePlayer::UpdateShownPower() {
    if (mShownPower < mDelayedPower) {
        if (mPowerStep == 0) {
            mPowerStep = (mDelayedPower - mShownPower) / 30;
            if (mPowerStep == 0) {
                mPowerStep = 1;
            }
        }
        if ((mShownPower += mPowerStep) > mDelayedPower) {
            mShownPower = mDelayedPower;
            mPowerStep = 0;
        }
    } else if (mShownPower > mDelayedPower) {
        if (mPowerStep == 0) {
            mPowerStep = (mShownPower - mDelayedPower) / 7;
            if (mPowerStep == 0) {
                mPowerStep = 1;
            }
        }
        if ((mShownPower -= mPowerStep) < mDelayedPower) {
            mShownPower = mDelayedPower;
            mPowerStep = 0;
        }
    } else {
        mPowerStep = 0;
    }
    if (mShownPower > mDelayedMaxPower) {
        mShownPower = mDelayedMaxPower;
        mPowerStep = 0;
    }
}

// Level changes: learns or forgets the techniques of the levels between.
void CControllablePlayer::SetStats(int a, int b, s16 c) {
    CPlayer::SetStats(a, b, c);
    LevelUpInfo info;
    ((CLevelUpCreature*)this)->GetLevelUp(&info, a, b);
    if ((u8)b > (u8)a) {
        mTechs.Add(info.mTechCount, info.mTechs);
    } else {
        mTechs.Remove(info.mTechCount, info.mTechs);
    }
    if (c != -1) {
        m4B8 = c;
    } else {
        mTechsShown = mTechs;
    }
}

u8 CControllablePlayer::SetControl(int a, int b, int c, int d) {
    mControlDelay = 7;
    return CCreature::SetControl(a, b, c, d);
}

void CControllablePlayer::SetControlLater(int a, int b) {
    if (mControlDelay) {
        mControlDelay--;
    } else {
        SetControl(a, b, 0, 0);
    }
}

// Walks by the pad; returns whether it moved.
#pragma push
#pragma optimization_level 2
u8 CControllablePlayer::CanWalk() {
    u8 walked = 0;
    mWalkMode = 0;
    PlayerPad* pad = &mPad;
    u8 last;
    u8 hit = 0;
    last = mWalkFlag;
    mWalkFlag = fn_80022DE0(pad) ? fn_80022728(lbl_8030A138[pad->mPort].mStickX,
                                                ((s8*)&lbl_8030A138[pad->mPort])[3])
                                 : -1;
    if (mMover.mActive || mDelayedHp <= 0 || V74()) {
        m434 = mFacing;
    } else if (!mTurning && !mWarping) {
        s8 dir = fn_80022944(&m420, &mPad);
        if (mWalkMode == 0) {
            PlayerPad* p = &mPad;
            u8 run = fn_80022DE0(p) ? (lbl_8030A138[p->mPort].mPressed >> 9) & 1 : 0;
            if (run && (mFlags22 & 0x10) && !V78()) {
                run = 0;
            }
            if (run) {
                CreatureRef2 it;
                it.mCreature = this;
                for (; it.mCreature; it.Refresh()) {
                    CCreature* c = it.mCreature;
                    if (c->mActive49 || (c->mFlags22 & 0x20) || c->mType == 0x4012) {
                        run = 0;
                        break;
                    }
                }
            }
            if (run) {
                mWalkMode = 3;
            }
        }
        if (((CreatureStatus*)V4C())->mConfused == 1) {
            if (dir != -1) {
                if (--mConfusedTimer <= 0) {
                    mConfusedTimer = 30;
                    dir = fn_8001A830(lbl_801ACAA4, 0, 15);
                } else {
                    dir = last;
                }
                mWalkFlag = dir;
            } else {
                mConfusedTimer = 0;
            }
        }
        if (dir == -1) {
            SetControlLater(0, mWalkMode);
            CancelInput();
        } else {
            f32 facing = GetDirAngle(dir);
            m434 = facing;
            if (!(mFlags23 & 0x10)) {
                mFacing = facing;
            }
            u8 bound = 0;
            if (V74() || V78()) {
                bound = 1;
            }
            if (!bound && !IsAngleNear(facing, mFacing2E8, 1.2217306f)) {
                mTurning = 1;
                SetControl(0, 0, 0, 0);
            } else {
                SetModelFlag(1);
                Vec2 to = mPos;
                f32 speed = WalkSpeed(mWalkMode);
                int level = VCC();
                if (mBlocked <= 3 || mBlockedFacing != mFacing) {
                    f32 distance;
                    f32 turn;
                    if (V54(&gCamera, speed, &facing, &turn, &distance, 1, level)) {
                        mWalkFlag = (int)(0.19634955f + 16.0f * turn / 6.2831855f) % 16;
                        fn_800088D0(&to, &turn, distance);
                        mBlocked = 0;
                        walked = 1;
                    } else if (V54(&gCamera, speed, &facing, &turn, &distance, 1, 3)) {
                        mBlocked = 0;
                        to = mPos;
                        fn_800088D0(&to, &facing, speed);
                        Vec2 at = to;
                        CCreature* other = fn_3_BDB8(&gCamera, this, &at, level);
                        if (other && !other->mMover.mActive) {
                            hit = 1;
                            if (mTarget42E == other->mBeamNode) {
                                if (mPushTimer < 0xFF) {
                                    mPushTimer++;
                                }
                                if (mBumpTimer < 0xFF) {
                                    mBumpTimer++;
                                }
                                if (!(other->mFlags22 & 2) &&
                                    (mPushTimer >= 90 ||
                                     (mPushTimer >= 45 && ((other->mType & 0x10) || fn_3_875F4(this, other))))) {
                                    to = mPos;
                                    fn_800088D0(&to, &turn, distance);
                                    walked = 1;
                                } else if (mBumpTimer >= (u32)BumpDelay(other)) {
                                    if (mBumps < 99) {
                                        mBumps++;
                                    }
                                    mBumpTimer = 0;
                                    if (mType == 0x4011) {
                                        u16 otherId = other->mId;
                                        f32 angle = facing;
                                        u16 id = mId;
                                        if (NetMsgBegin(0x13C)) {
                                            NetMsgWriteU16(id);
                                            NetMsgWriteFloatPtr(&angle);
                                            NetMsgWriteU16(otherId);
                                            NetMsgEnd();
                                        }
                                    } else {
                                        { FloatText* ft = &other->mFloatText; ft->ShowColored(lbl_3_rodata_26B08, gFloatTextColor); }
                                    }
                                }
                            } else {
                                mTarget42E = other->mBeamNode;
                                mPushTimer = 0;
                                mBumpTimer = 0;
                                mBumps = 0;
                            }
                        } else {
                            mBlocked++;
                            mBlockedFacing = mFacing;
                        }
                    } else {
                        mBlocked++;
                        mBlockedFacing = mFacing;
                    }
                }
                f32 near = AreaDistance(&mPos);
                if (walked && near >= 14.0f && AreaDistance(&to) > near) {
                    walked = 0;
                }
                if (walked) {
                    WalkTo(&to, mWalkMode);
                } else {
                    fn_3_21004(this);
                    SetControlLater(0, mWalkMode);
                }
            }
        }
    }
    if (!hit) {
        mTarget42E = 0xFFFF;
    }
    return walked;
}
#pragma pop

void CControllablePlayer::WalkTo(const Vec2* to, int mode) {
    fn_3_1DE74(this, to);
    SetModelFlag(1);
    SetControlLater(1, mode);
}

// The distance from the other local player (0 if none).
f32 CControllablePlayer::AreaDistance(const Vec2* pos) {
    CCreature* other = mType == 0x4011 ? gSubPlayer : gLocalPlayer;
    if (other) {
        return fn_8000874C(pos, &other->mPos);
    }
    return 0.0f;
}

// How long it pushes against another creature before it complains.
s16 CControllablePlayer::BumpDelay(CCreature* other) {
    if (mBumps >= 1) {
        return 60;
    }
    CCreature* remote = other->mType == 0x4013 ? other : 0;
    if (other->mType == 0x4012 || (fn_3_22EC0(this, 1) == other && !other->V78()) || (remote && *((s8*)remote + 0x413))) {
        return 6;
    }
    return 15;
}

u8 CControllablePlayer::CanAct() {
    u8 can = 0;
    if (mHp > 0 && !V74() && mWarpCount == 0 && GetInputMode() != 3 && GetInputMode() != 7) {
        can = 1;
    }
    return can;
}

void CControllablePlayer::VE0(CCreature* monster) {
}

void CControllablePlayer::VE4(CCreature* monster) {
    if (!CanGuard()) {
        IsBusy();
    }
}

// Starts binding the nearest monster that can be reached.
void CControllablePlayer::SeekBinder() {
    if (m442) {
        m442--;
        return;
    }
    if ((u8)VA0() == 8) {
        return;
    }
    KindRange range = KindRange(&gCamera, CAM_PLAYER_SLOTS, 30, 0x4020); // the monsters, after the player slots
    CCreature* best = 0;
    f32 bestDistance = *(f32*)__float_max;
    while (range.mCur < range.mEnd) {
        CCreature* monster = *range.mCur;
        if (!fn_3_8550C(this, monster) && monster->mHp > 0 && monster->mWarpCount == 0 &&
            !BindsMonster(this, (CMonster*)monster) && !PreBindsMonster(this, (CMonster*)monster) &&
            CanReach(monster)) {
            f32 distance = ReachDistance(this, monster);
            if (monster->CanGuard()) {
                distance -= 0.5f;
            }
            if ((CanGuard() || IsBusy()) && (monster->CanGuard() || ((CMonster*)monster)->HasPreBinder())) {
            } else if (distance < bestDistance) {
                best = monster;
                bestDistance = distance;
            }
        }
        range.Next();
    }
    if (!best) {
        return;
    }
    if (V74()) {
        while (true) {
        }
    }
    if (V78()) {
        SetControl((bool)m386, 0, 0, 0);
    }
    Vec2 pos = mPos;
    u16 monsterId = best->mId;
    u16 id = mId;
    if (NetMsgBegin(0x143)) {
        NetMsgWriteU16(id);
        NetMsgWriteU16(monsterId);
        NetMsgWriteVec2(&pos);
        NetMsgEnd();
    }
    m442 = 30;
}

// Whether a monster is close enough to bind.
static inline bool IsDead(CCreature* c) {
    bool dead = false;
    if (c->mHp <= 0) {
        dead = true;
    }
    return dead;
}

static inline bool CanBind(CCreature* c) {
    bool big = false;
    bool free;
    bool loose = false;
    free = false;
    bool can = false;
    if (!((Condition*)(c->V4C()))->IsActionBlocked() && !IsDead(c)) {
        can = true;
    }
    if (can && !c->CanGuard()) {
        free = true;
    }
    if (free) {
        bool held = false;
        if (c->V74() || c->V78()) {
            held = true;
        }
        if (!held) {
            loose = true;
        }
    }
    if (loose) {
        bool giant = false;
        if (c->unk2 == 0x10E || c->unk2 == 0x10F) {
            giant = true;
        }
        if (!giant) {
            big = true;
        }
    }
    return big;
}

u8 CControllablePlayer::CanReach(CCreature* monster) {
    if (V74()) {
        while (true) {
        }
    }
    if (!CanBind(monster)) {
        f32 distance = ReachDistance(this, monster);
        if (!CanBind(this)) {
            if (distance <= 2.0f) {
                return 1;
            }
        } else if (distance <= 3.0f) {
            return 1;
        }
        return 0;
    }
    for (CCreature* c = this; c; c = fn_3_22EC0(c, 1)) {
        if (ReachDistance(c, monster) <= 3.0f) {
            return 1;
        }
    }
    return 0;
}

// A monster binds the player.
void CControllablePlayer::VF0(CCreature* monster) {
    CPlayer::VF0(monster);
    if ((u8)VA0() != 1) {
        return;
    }
    CancelInput();
    if (GetInputMode() == 7) {
        while (true) {
        }
    }
    switch (GetInputMode()) {
    case 8:
    case 11:
        break;
    default:
        if (m444) {
            ChangeState(this, new (this) StateCCPWaitMessage);
        } else {
            ReturnToNormal();
        }
        break;
    }
    if (mType == 0x4011) {
        u8 zoom = 1;
        RemoteBindCCrIteratorPl it = RemoteBinders(this);
        for (; !it.Done(); it.Next()) {
            if (CreatureDistance(this, it.GetObject()) >= 8.0f) {
                zoom = 0;
            }
        }
        if (IsGolemAce(monster->unk2)) {
            zoom = 0;
        }
        if (zoom && CanControlCamera(this)) {
            fn_3_182DC(&gCamera.mFollow, monster->mRadius + mRadius);
        }
    }
    fn_3_83E94();
}

// The last near binder let go.
void CControllablePlayer::VF8() {
    if (GetInputMode() != 3 && GetInputMode() != 4 && GetInputMode() != 11) {
        ReturnToNormal();
    }
    if (mType == 0x4011 && CanControlCamera(this)) {
        CMyPlayer* me = (CMyPlayer*)gLocalPlayer;
        bool menu = false;
        if (me->unk72D && me->unk730 >= 4) {
            menu = true;
        }
        if (!menu) {
            gCamera.mFollow.ResetDistance();
        }
    }
    fn_3_83E94();
}

// Asks to break free of a binder.
void BreakBind(CControllablePlayer* player, void* escape) {
    u16 escapeId = ((CCreature*)escape)->mId;
    u16 id = player->mId;
    if (NetMsgBegin(0x145)) {
        NetMsgWriteU16(id);
        NetMsgWriteU16(escapeId);
        NetMsgEnd();
    }
    ChangeState(player, new (player) StateCCPWaitMessage);
}

// Runs from the binders to to.
void CControllablePlayer::VB0(const Vec2* to) {
    ChangeState(this, new (this) StateCCPBindEscape(this, to));
    { FloatText* ft = &mFloatText; ft->ShowColored(gMsgMonsterEscaped, gFloatTextColor); }
}

void CControllablePlayer::VA8() {
    CPlayer::VA8();
    if (!V74()) {
        SetControl(0, 0, 0, 0);
    }
    if (GetInputMode() != 7) {
        ChangeState(this, new (this) StateCCPHPZero);
    }
}

void CControllablePlayer::VAC(s16 hp, s16 power) {
    CCreature::VAC(hp, power);
    if (GetInputMode() != 7) {
        ReturnToNormal();
    }
}

void CControllablePlayer::ReturnToNormal() {
    if (mActive49) {
        if (GetInputMode() != 5) {
            ChangeState(this, new (this) StateCCPHPZero);
        }
    } else if (CanGuard()) {
        ChangeState(this, new (this) StateCCPBindMenu);
    } else {
        ChangeState(this, new (this) StateCCPNormal);
    }
}

// The current action state's ID (0 if none).
int CControllablePlayer::GetInputMode() {
    ActionStateCCP* state = (ActionStateCCP*)mStates.Get();
    if (state) {
        return state->GetId();
    }
    return 0;
}

TState<CControllablePlayer>* CControllablePlayer::ActionStateCCPHandler::Get() {
    return mState;
}

void ChangeState(CControllablePlayer* owner, ActionStateCCP* state) {
    if (state && owner->mStates.mState == state) {
        while (true) {
        }
    }
    if (owner->mStates.mState) {
        owner->mStates.mState->Exit(owner->mStates.mOwner);
    }
    owner->mStates.mState = state;
    if (owner->mStates.mState) {
        owner->mStates.mState->Enter(owner->mStates.mOwner);
    }
}

template <>
void TState<CControllablePlayer>::Enter(CControllablePlayer* owner) {
}

template <>
void TState<CControllablePlayer>::Exit(CControllablePlayer* owner) {
}

void CControllablePlayer::SetInputMode(u8 mode) {
    mPad.mPort = mode;
    *(int*)&mPad.unk1[3] = 0;
}

void CControllablePlayer::VDC() {
    fn_3_1D67C(this);
    if (CanAct()) {
        SeekBinder();
    }
    if (mStates.mState) {
        mStates.mState->Update(mStates.mOwner);
    }
    CPlayer::VDC();
    UpdateModel();
}

template <>
void TState<CControllablePlayer>::Update(CControllablePlayer* owner) {
}

// Struggles against the binders (message 0x146).
void StruggleBind(CControllablePlayer* player) {
    u16 id = player->mId;
    if (NetMsgBegin(0x146)) {
        NetMsgWriteU16(id);
        NetMsgEnd();
    }
    ChangeState(player, new (player) StateCCPWaitMessage);
}

// The shortcut menu entries.
int CControllablePlayer::ActionMenuItemStatus::Run(void* user) {
    ((CControllablePlayer*)user)->V11C();
    return 0;
}

void CControllablePlayer::ActionMenuItemStatus::DrawButton(const MenuPoint& pos) {
}

bool CControllablePlayer::ActionMenuItemTechnique::IsUsable(void* user) {
    CControllablePlayer* player = (CControllablePlayer*)user;
    if (player->mCondition.mSlots[0xB] == 0x10) {
        return 1;
    }
    return !((Condition*)(player->V4C()))->IsActionLocked();
}

int CControllablePlayer::ActionMenuItemTechnique::Run(void* user) {
    ((CControllablePlayer*)user)->V120();
    return 0;
}

void CControllablePlayer::ActionMenuItemTechnique::DrawButton(const MenuPoint& pos) {
}

int CControllablePlayer::BindMenuItemAttack::Run(void* user) {
    CControllablePlayer* player = (CControllablePlayer*)user;
    MenuCallback callback = {(int (*)(void*))fn_3_1CEE4, 0};
    void* menu = fn_80013694(0x2C);
    if (menu) {
        int a = 4;
        fn_3_6B458(menu, player, player->mMenu, &callback, &a, player);
    }
    return 0;
}

bool CControllablePlayer::BindMenuItemAttack::IsUsable(void* user) {
    CControllablePlayer* player = (CControllablePlayer*)user;
    bool usable = false;
    Condition* cond = &player->mCondition;
    if (!cond->IsActionLocked() && cond->mSlots[2] != 3) {
        usable = true;
    }
    return usable;
}

int CControllablePlayer::BindMenuItemDefense::Run(void* user) {
    StruggleBind((CControllablePlayer*)user);
    return 1;
}

bool CControllablePlayer::BindMenuItemDefense::IsUsable(void* user) {
    bool usable;
    CControllablePlayer* player = (CControllablePlayer*)user;
    Condition* cond = &player->mCondition;
    if (cond->IsActionLocked() || cond->mSlots[2] == 3) {
        return 0;
    }
    usable = false;
    if (!player->V74() && !player->V78()) {
        usable = true;
    }
    return usable;
}

int CControllablePlayer::BindMenuItemEscape::Run(void* user) {
    u16 id;
    CControllablePlayer* player = (CControllablePlayer*)user;
    if (((u8*)&player->mCondition)[2] == 3) {
        id = player->mId;
        if (NetMsgBegin(0x147)) {
            NetMsgWriteU16(id);
            NetMsgWriteU8(1);
            NetMsgEnd();
        }
        ChangeState(player, new (player) StateCCPWaitMessage);
    } else {
        MenuCallback callback = {(int (*)(void*))fn_3_1CF0C, 0};
        void* menu = fn_80013694(0x34);
        if (menu) {
            fn_3_6B01C(menu, player, player->mMenu, &callback, player);
        }
        return 0;
    }
    return 1;
}

// Whether the player can break free: not linked to another creature and
// not locked by a condition.
static inline bool CanStruggle(CControllablePlayer* player) {
    bool usable = false;
    bool held = false;
    if (player->V74() || player->V78()) {
        held = true;
    }
    if (!held && !((Condition*)(player->V4C()))->IsActionLocked()) {
        usable = true;
    }
    return usable;
}

bool CControllablePlayer::BindMenuItemEscape::IsUsable(void* user) {
    CControllablePlayer* player = (CControllablePlayer*)user;
    if (((u8*)&player->mCondition)[2] == 3) {
        mLabel = lbl_3_rodata_26E40;
        return 1;
    }
    mLabel = lbl_3_rodata_26E3C;
    return CanStruggle(player);
}

CControllablePlayer::BmiRingAttack::BmiRingAttack() {
}

const char* CControllablePlayer::BmiRingAttack::GetLabel(void* user) {
    return lbl_3_rodata_26E34;
}

int CControllablePlayer::BmiRingAttack::IsEnabled(void* user) {
    CControllablePlayer* player = (CControllablePlayer*)user;
    int usable = 0;
    Condition* cond = &player->mCondition;
    if (!cond->IsActionLocked() && cond->mSlots[2] != 3) {
        usable = 1;
    }
    return usable;
}

int CControllablePlayer::BmiRingAttack::Run(void* user, Menu* menu) {
    CControllablePlayer* player = (CControllablePlayer*)user;
    MenuCallback callback = {(int (*)(void*))fn_3_1CEE4, 0};
    void* m = fn_80013694(0x2C);
    if (m) {
        int a = 4;
        fn_3_6B458(m, player, ((void**)menu)[1], &callback, &a, player);
    }
    return 0;
}

// The power a direct attack costs (as STechniqueDirectAttack.inc's AttackCost).
static inline int AttackCost(int skill, u8 level) {
    int base;
    if (skill == 0) {
        return 0;
    }
    switch (level) {
    case 1:
    case 2:
    case 3:
        base = 14;
        break;
    default:
        base = 13.5 * (level - 1) - 23.5;
        break;
    }
    f32 p = pow((f32)((skill - 1) / 33.0), 0.26f);
    int cost = base * (1.0 + skill / 12.0f) / (3.0 + 37.0 * (1.0 - p));
    return cost < 1 ? 1 : cost;
}

// The power the attack costs, if the player has it.
const char* CControllablePlayer::BmiRingAttack::GetHelp(void* user) {
    static char sHelp[0x80];
    static char sCost[0x20];
    CCreature* player = (CCreature*)user;
    int skill = player->m20;
    u8 level = player->mLevel;
    s16 cost = AttackCost(skill, level);
    if (cost > 0 && player->mPower >= cost) {
        fn_8001B56C(cost, sCost);
        sprintf(sHelp, "\x82\xC4\x82\xC2\x82\xC8\x82\xAC\x82\xCC\x82\xBF\x82\xA9\x82\xE7\x82\xC5 "
                       "\x82\xC2\x82\xE6\x82\xA2\x82\xB1\x82\xA4\x82\xB0\x82\xAB\x81\x46 %s\x83\x70\x83\x45",
                sCost);
        return sHelp;
    }
    return 0;
}

CControllablePlayer::BmiRingDefense::BmiRingDefense() {
}

const char* CControllablePlayer::BmiRingDefense::GetLabel(void* user) {
    return lbl_3_rodata_26E38;
}

int CControllablePlayer::BmiRingDefense::IsEnabled(void* user) {
    int enabled;
    CControllablePlayer* player = (CControllablePlayer*)user;
    Condition* cond = &player->mCondition;
    if (cond->IsActionLocked() || cond->mSlots[2] == 3) {
        return 0;
    }
    enabled = 0;
    if (!player->V74() && !player->V78()) {
        enabled = 1;
    }
    return enabled;
}

int CControllablePlayer::BmiRingDefense::Run(void* user, Menu* menu) {
    StruggleBind((CControllablePlayer*)user);
    return 1;
}

CControllablePlayer::BmiRingEscape::BmiRingEscape() {
}

const char* CControllablePlayer::BmiRingEscape::GetLabel(void* user) {
    if (((u8*)&((CControllablePlayer*)user)->mCondition)[2] == 3) {
        return lbl_3_rodata_26E40;
    }
    return lbl_3_rodata_26E3C;
}

int CControllablePlayer::BmiRingEscape::IsEnabled(void* user) {
    u8 held;
    int usable;
    CControllablePlayer* player = (CControllablePlayer*)user;
    if (((u8*)&player->mCondition)[2] == 3) {
        return 1;
    }
    usable = 0;
    held = 0;
    if (player->V74() || player->V78()) {
        held = 1;
    }
    if (!held && !((Condition*)(player->V4C()))->IsActionLocked()) {
        usable = 1;
    }
    return usable;
}

int CControllablePlayer::BmiRingEscape::Run(void* user, Menu* menu) {
    u16 id;
    CControllablePlayer* player = (CControllablePlayer*)user;
    if (((u8*)&player->mCondition)[2] == 3) {
        id = player->mId;
        if (NetMsgBegin(0x147)) {
            NetMsgWriteU16(id);
            NetMsgWriteU8(1);
            NetMsgEnd();
        }
        ChangeState(player, new (player) StateCCPWaitMessage);
    } else {
        MenuCallback callback = {(int (*)(void*))fn_3_1CF0C, 0};
        void* m = fn_80013694(0x34);
        if (m) {
            fn_3_6B01C(m, player, ((void**)menu)[1], &callback, player);
        }
        return 0;
    }
    return 1;
}

// The shortcut menus' cancel handlers.
extern "C" int fn_3_1CED4(void* user) {
    return 1;
}

extern "C" int fn_3_1CEDC(void* user) {
    return 0;
}

// The attack menu chose a binder to strike.
extern "C" int fn_3_1CEE4(CControllablePlayer* player, int unused, void* target) {
    BreakBind(player, target);
    return 3;
}

// The escape menu chose a direction (message 0x148).
extern "C" int fn_3_1CF0C(CControllablePlayer* player, int unused, const Angle* angle) {
    Angle a = *angle;
    u16 id = player->mId;
    if (NetMsgBegin(0x148)) {
        NetMsgWriteU16(id);
        NetMsgWriteFloatPtr(&a.value);
        NetMsgEnd();
    }
    ChangeState(player, new (player) StateCCPWaitMessage);
    return 3;
}

// A technique chosen in the technique menu.
extern "C" int fn_3_1CFB0(CControllablePlayer* player, MenuTechnique* menu, u8 tech) {
    int id = tech;
    player->m4BC = id;
    int cls = TechniqueClassOf(id);
    f32 facing;
    switch (id) {
    case 4:
        ChangeState(player, new (player) StateCCPWaitTalk(0xFFFF, 2));
        return 3;
    case 0x26:
    case 0xA7:
        if (player->mType != 0x4011) {
            while (true) {
            }
        }
        fn_3_2F6D8(player);
        return 0;
    case 0x27:
        if (player->mType != 0x4011) {
            while (true) {
            }
        }
        fn_3_2F828(player);
        return 0;
    case 0x96:
        if (player->mType != 0x4011) {
            while (true) {
            }
        }
        ChangeState(player, new (player) StateCCPWindMigration);
        return 0;
    case 0x20:
        if (player->mType != 0x4011) {
            while (true) {
            }
        }
        ChangeState(player, new (player) StateCCPWaitTeleTransport);
        return 0;
    case 0x34:
        if (player->mActive49) {
            int self = 1;
            player->UseTechnique(id, &self, player, 0);
            return 3;
        }
        break;
    case 0xE2: {
        facing = player->mFacing;
        CCreature* target = fn_3_84CF4(&cls, player);
        player->UseTechnique(0xE2, &cls, target, *(int*)&facing);
        return 3;
    }
    case 0x11:
        fn_3_1EDF4(player);
        return 0;
    case 0xE0:
        if (lbl_3_data_1B0F0 == 1) {
            MenuRingYesNo* m = new MenuRingYesNo(sYesNoCenter, player, ((MenuStack**)menu)[1], (MenuRingYesNoCallback)fn_3_1D5C8, 1, 0,
                                                 MenuPoint(0, 0), lbl_3_rodata_26BC4);
            fn_80012418(m->mFrame);
            return 0;
        }
        {
            const char* text = fn_3_205EC();
            FloatText* ft = &player->mFloatText;
            ft->ShowColored(text, gFloatTextColor);
        }
        return 1;
    case 0xE1:
        if (lbl_3_data_1B0F0 == 0) {
            MenuRingYesNo* m = new MenuRingYesNo(sYesNoCenter, player, ((MenuStack**)menu)[1], (MenuRingYesNoCallback)fn_3_1D5C8, 1, 0,
                                                 MenuPoint(0, 0), lbl_3_rodata_26BC8);
            fn_80012418(m->mFrame);
            return 0;
        }
        {
            const char* text = fn_3_205EC();
            FloatText* ft = &player->mFloatText;
            ft->ShowColored(text, gFloatTextColor);
        }
        return 1;
    }
    if (fn_3_84C70(&cls)) {
        MenuCallback callback = {(int (*)(void*))fn_3_1D470, 0};
        void* m = fn_80013694(0x2C);
        if (m) {
            fn_3_6B458(m, player, ((void**)menu)[1], &callback, &cls, player);
        }
        return 0;
    }
    CCreature* target = fn_3_84CF4(&cls, player);
    player->UseTechnique(player->m4BC, &cls, target, 0);
    return 3;
}

// A target chosen for the technique.
extern "C" int fn_3_1D470(CControllablePlayer* player, Menu* menu, CCreature* target) {
    int id = player->m4BC;
    int cls = TechniqueClassOf(id);
    if (id == 0x11) {
        Menu* list = fn_80015AAC(((MenuStack**)menu)[1], menu, -1);
        if (!list) {
            while (true) {
            }
        }
        u16 kind = cls;
        u16 me;
        u16 targetId = target->mId;
        me = player->mId;
        s32 value = *(s16*)((u8*)((void**)list)[2] + 0x34);
        if (NetMsgBegin(0x14B)) {
            NetMsgWriteU16(me);
            NetMsgWriteU8(id);
            NetMsgWriteU16(kind);
            NetMsgWriteU16(targetId);
            NetMsgWriteU32(value);
            NetMsgEnd();
        }
        ChangeState(player, new (player) StateCCPWaitMessage);
        return 3;
    }
    player->UseTechnique(id, &cls, target, 0);
    return 3;
}

extern "C" int fn_3_1D5B4(void* user, Menu* menu) {
    ((u8*)((void**)menu)[1])[0x84] = 1;
    return 1;
}

// The yes/no ring for the technique.
extern "C" int fn_3_1D5C8(CControllablePlayer* player, int choice, MenuRingYesNo* menu) {
    switch (choice) {
    case 1: {
        int id = player->m4BC;
        int cls = TechniqueClassOf(id);
        CCreature* target = fn_3_84CF4(&cls, player);
        player->UseTechnique(id, &cls, target, 0);
        return 3;
    }
    default:
        return 1;
    }
}

// Copies the techniques to the menus once the countdown ends.
extern "C" void fn_3_1D67C(CControllablePlayer* player) {
    if (player->m4B8 == 0) {
        player->mTechsShown = player->mTechs;
        player->m4B8 = -1;
    }
    if (player->m4B8 > 0) {
        player->m4B8--;
    }
}

// Whether the player can use a technique now.
u8 CTechniqueUser::CanUseTechnique(int id) {
    s16 cost = TechniqueCost(this, id);
    if (mPower < cost) {
        return 0;
    }
    if (mCondition.mSlots[2] == 3 && !IsSpell(id) && id != 4) {
        return 0;
    }
    if (mCondition.mSlots[6] == 10 && id == 4) {
        return 0;
    }
    if (V74() && id != 4) {
        return 0;
    }
    if (mActive49 && id != 4 && id != 0x34) {
        return 0;
    }
    if (mCondition.mSlots[0xB] == 0x10 && id != 4 && (u32)(id - 0x3F) > 1) {
        return 0;
    }
    if (mCondition.mSlots[0xB] == 0x11 && ((u32)(id - 0x37) <= 1 || id == 0x39)) {
        return 0;
    }
    if (GetTechnique(id).mClass == 4 && !CanGuard()) {
        return 0;
    }
    switch (id) {
    case 0xE0:
    case 0xE1:
        if (CanGuard()) {
            return 0;
        }
        break;
    case 0x41:
    case 0xA5:
        if (mCondition.mSlots[3] == 5) {
            return 0;
        }
        break;
    case 0x43:
    case 0xA6:
        if (mCondition.mSlots[3] != 5) {
            return 0;
        }
        break;

    case 0x39: {
        u8 held = 0;
        if (V74() || V78()) {
            held = 1;
        }
        if (held) {
            return 0;
        }
        if (CanGuard()) {
            return 0;
        }
        break;
    }
    case 2:
    case 0x37:
    case 0x38:
    case 0x3A:
    case 0x3B:
    case 0x3E:
    case 0xE2: {
        u8 held = 0;
        if (V74() || V78()) {
            held = 1;
        }
        if (held) {
            return 0;
        }
        break;
    }
    case 0x3F:
    case 0x40:
        if (mCondition.mSlots[0xB] == 0x21) {
            return 0;
        }
        break;
    case 0x31:
    case 0x9F:
        if (mCondition.mSlots[0xC] == 0x21) {
            return 0;
        }
        break;
    case 0x29:
    case 0x2A:
    case 0xAA:
        if (!fn_3_876C0(this)) {
            return 0;
        }
        break;
    case 0x12:
    case 0x13:
    case 0x14:
    case 0x15:
    case 0x16:
    case 0x17:
    case 0xA3:
        if (!CanGuard()) {
            return 0;
        }
        break;
    case 0xC:
    case 0x9D:
        if (CanGuard()) {
            return 0;
        }
        break;
    case 0x34:
    case 0xA0:
        if (!mActive49 && gGroundRevival[fn_3_8614C(this)] == -1) {
            return 0;
        }
        break;
    case 0x33:
        if (-1.0f == gGroundRecoverAllRate[fn_3_8614C(this)]) {
            return 0;
        }
        break;
    case 0x32:
        if (-1.0f == gGroundRecoverRate[fn_3_8614C(this)]) {
            return 0;
        }
        break;
    case 0x36:
        if (gGroundBlindness[fn_3_8614C(this)] == -1) {
            return 0;
        }
        break;
    case 0x35:
        if (-1.0f == gGroundShotRate[fn_3_8614C(this)]) {
            return 0;
        }
        break;    }
    return 1;
}

// Asks the host to use a technique (message 0x14B).
void CControllablePlayer::UseTechnique(int technique, const int* cls, CCreature* target, int arg) {
    if ((gTechniqueClass[*cls].mFlags & 3U) == 1 && !target) {
        while (true) {
        }
    }
    u16 kind;
    u16 id;
    u16 targetId = 0xFFFF;
    if (target) {
        targetId = target->mId;
    }
    id = mId;
    kind = *cls;
    if (NetMsgBegin(0x14B)) {
        NetMsgWriteU16(id);
        NetMsgWriteU8(technique);
        NetMsgWriteU16(kind);
        NetMsgWriteU16(targetId);
        NetMsgWriteU32(arg);
        NetMsgEnd();
    }
    ChangeState(this, new (this) StateCCPWaitMessage);
}

void CControllablePlayer::VD4() {
    CCreature::VD4();
    if (GetInputMode() != 7) {
        ChangeState(this, new (this) StateCCPMeditate);
    }
}

void CControllablePlayer::VD8() {
    CCreature::VD8();
    if (GetInputMode() == 13) {
        ReturnToNormal();
    }
}

void CControllablePlayer::V100(int reason) {
    CPlayer::V100(reason);
    if (GetInputMode() == 9) {
        ReturnToNormal();
    }
}

// Moves the player to to, dragging the creatures it holds along.
extern "C" void fn_3_1DE74(CControllablePlayer* player, const Vec2* to) {
    if (player->V74()) {
        while (true) {
        }
    }
    Vec2 old[CAMERA_SLOTS];
    CCreature* chain[CAMERA_SLOTS];
    u32 n = 0;
    CCreature* c = player;
    do {
        chain[n] = c;
        old[n].x = c->mPos.x;
        old[n].y = c->mPos.y;
        if (c->mHolding == 0xFFFF) {
            break;
        }
        c = fn_8001983C(gObjectTable, c->mHolding);
        n++;
    } while (n < CAMERA_SLOTS);
    player->mPos.x = to->x;
    player->mPos.y = to->y;
    u32 count = n + 1;
    if (count < 2) {
        return;
    }
    u32 i;
    u16 blocker = 0xFFFF;
    u16 escape = 0xFFFF;
    int result;
    for (i = 0; i < count - 1; i++) {
        result = fn_3_23390(chain[i], chain[i + 1], 0);
        switch (result) {
        case 2:
            if (chain[i] != player) {
                while (true) {
                }
            }
            if (player->mType != 0x4011) {
                while (true) {
                }
            }
            result = 1;
            escape = chain[i + 1]->mId;
            break;
        case 3:
            result = 1;
            blocker = chain[i + 1]->mId;
            break;
        }
        if (result != 0) {
            break;
        }
        f32 turn = NormalizeAngle(0.7853982f);
        f32 angle;
        AngleBetween(&angle, chain[i + 1], chain[i]);
        f32 facing = NormalizeAngle(angle + turn);
        if (!(chain[i + 1]->mFlags23 & 0x10)) {
            chain[i + 1]->mFacing = facing;
        }
    }
    if (result == 1) {
        i++;
        u32 last = i;
        for (; i != 0; i--) {
            int back = fn_3_23390(chain[i], chain[i - 1], 1);
            if (back == 3) {
                while (true) {
                }
            }
            if (back == 4) {
                break;
            }
            if (back == 1) {
                for (u32 j = i - 1; j < last; j++) {
                    chain[j]->mPos.x = old[j].x;
                    chain[j]->mPos.y = old[j].y;
                }
                last = i - 1;
            }
        }
    }
    fn_3_21004(player);
    for (u32 j = 1; j < count; j++) {
        CCreature* link = chain[j];
        u8 moved = 0;
        if (link->mPos.x != old[j].x || link->mPos.y != old[j].y) {
            moved = 1;
        }
        if (moved) {
            link->SetModelFlag(1);
        } else {
            link->SetModelFlag(0);
        }
        fn_3_21004(link);
    }
    if (escape != 0xFFFF) {
        player->SetControl(1, 0, 0, 0);
        u16 id = player->mId;
        if (NetMsgBegin(0x14E)) {
            NetMsgWriteU16(id);
            NetMsgWriteU16(escape);
            NetMsgEnd();
        }
        ChangeState(player, new (player) StateCCPWaitMessage);
    } else if (blocker != 0xFFFF) {
        player->SetControl(1, 0, 0, 0);
        u16 id = player->mId;
        if (NetMsgBegin(0x15B)) {
            NetMsgWriteU16(blocker);
            NetMsgWriteU16(id);
            NetMsgEnd();
        }
    }
}

// Techniques learned (count up to 0x13); the new ones are announced.
extern "C" void fn_3_1E288(CControllablePlayer* player, int count, const u8* ids, u8 announce) {
    if (count > 0x13) {
        return;
    }
    int added[0x13];
    int n = 0;
    for (int i = 0; i < count; i++) {
        int id = ids[i];
        if (player->mTechs.IndexOf(id) < 0) {
            added[n++] = id;
        }
    }
    fn_3_8BEEC(&player->mTechs);
    player->mTechs.Add(count, ids);
    if (announce) {
        char buf[0x80];
        if (n > 2) {
            sprintf(buf, lbl_3_rodata_26B60, n);
            fn_8000C728(lbl_804D6FB8, buf, 1);
        } else if (n > 0) {
            for (int i = 0; i < n; i++) {
                sprintf(buf, lbl_3_rodata_26B5C, gTechniqueNames[added[i]]);
                fn_8000C728(lbl_804D6FB8, buf, 1);
            }
        }
    }
    player->mTechsShown = player->mTechs;
}

// An event starts; a talk in progress is put aside.
extern "C" void fn_3_1E460(CControllablePlayer* player, u32 message) {
    for (CCreature* c = (CCreature*)fn_3_875A0(player); c; c = fn_3_22EC0(c, 1)) {
        c->SetModelFlag(0);
    }
    player->mTalkSaved = 0;
    if (player->GetInputMode() != 7) {
        if (message != 100000 && player->GetInputMode() == 11) {
            ((StateCCPWaitTalk*)player->mStates.Get())->Save((WaitTalkSave*)player->mTalkSave);
            player->mTalkSaved = 1;
        }
        ChangeState(player, new (player) StateCCPEvent(message));
    }
    if (player->mType == 0x4011) {
        fn_3_2C220(ToMyPlayer(player));
        for (PartyList list; !list.IsDone(); list.Next()) {
            fn_3_333A0(list.Get());
        }
    }
    if (player->mType == 0x4011) {
        CMyPlayer* me = ToMyPlayer(player);
        u8 menu = 0;
        if (me->unk72D && me->unk730 >= 4) {
            menu = 1;
        }
        if (menu) {
            fn_3_9E374(&me->unk72C);
        }
    }
}

void CControllablePlayer::V108() {
    CPlayer::V108();
    mTalkSaved = 0;
    if (GetInputMode() != 7) {
        if (GetInputMode() == 11) {
            ((StateCCPWaitTalk*)mStates.Get())->Save((WaitTalkSave*)mTalkSave);
            ReturnToNormal();
            mTalkSaved = 1;
        } else {
            ReturnToNormal();
        }
    }
    fn_80015854((MenuStack*)mMenu);
    fn_80015854(fn_80015538(4));
}

void CControllablePlayer::V10C() {
    CPlayer::V10C();
    if (GetInputMode() == 7) {
        ReturnToNormal();
    }
}

// The event is over: a talk put aside resumes.
void CControllablePlayer::V130() {
    if (GetInputMode() == 8) {
        ReturnToNormal();
    }
    if (GetInputMode() != 7 && mTalkSaved) {
        ChangeState(this, new (this) StateCCPWaitTalk(0xFFFF, 2, 1));
        ((StateCCPWaitTalk*)mStates.Get())->Load((WaitTalkSave*)mTalkSave);
        mTalkSaved = 0;
    }
}

extern "C" void fn_3_1E7DC(CCreature* player, const u8* msg) {
    fn_3_1F99C(player, *(const s16*)(msg + 2), 0);
}

extern "C" void fn_3_1E804(CControllablePlayer* player) {
    player->m444 = 0;
    if (player->GetInputMode() != 13) {
        if (player->VC0()) {
            ChangeState(player, new (player) StateCCPWaitConnectHands);
        } else if (player->GetInputMode() == 8) {
            player->ReturnToNormal();
        }
    }
}

extern "C" void fn_3_1E8D8(CControllablePlayer* player, const u8* msg) {
    player->m444 = msg[2];
}

// A message about the party (0x10-0x12) for the log.
extern "C" void fn_3_1E8E4(CControllablePlayer* player, const u8* msg) {
    switch (msg[2]) {
    case 0x10:
        fn_8000C728(lbl_804D6FB8, lbl_3_rodata_269C8, 1);
        break;
    case 0x11:
        fn_8000C728(lbl_804D6FB8, lbl_3_rodata_269CC, 1);
        break;
    case 0x12:
        fn_8000C728(lbl_804D6FB8, lbl_3_rodata_269D0, 1);
        break;
    }
}

// The wind migration destinations.
extern "C" void fn_3_1E990(CControllablePlayer* player, const u8* msg) {
    if (((const s8*)msg)[2]) {
        CMyPlayer* me = player->mType == 0x4011 ? (CMyPlayer*)player : 0;
        if (!me) {
            return;
        }
        WindDestinations dests;
        dests.mBits[0] = 0;
        memcpy(&dests, msg + 3, 1);
        if (dests.None()) {
            fn_8000C728(lbl_804D6FB8, gMsgNoWindDestination, 1);
        } else {
            OpenWindMenu(MenuSize(0xF0, 0x78), me, RemoteMenu(me), 1, &dests);
        }
    } else {
        ActionStateCCP* state = (ActionStateCCP*)player->mStates.Get();
        if (state->GetId() == 6) {
            ((StateCCPWindMigrationApi*)player->mStates.Get())->SetDestinations((const WindDestinations*)(msg + 3));
        }
    }
}

// The jintori status window.
#pragma push
#pragma optimization_level 2
#pragma push
#pragma opt_common_subs off
extern "C" void fn_3_1EAD8(CControllablePlayer* player, const u8* msg) {
    int count = (s8)msg[2];
    if (count > 13) {
        while (true) {
        }
    }
    u8 pairs[13][2];
    for (s8 i = 0; i < count; i++) {
        u8* pair = pairs[i];
        pair[0] = msg[3 + i];
        pair[1] = msg[0x10 + i];
    }
    ActionStateCCP* state = (ActionStateCCP*)player->mStates.Get();
    if (state->GetId() == 14) {
        ((StateCCPMenuJintoriStatus*)player->mStates.Get())->OpenWindow(player, (s8)msg[2], pairs[0]);
    }
}
#pragma pop
#pragma pop

extern "C" void fn_3_1EBB0(CControllablePlayer* player) {
    ChangeState(player, new (player) StateCCPEscaped);
}

extern "C" void fn_3_1EC18(CControllablePlayer* player, const u8* msg) {
    fn_3_1E460(player, *(const u32*)(msg + 4));
}

// The event is over.
extern "C" void fn_3_1EC3C(CControllablePlayer* player, const u8* msg) {
    if (player->GetInputMode() == 7 && ((const s8*)msg)[2]) {
        StateCCPEvent* event = (StateCCPEvent*)player->mStates.Get();
        event->mKeepCamera = 1;
    }
    if (player->GetInputMode() == 7 && player->mTalkSaved) {
        ChangeState(player, new (player) StateCCPWaitTalk(0xFFFF, 2, 1));
        ((StateCCPWaitTalk*)player->mStates.Get())->Load((WaitTalkSave*)player->mTalkSave);
        player->mTalkSaved = 0;
    } else {
        player->ReturnToNormal();
    }
}

extern "C" void fn_3_1ED68(CControllablePlayer* player, const u8* msg) {
    u8 on = ((const s8*)msg)[2] != 0;
    // mHud.mEnabled, stored by offset (a field access codes differently)
    ((u8*)player->GetData())[0x820 + sizeof(PlayerDataTargeting) + 0x1E] = on;
}

extern "C" void fn_3_1EDB8(CControllablePlayer* player) {
    if (player->GetInputMode() == 8) {
        player->ReturnToNormal();
    }
}

extern "C" {
bool fn_3_1EEE8(CCreature* user, MenuScrollVariable* menu, s16 index, const char** label);
int fn_3_1EF14(CControllablePlayer* user, MenuScrollVariable* menu);
int fn_3_1EFA8(void* user, MenuScrollVariable* menu);
}

// The field technique menu.
extern "C" void fn_3_1EDF4(CControllablePlayer* player) {
    static MenuScrollVariableStrategy::Item sItems[5];
    for (int i = 0; i < 5; i++) {
        sItems[i].mLabel = lbl_3_data_50C4[i];
        sItems[i].mCheck = (MenuScrollVariableStrategy::Check)fn_3_1EEE8;
        sItems[i].mHandler = (MenuScrollVariableStrategy::Handler)fn_3_1EF14;
    }
    static MenuScrollVariableStrategy::Desc sDesc = {{0, 0x14, 0xD8, 0, 0, 1}, sItems,
                                                     (MenuScrollVariableStrategy::CancelHandler)fn_3_1EFA8};
    static s8 sInit;
    if (!sInit) {
        sDesc.mGrid.mCount = 5;
        sDesc.mGrid.mHeight = 0x83;
        sDesc.mGrid.mRows = 5;
        sInit = 1;
    }
    new MenuScrollVariable(MenuPoint(0x9C, 0x1E), player, OwnerMenu(player), &sDesc);
    ((u8*)player->mMenu)[0x84] = 1;
}

// Whether the player's level allows the entry.
extern "C" bool fn_3_1EEE8(CCreature* user, MenuScrollVariable* menu, s16 index, const char** label) {
    return user->mExp >= lbl_3_data_5090[index];
}

extern "C" int fn_3_1EF14(CControllablePlayer* user, MenuScrollVariable* menu) {
    int cls = TechniqueClassOf(0x11);
    MenuCallback callback = {(int (*)(void*))fn_3_1D470, 0};
    void* m = fn_80013694(0x2C);
    if (m) {
        fn_3_6B458(m, user, ((void**)menu)[1], &callback, &cls, user);
    }
    return 0;
}

extern "C" int fn_3_1EFA8(void* user, MenuScrollVariable* menu) {
    return 1;
}

// The creature as a controllable player (hangs otherwise).
extern "C" CControllablePlayer* fn_3_1EFB0(CCreature* creature) {
    bool controllable = false;
    u16 type = creature->mType;
    if (type == 0x4011 || type == 0x4012) {
        controllable = true;
    }
    if (!controllable) {
        while (true) {
        }
    }
    return (CControllablePlayer*)creature;
}


inline void CControllablePlayer::BindMenuItemEscape::Draw(const MenuPoint& pos, MenuFrame* frame) {
    fn_8002DF28(pos.x, pos.y, 0, mLabel);
}

inline void CControllablePlayer::BindMenuItemDefense::Draw(const MenuPoint& pos, MenuFrame* frame) {
    fn_8002DF28(pos.x, pos.y, 0, lbl_3_rodata_26E38);
}

inline void CControllablePlayer::BindMenuItemAttack::Draw(const MenuPoint& pos, MenuFrame* frame) {
    fn_8002DF28(pos.x, pos.y, 0, lbl_3_rodata_26E34);
}

inline void CControllablePlayer::ActionMenuItemTechnique::Draw(const MenuPoint& pos, MenuFrame* frame) {
    fn_8002DF28(pos.x, pos.y, 0, lbl_3_rodata_26E04);
}

inline void CControllablePlayer::ActionMenuItemStatus::Draw(const MenuPoint& pos, MenuFrame* frame) {
    fn_8002DF28(pos.x, pos.y, 0, lbl_3_rodata_26DF8);
}
