#ifndef GAME_STATECCP_H
#define GAME_STATECCP_H

#include "types.h"
#include "game/NetMsg.h"
#include "game/CCreature.h"
#include "game/TState.h"

#include "game/main/Pad.h"

extern "C" {
void fn_80021EEC(int a, struct PlayerPad* pad);  // update the pad (main.dol)
}

inline u8 PadAnyFaceHeld(PlayerPad* pad) {
    return fn_80022DE0(pad) ? (lbl_8030A138[pad->mPort].mButtons & 0xF) != 0 : 0;
}

// What the HUD points at: a creature (mode 1) or one of the zone's places
// (mode 2). Placeholder names.
struct HudTarget {
    /* 0x0 */ int mMode; // 0: nothing
    /* 0x4 */ union {
        u16 mId;    // mode 1: the creature's object ID
        u32 mIndex; // mode 2: the place's index
    };
    /* 0x8 */ union {
        u16 mPlace; // mode 2: the place's ID
        u32 m8;     // (a copy moves the whole word)
    };
};

// The marker over what the HUD points at (unk_018F54.cpp): a model and its
// animation, put over a creature's head or a place. Placeholder names.
struct HudMarker {
    /* 0x0 */ struct ModelSkeleton* mModel;
    /* 0x4 */ void* mAnim;
    /* 0x8 */ u8 mShown;
};
extern "C" {
HudMarker* fn_3_18F54(HudMarker* m);                   // its constructor
HudMarker* fn_3_19100(HudMarker* m, s16 flags);        // its destructor
void fn_3_19160(HudMarker* m, class CCreature* c);     // over a creature (0: hidden)
void fn_3_191C8(HudMarker* m, const struct Vec3* pos); // over a point
void fn_3_19254(HudMarker* m);                         // hidden
}

// The local player's HUD tracker (unk_039810.cpp): picks the creature or
// place in front of the player. Placeholder names.
class PlayerHud {
public:
    PlayerHud();                 // fn_3_39810
    ~PlayerHud();                // fn_3_39844
    void Init(class CControllablePlayer* owner); // fn_3_3989C
    void Update();               // fn_3_398C0
    void Close();                // fn_3_39B18
    class CCreature* Target();   // fn_3_3A078: the creature pointed at, if any

    /* 0x00 */ class CControllablePlayer* mOwner;
    /* 0x04 */ HudMarker mMarker;
    /* 0x10 */ HudTarget mTarget;
    /* 0x1C */ u16 mNamed; // the creature whose name it shows (0xFFFF: none)
    /* 0x1E */ s8 mEnabled;
};

// Per-player data returned by CControllablePlayer::GetData (MenuItemShortcut.cpp,
// two of them: the player and the sub player). Placeholder names. The
// targeting is 0x20 smaller in the alone module (18 marks, not 35).
struct TechniqueTargeting;
extern "C" void fn_3_55370(TechniqueTargeting* t); // its setup (unk_055370.cpp)
struct PlayerDataTargeting {
    PlayerDataTargeting() { fn_3_55370((TechniqueTargeting*)this); }
#ifdef MODULE_ALONE
    u8 unk0[0xB140 - 0x820];
#else
    u8 unk0[0xB160 - 0x820];
#endif
};
struct PlayerData {
    PlayerData();  // MenuItemShortcut.cpp
    ~PlayerData();

    /* 0x0000 */ u8 mAimModelBuffer[0x400];
    /* 0x0400 */ u8 mAimAnimBuffer[0x400];
    /* 0x0800 */ struct ModelSkeleton* mAimModel; // the HUD's aim model
    /* 0x0804 */ void* mAimAnim;
    /* 0x0808 */ u8 unk808[0x18];
    /* 0x0820 */ PlayerDataTargeting mTargeting; // a TechniqueTargeting (unk_055370.cpp)
    /* 0xB160 */ PlayerHud mHud; // alone: 0xB140
};

// The local player (CControllablePlayer.cpp). Only the fields used so far.
#include "game/BindList.h"

// A state handler whose state buffers live elsewhere; its data comes first,
// the vtable at +0x10. Placeholder field names.
template <class T>
class TStateHandlerExtBuf {
public:
    TStateHandlerExtBuf() : mState(0), mOwner(0) {}
    ~TStateHandlerExtBuf() {}

    /* 0x00 */ TState<T>* mState;
    /* 0x04 */ T* mOwner;
    /* 0x08 */ u8* mBufA; // the two state buffers, used in turn
    /* 0x0C */ u8 mBufB0[1]; // with the next three bytes, the second buffer (see BufB)
    /* 0x0D */ s8 mNoExp;    // CControllablePlayer+0x411, as TargetFilterProvideExp reads it (placeholder)
    /* 0x0E */ u8 mBufB2[2];
    u8* BufB() const { return *(u8* const*)mBufB0; }
    /* 0x10 */ // vtable
    virtual TState<T>* Get() { return mState; }
};

// A player (CPlayer.cpp): the common base of the local and remote players.
// Adds the virtual slots 0xE0-0x10C. Placeholder names.
class CPlayer : public CCreature {
public:
    CPlayer(u16 id, int type, int a, int b, int c, int d, s16 e, s16 f); // fn_3_33BD8
    ~CPlayer() {}
    static void* operator new(unsigned long size); // fn_3_33CAC: from the object table

    virtual void VDC();                 // fn_3_33CF8

    // Inline overrides; their weak copies landed in other units.
    virtual u8 V80() { return 1; } // slot 0x80 (CanConnect)
    virtual FlagAndValue* V88() { return (FlagAndValue*)&m400; }
    virtual FlagAndValue* V8C() { return (FlagAndValue*)&m400; }
    virtual u8 VC0() { return mWarn != 0; }
    virtual void SetStats(int a, int b, s16 c); // fn_3_33D94
    virtual void VB0(const Vec2* to);           // EscapeTo (fn_3_351B0)

    // CCreature overrides (CPlayer.cpp).
    virtual u8 V58(void* camera, const Vec2* to); // fn_3_33DF0
    virtual u8 V64(Creature* other);         // fn_3_340E8 (IsAlly)
    virtual u8 CanGuard() const;                   // fn_3_3411C
    virtual u8 V70() const;                        // fn_3_3524C
    virtual u8 VA0();                        // fn_3_341DC
    virtual void VA8();                      // fn_3_35120
    virtual struct BinderList VA4(int flags); // fn_3_34524
    virtual void VBC();                      // fn_3_35458
    virtual int VCC();                       // fn_3_359CC

    virtual void VE0(CCreature* monster) {} // a monster starts binding it
    virtual void VE4(CCreature* monster) {} // and stops
    virtual void VE8(CCreature* monster);
    virtual void VEC(CCreature* monster);
    virtual void VF0(CCreature* monster); // BindMonster (fn_3_349D4): a monster binds it
    virtual void VF4();
    virtual void VF8() {}
    virtual void VFC(const f32* angle); // starts holding a monster
    virtual void V100(int reason);      // EndHold (fn_3_35584): lets go
    virtual void V104() {}
    virtual void V108();                // fn_3_35A74
    virtual void V10C();                // fn_3_35A78

    /* 0x3B8 */ BindList mBinders; // the creatures binding this player
    /* 0x3FC */ s16 mWarnTimer; // placeholder
    /* 0x3FE */ s8 mWarn;       // placeholder
    /* 0x3FF */ u8 unk3FF;
    /* 0x400 */ u8 m400;        // placeholder
    /* 0x401 */ u8 unk401;
    /* 0x402 */ s16 m402;       // placeholder
};

class TechniqueArray;

class TechniqueArrayObserver {
public:
    virtual ~TechniqueArrayObserver() = 0;
    virtual void OnChanged(TechniqueArray* techs) = 0;
};

inline TechniqueArrayObserver::~TechniqueArrayObserver() {}

// The player's techniques (CControllablePlayer+0x448, and a copy for the
// menus at +0x480; unk_08BDC4.cpp). Names are placeholders.
struct TechniqueArray {
    TechniqueArray() {
        mCount = 0;
        mObserver = 0;
    }
    TechniqueArray& operator=(const TechniqueArray& other) {
        if (this != &other) {
            *(Ids*)mIds = *(const Ids*)other.mIds;
            mCount = other.mCount;
            Notify();
        }
        return *this;
    }

    bool Add(int count, const u8* ids);    // fn_3_8BDC4
    bool Remove(int count, const u8* ids); // fn_3_8BE58
    static int CountIds(const u8* ids);  // fn_3_8C02C (placeholder)
    u8 AddOne(u8 id);                    // fn_3_8C088: whether it was added
    u8 RemoveOne(u8 id);                 // fn_3_8C100: whether it was there
    void Sort();
    void AddObserver(TechniqueArrayObserver* observer);
    void RemoveObserver(TechniqueArrayObserver* observer);
    void Notify();                       // fn_3_8C1C4: tells the observer
    int IndexOf(u8 id) const {
        for (int i = 0; i < mCount; i++) {
            if (id == mIds[i]) {
                return i;
            }
        }
        return -1;
    }

    // The IDs as one block (they are copied by words).
    struct Ids {
        u8 mBytes[0x2E];
    };
    /* 0x00 */ u8 mIds[0x30]; // up to 0x2E
    /* 0x30 */ int mCount;
    /* 0x34 */ TechniqueArrayObserver* mObserver;
};

struct MenuPoint;
class MenuFrame;

// An entry of a shortcut menu (RTTI MenuItem and MenuItemShortcut; the
// virtuals are the ones of Menu.h's MenuShortcutItem).
class MenuItem {
public:
    virtual void Draw(const MenuPoint& pos, MenuFrame* frame) {}
    virtual int Run(void* user) { return 0; }
};
class MenuItemShortcut : public MenuItem {
public:
    MenuItemShortcut() : mButton(0) {}
    virtual void DrawButton(const MenuPoint& pos) {}
    virtual u32 GetButton() { return mButton; }
    virtual bool IsUsable(void* user) { return 1; }

    /* 0x4 */ u32 mButton;
};

class Menu;

class CControllablePlayer : public CPlayer {
public:
    // The entries of the player's shortcut menus (CControllablePlayer.cpp).
    class ActionMenuItemStatus : public MenuItemShortcut {
    public:
        inline virtual void Draw(const MenuPoint& pos, MenuFrame* frame); // CControllablePlayer.cpp, inline (Run is the key function)
        virtual int Run(void* user);
        virtual void DrawButton(const MenuPoint& pos);
    };
    class ActionMenuItemTechnique : public MenuItemShortcut {
    public:
        inline virtual void Draw(const MenuPoint& pos, MenuFrame* frame); // CControllablePlayer.cpp, inline (Run is the key function)
        virtual int Run(void* user);
        virtual void DrawButton(const MenuPoint& pos);
        virtual bool IsUsable(void* user);
    };
    // The entries of the bind ring menu (CControllablePlayer.cpp).
    class BmiRingAttack;
    class BmiRingDefense;
    class BmiRingEscape;

    class BindMenuItemAttack : public MenuItemShortcut {
    public:
        inline virtual void Draw(const MenuPoint& pos, MenuFrame* frame); // CControllablePlayer.cpp, inline (Run is the key function)
        virtual int Run(void* user);
        virtual bool IsUsable(void* user);
    };
    class BindMenuItemDefense : public MenuItemShortcut {
    public:
        inline virtual void Draw(const MenuPoint& pos, MenuFrame* frame); // CControllablePlayer.cpp, inline (Run is the key function)
        virtual int Run(void* user);
        virtual bool IsUsable(void* user);
    };
    class BindMenuItemEscape : public MenuItemShortcut {
    public:
        inline virtual void Draw(const MenuPoint& pos, MenuFrame* frame); // CControllablePlayer.cpp, inline (Run is the key function)
        virtual int Run(void* user);
        virtual bool IsUsable(void* user);

        /* 0x8 */ const char* mLabel; // escape or struggle
    };

    // Runs the player's action states (+0x404).
    class ActionStateCCPHandler : public TStateHandlerExtBuf<CControllablePlayer> {
    public:
        virtual TState<CControllablePlayer>* Get(); // fn_3_1C364
    };

    CControllablePlayer(u16 id, int type, int a, int b, int c, int d, s16 e, s16 f, const u8* techs);
    void UpdateShownHp();    // fn_3_1AAC8: eases the shown HP toward the HP (placeholder)
    void UpdateShownPower(); // fn_3_1ABC4 (placeholder)
    void SetControlLater(int a, int b); // fn_3_1ADD8 (placeholder)
    ~CControllablePlayer() {}

    void SetInputMode(u8 mode); // fn_3_1C400 (placeholder)

    // CCreature and CPlayer overrides (CControllablePlayer.cpp).
    virtual void V90();                              // fn_3_1AA94
    virtual void SetStats(int a, int b, s16 c);      // fn_3_1ACC0
    virtual u8 SetControl(int a, int b, int c, int d); // fn_3_1ADB0
    virtual void VA8();                              // fn_3_1C0EC
    virtual void VAC(s16 hp, s16 power);             // fn_3_1C1A8
    virtual void VB0(const Vec2* to);                // fn_3_1C05C
    virtual void VD4();                              // fn_3_1DD68
    virtual void VD8();                              // fn_3_1DDEC
    virtual void VDC();                              // fn_3_1C410
    virtual void VE0(CCreature* monster);            // fn_3_1B708
    virtual void VE4(CCreature* monster);            // fn_3_1B70C
    virtual void VF0(CCreature* monster);            // fn_3_1BD08
    virtual void VF8();                              // fn_3_1BF00
    virtual void V100(int reason);                   // fn_3_1DE30
    virtual void V108();                             // fn_3_1E604
    virtual void V10C();                             // fn_3_1E6A4

    void ReturnToNormal(); // back to StateCCPNormal (fn_3_1C1EC)
    u8 CanStartTalk();     // CMyPlayer_2 fn_3_2D4D8
    void StartTalk();      // opens the keyboard for a chat line (fn_3_2D510)
    void CancelInput();    // fn_3_33EA4, in CPlayer.cpp (placeholder)
    u8 IsBusy();           // fn_3_33F18, in CPlayer.cpp (placeholder)
    u8 CanWalk();          // fn_3_1AE24: walks by the pad (placeholder)
    void WalkTo(const Vec2* to, int mode); // fn_3_1B51C (placeholder)
    f32 AreaDistance(const Vec2* pos);      // fn_3_1B570 (placeholder)
    s16 BumpDelay(CCreature* other);       // fn_3_1B5CC (placeholder)
    u8 CanAct();                           // fn_3_1B67C (placeholder)
    void SeekBinder();                     // fn_3_1B754: binds the nearest free monster (placeholder)
    u8 CanReach(CCreature* monster);       // fn_3_1BA0C (placeholder)
    int GetInputMode();    // fn_3_1C30C (placeholder)
    void UseTechnique(int technique, const int* cls, CCreature* target, int arg); // fn_3_1DC68 (placeholder)

    // The controllable player's own virtuals (slots 0x110-0x130); 0x110-0x128
    // are pure (CCreature's VD0 stays pure too). Placeholders.
    virtual struct PlayerData* GetData() = 0;                       // slot 0x110
    virtual void StartWalk() = 0;                                   // slot 0x114
    virtual void Walk(const Vec2* from, const Vec2* to, u8 a) = 0;  // slot 0x118
    virtual Menu* V11C() = 0;
    virtual Menu* V120() = 0;
    virtual Menu* OpenMainMenu() = 0;                                // slot 0x124
    virtual Menu* V128() = 0;
    virtual u8 IsActing() { return 0; }                             // slot 0x12C
    virtual void V130();

    /* 0x404 */ ActionStateCCPHandler mStates;
    /* 0x418 */ PlayerPad mPad;
    /* 0x420 */ f32 m420;          // placeholder
    /* 0x424 */ s16 mShownHp;      // eases toward the HP
    /* 0x426 */ s16 mHpStep;
    /* 0x428 */ s16 mShownPower;   // eases toward the power
    /* 0x42A */ s16 mPowerStep;
    /* 0x42C */ u8 mWalkFlag;
    /* 0x42D */ u8 unk42D;
    /* 0x42E */ u16 mTarget42E; // 0xFFFF: none
    /* 0x430 */ u8 m430;           // placeholder
    /* 0x431 */ u8 unk431[3];
    /* 0x434 */ f32 m434;          // placeholder
    /* 0x438 */ f32 mBlockedFacing; // placeholder
    /* 0x43C */ s8 mBlocked;         // frames blocked (placeholder)
    /* 0x43D */ s8 mConfusedTimer;   // placeholder
    /* 0x43E */ u8 mBumpTimer;       // placeholder
    /* 0x43F */ u8 mPushTimer;       // placeholder
    /* 0x440 */ u8 mBumps;           // placeholder
    /* 0x441 */ u8 mControlDelay;  // placeholder
    /* 0x442 */ u8 m442;           // placeholder
    /* 0x443 */ u8 mWarping;
    /* 0x444 */ s8 m444;           // placeholder
    /* 0x445 */ u8 unk445[3];
    /* 0x448 */ TechniqueArray mTechs;      // the techniques known
    /* 0x480 */ TechniqueArray mTechsShown; // a copy for the menus
    /* 0x4B8 */ s16 m4B8;          // placeholder
    /* 0x4BA */ u8 unk4BA[2];
    /* 0x4BC */ int m4BC;          // placeholder
    /* 0x4C0 */ s8 mTalkSaved;     // a talk was put aside for an event
    /* 0x4C1 */ u8 unk4C1[3];
    /* 0x4C4 */ u8 mTalkSave[0x6E8 - 0x4C4]; // the WaitTalkSave of that talk
    /* 0x6E8 */ void* mMenu; // the menu system (main.dol), placeholder
};

// The local player's own class (CMyPlayer.cpp). Placeholder names.
class CMyPlayer : public CControllablePlayer {
public:
    u8 OnHPZero(); // fn_3_2FFE8: runs a shortcut pressed while the HP is zero
    void UseItemTechnique(CControllablePlayer* owner, struct CItem* item, int a, int choice); // fn_3_2D1F0

    int GetMoney(); // fn_3_2C58C (placeholder)

    /* 0x6EC */ s16 mIdleTimer; // frames between idle notices to the host
    /* 0x6EE */ u8 unk6EE[2];
    /* 0x6F0 */ struct PlayerBag* mBag;
    /* 0x6F4 */ class CMoneyItem* mMoney;
    /* 0x6F8 */ u16 mDuplicated; // the item to duplicate
    /* 0x6FA */ s8 mBindersDown; // the bind ring was closed: it reopens on a button
    /* 0x6FB */ u8 m6FB;
    /* 0x6FC */ s8 mTimeoutShown; // the time-out message is open
    /* 0x6FD */ s8 mTimeoutClosed;
    /* 0x6FE */ u8 unk6FE[0x12];
    /* 0x710 */ int m710;
    /* 0x714 */ u16 m714; // the picked item's index
    /* 0x716 */ u8 unk716[2];
    /* 0x718 */ class MyBackpackObserver* mBagObserver; // told when the backpack changes
    /* 0x71C */ s16 mLevelUpTimer; // frames until the level-up window opens
    /* 0x71E */ u8 mLevelFrom;
    /* 0x71F */ u8 mLevelTo;
    /* 0x720 */ class MenuLevelUp* mLevelUp; // the open level-up window
    /* 0x724 */ void* mMenu724;
    /* 0x728 */ u16 m728;
    /* 0x72A */ u8 unk72A[2];
    /* 0x72C */ u8 unk72C; // an object of its own (placeholder)
    /* 0x72D */ u8 unk72D;
    /* 0x72E */ u8 unk72E[2];
    /* 0x730 */ u32 unk730;
    /* 0x734 */ u8 unk734[0x30];
    /* 0x764 */ int m764;
    /* 0x768 */ int m768;
    /* 0x76C */ u8 unk76C[0x10];
    /* 0x77C */ int m77C;
    /* 0x780 */ s16 m780;
    /* 0x782 */ u8 m782;
    /* 0x783 */ u8 unk783;
    /* 0x784 */ void* mRemoteMenu; // menu system used for another player's request
    /* 0x788 */ void* m788;
    /* 0x78C */ void* m78C;
    /* 0x790 */ u8 mSlots[0xC]; // a SlotArray3: the equipped items
    /* 0x79C */ int m79C;
    /* 0x7A0 */ u16 m7A0[3];
    /* 0x7A6 */ u8 m7A6;
    /* 0x7A7 */ u8 unk7A7;
    /* 0x7A8 */ class Menu* mBondMenu; // the bond item menu, while open

    CMyPlayer(u16 id, int a, int b, int c, int d, s16 e, s16 f, u8 level, int exp, int techs);
    virtual ~CMyPlayer();
    virtual const char* GetName();
    virtual int GetHitBonus();
    virtual int GetEvadeBonus();
    virtual int V24();
    virtual int V28();
    virtual int V2C();
    virtual int V30();
    virtual int V34();
    virtual int V38();
    virtual int* GetCharge(); // fn_3_29B18, in CMyPlayer.cpp
    virtual int* V40(); // placeholder
    virtual struct CreatureWeapon* GetWeapon();
    virtual u16* V48();
    virtual void V90();
    virtual void V98(int a, int b);
    virtual void VA8();
    virtual void VAC(s16 hp, s16 power);
    virtual class SlotArray3* VB8();
    virtual void VC8(CCreature* other, int a);
    virtual int VD0();
    virtual void VDC();
    virtual void VE8(CCreature* monster);
    virtual void VEC(CCreature* monster);
    virtual void V108();
    virtual PlayerData* GetData();
    virtual void StartWalk();
    virtual void Walk(const Vec2* from, const Vec2* to, u8 a);
    virtual Menu* V11C();
    virtual Menu* V120();
    virtual Menu* OpenMainMenu();
    virtual Menu* V128();
    virtual u8 IsActing();

    class Item* GetEquipped(int slot); // fn_3_2CE88
};
CMyPlayer* ToMyPlayer(CControllablePlayer* player); // fn_3_322B4: hangs unless kind 0x4011

// A remote player (kind 0x4013). Placeholder names.
class CNetPlayer : public CPlayer {
public:
    CNetPlayer(u16 id, int kind, int b, int c, int d, s16 e, s16 f, u8 level, int exp, int name, u8 showName,
               u8 named, int equips); // name: a string, equips: three item IDs
    virtual ~CNetPlayer();
    virtual const char* GetName();
    virtual int* GetCharge();             // CMyPlayer.cpp
    virtual CreatureWeapon* GetWeapon();  // CAbio_2.cpp
    virtual int* V40();
    virtual u16* V48();
    virtual void V98(int a, int b);
    virtual int VD0();
    virtual void VDC();

    /* 0x404 */ char mName[0xD];
    /* 0x411 */ s8 mNamed;    // has a name of its own (else a citizen name by kind)
    /* 0x412 */ s8 mShowName; // its name label is shown
    /* 0x413 */ s8 mShowLevelUp; // set by the host (alone: its level-ups are shown)
    /* 0x414 */ int m414;
    /* 0x418 */ u16 mEquips[3]; // by slot
    /* 0x41E */ s16 mLevelUpTimer; // frames until a level-up is shown
    /* 0x420 */ u8 mLevelFrom;
    /* 0x421 */ u8 mLevelTo;
    /* 0x422 */ u8 unk422[2];
};

// An action state of the local player (CControllablePlayer.cpp). GetId
// identifies the state (0 by default); e.g. 8 = StateCCPWaitMessage, which
// the client sits in while waiting for the host's answer to a request.
class ActionStateCCP : public TState<CControllablePlayer> {
public:
    virtual int GetId() { return 0; } // slot 0x14
};

// Allocates a player state (fn_3_1A85C) and switches to it (fn_3_1C36C).
// Placeholders.
void* operator new(u32 size, CControllablePlayer* owner);
void ChangeState(CControllablePlayer* owner, ActionStateCCP* state);

class FrameText;
struct WaitTalkSave;

// The local player is typing a chat line (StateCCPWaitTalk.cpp). The
// statics are shared with the bond item menu, which starts this state for
// a talk with a target.
class StateCCPWaitTalk : public ActionStateCCP {
public:
    StateCCPWaitTalk() {}
    StateCCPWaitTalk(u16 target) {
        sA = target;
        sFrame = 0;
        sC = 0;
        mNoEntry = 0;
    }
    StateCCPWaitTalk(u16 target, int c, s8 noEntry = 0) {
        sA = target;
        sFrame = 0;
        sC = c;
        mNoEntry = noEntry;
    }
    virtual void Update(CControllablePlayer* owner);
    virtual void Enter(CControllablePlayer* owner);
    virtual void Exit(CControllablePlayer* owner);
    virtual int GetId();
    void Save(WaitTalkSave* out);
    void Load(WaitTalkSave* in);

    static u16 sA; // the talk target's ID (placeholder)
    static u16 sB;
    static FrameText* sFrame;
    static int sC;

    /* 0x4 */ s8 mNoEntry; // placeholder
};

// Waits for the host's answer to a request (StateCCPWaitMessage.cpp).
class StateCCPWaitMessage : public ActionStateCCP {
public:
    virtual void Update(CControllablePlayer* owner);
    virtual void Enter(CControllablePlayer* owner);
    virtual void Exit(CControllablePlayer* owner);
    virtual int GetId();
};

#endif
