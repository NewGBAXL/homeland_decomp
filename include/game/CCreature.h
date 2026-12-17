#ifndef GAME_CCREATURE_H
#define GAME_CCREATURE_H

#include "types.h"
#include "game/TState.h"
#include "game/Condition.h"

// Facing angle from one point toward another (main.dol, atan2-based).
extern "C" void fn_800087E0(f32* angle, const Vec2* from, const Vec2* to);

class CCreature;

// Placeholder shapes of what CCreature's virtuals return.
struct CreatureWeapon {
    /* 0x0 */ u16 mItem; // item ID, 0 = bare hands
};
struct CreatureStatus {
    /* 0x0 */ u8 unk0[1];
    /* 0x1 */ u8 mConfused; // 1: walks in random directions (placeholder)
    /* 0x2 */ u8 unk2[9];
    /* 0xB */ u8 mState; // 0x21 = normal (placeholder)
    /* 0xC */ u8 mFieldKind; // field reflect kind (placeholder)
};

// Item table: the equipment, items 1-0x75 (0x18 bytes per item, by item ID - 1;
// ItemSubtype: 1-0x35 weapons, 0x36-0x55 armour, 0x56-0x75 accessories).
// Placeholder names except where the stats below say otherwise.
// One of an item's stat bonuses; kind 14 ends the list.
struct ItemBonus {
    /* 0x0 */ int mKind;
    /* 0x4 */ int mValue;
};
struct ItemInfo {
    /* 0x00 */ u8 unk0[3];
    /* 0x03 */ u8 mWeaponKind;
    // 0x06 s16 attack, 0x08 s16 defense, 0x0A-0x0F s8 force, agility, mind,
    // hit, evade, critical; 0x10 s16 (accessories). See ItemStats in
    // SPlayer.cpp / CMyPlayer_2.cpp, and Creature_2.cpp for how each is used.
    /* 0x04 */ u8 unk4[0x10];
    /* 0x14 */ const ItemBonus* mBonuses;
};
extern ItemInfo gItemTable[];

// Model dimensions by model ID (CCreature::unk2), 0x18 bytes each.
// Placeholder names.
struct CreatureModelInfo {
    /* 0x00 */ f32 mSpeed;
    /* 0x04 */ f32 mWalkSpeed; // placeholder
    /* 0x08 */ f32 mMass;
    /* 0x0C */ f32 mLength;
    /* 0x10 */ f32 mScale;
    /* 0x14 */ f32 mSize; // times mScale
};
extern const CreatureModelInfo gModelInfo[];

// Creature kind by model ID (CCreature::unk2). Placeholder name.
extern const u8 gCreatureKindTable[];

// A model bone (main.dol). Placeholder.
struct BoneRot {
    f32 x, y, z;
};

struct ModelBone {
    /* 0x00 */ u8 unk0[0x20];
    /* 0x20 */ f32 mPos[3];
    /* 0x2C */ BoneRot mRot; // plain struct: copies by words
};

// An animation slot of a model: its animation node (main.dol).
struct ModelAnimSlot {
    /* 0x0 */ u8 unk0[4];
    /* 0x4 */ class TFHSubstNodeAnimation* mNode;
};

struct ModelSkeleton {
    /* 0x0 */ u8 unk0[8];
    /* 0x8 */ ModelBone** mBones;
    /* 0xC */ u32 mCount;
    /* 0x10 */ u8 unk10[5];
    /* 0x15 */ u8 mShown15; // placeholder
    /* 0x16 */ u8 unk16[2];
    /* 0x18 */ int mShown; // 1 shown, -1 hidden
    /* 0x1C */ f32 mLength; // the model's length (CreatureModelInfo::mLength)
    /* 0x20 */ f32 mShadow; // the shadow's strength

    ModelBone* Bone(u32 i) {
        if (i >= mCount) {
            while (true) {
            }
        }
        return mBones[i];
    }
    ModelBone* Root() { return mBones ? mBones[0] : 0; }
};

// A creature's 3D model (creature+0x300). Placeholder names.
// The vtable pointer is at +8.
class Appearance {
public:
    void EffectOn();  // the sword trail on (AppearanceCPlayer.cpp)
    void EffectOff(); // and off
    void SetColor(int on, const Color* color); // fn_3_18CF4 (placeholder)

    /* 0x0 */ ModelSkeleton* mSkeleton;
    /* 0x4 */ s8 mTinted; // set by SetColor unless untinted white
    /* 0x5 */ u8 unk5[3];
    /* 0x8 */ // vtable
    Appearance() {
        mSkeleton = 0;
        mTinted = 0;
    }
    virtual ~Appearance();
    virtual void SetPosition(const Vec3* pos); // slot 0x0C (placeholder)
    virtual void SetAngle(f32 angle);          // slot 0x10 (placeholder)

};

// A creature's model (AppearanceCCreature.cpp): the skeleton's data and the
// creature-level effects; 0xBCA0 bytes. Placeholder names.
class AppearanceCCreature : public Appearance {
public:
    AppearanceCCreature(CCreature* owner);
    virtual ~AppearanceCCreature();
    virtual void SetPosition(const Vec3* pos);
    virtual void SetAngle(f32 angle);
    virtual void V14();
    virtual void V18(); // per frame (AppearanceCNpc::UpdateAll)
    static void Sync();      // fn_3_8E010 (placeholder)
    static void SyncModel(); // fn_3_90734 (placeholder)
    void ClearFlag69(); // fn_3_8E364 (placeholder)
    void ShakeToEnd();  // fn_3_8E3E0 (placeholder)
    bool HasCondition(int id);
    bool IsState4C(s8 state);
    u8 IsCharged();
    static void UpdateAll(); // every player and NPC model
    u8 IsCreatureKind();
    void SetEffect(u32 effect, int frames);
    void ClearEffect();
    // Hides the effect model for some frames (inline).
    void HideEffectFor(s16 frames) {
        if (frames <= 0) {
            while (true) {
            }
        }
        mBC5A = frames;
    }
    const struct CreatureKindInfo* KindInfo() const;
    f32 ScaledSize() const;
    f32 MassRatio();
    void SetShadow(u8 on);
    void UpdateField();
    static void InitHeaps();
    static void ReleaseHeaps(); // fn_3_8DEB8 (placeholder)
    u8 Setup(int kind, const Vec3* pos, int mode, f32 angle); // fn_3_8DA78 (placeholder)
    void Detach(u16 held); // fn_3_90178 (placeholder)
    void Hold(u16 target, u8 effect); // fn_3_8FED8 (placeholder)
    void UpdateBind(u8 force);        // fn_3_90284 (placeholder)
    void UpdateIdle(); // fn_3_8E818 (placeholder)
    static void ResetAll(); // fn_3_907AC (placeholder)
    void StartAnim(int anim, int speed, int arg); // fn_3_8E47C (placeholder)
    f32 PoseOffset() const;
    u8 HeadPosition(Vec3* out) const;
    void JointPosition(Vec3* out, const struct JointOffset* offset) const; // fn_3_90ECC (placeholder)

    void SetScale(f32 scale); // fn_3_8E15C (placeholder)
    void SetScale3(f32 x, f32 y, f32 z); // fn_3_8E1C8 (placeholder)
    int GetWeaponKind() const; // fn_3_90C6C (placeholder)
    void SetGlow(f32 strength); // fn_3_8E454 (placeholder)
    void SetVisible(u8 on); // fn_3_913E8 (placeholder)
    void SetPose(int pose);  // fn_3_8E42C (placeholder)
    void PlayAnim(int mode, int anim, u8 priority, bool hold, int arg, int speed); // fn_3_8E264 (placeholder)
    void Shake(f32 strength); // fn_3_8E39C (placeholder)
    f32 Scale();              // fn_3_8E0B8 (placeholder)
    u8 GetJoint(Vec3* out, int joint) const; // fn_3_90CF8 (placeholder)
    Vec3 Position(); // fn_3_8E080: the root bone's position (placeholder)

    /* 0x000C */ u8 unkC[0x14];
    /* 0x0020 */ u8 mModelBuffer[0x7000];
    /* 0x7020 */ u8 mAnimBuffer[0x2800];
    /* 0x9820 */ u8 mEffectBuffer[0xC00];     // the effect overlay's model
    /* 0xA420 */ u8 mEffectAnimBuffer[0x400]; // and its animation
    /* 0xA820 */ u8 mHeldBuffer[0x400];
    /* 0xAC20 */ u8 unkAC20[0xBC24 - 0xAC20];
    /* 0xBC24 */ void* mBC24;
    /* 0xBC28 */ struct ModelAnimSlot* mAnim; // the playing animation
    /* 0xBC2C */ class TFHModelSubstance* mEffectModel;
    /* 0xBC30 */ struct ModelAnimSlot* mEffectAnim;
    /* 0xBC34 */ class TFHModelSubstance* mBC34; // follows joint 8
    /* 0xBC38 */ class TFHModelSubstance* mBC38; // follows joint 5
    /* 0xBC3C */ void* mBC3C;
    /* 0xBC40 */ CCreature* mOwner;
    /* 0xBC44 */ int mKind; // model ID (CCreature::unk2), 0x11/0x12 while flashing
    /* 0xBC48 */ s8 mPose48; // 4 while the shield is raised (placeholder)
    /* 0xBC49 */ u8 unkBC49[3];
    /* 0xBC4C */ f32 mHeight; // added to the head offset
    /* 0xBC50 */ int m50; // 5: shown only to some (placeholder)
    /* 0xBC54 */ s16 mBC54;
    /* 0xBC56 */ s16 mBC56;
    /* 0xBC58 */ s16 mBC58;
    /* 0xBC5A */ s16 mBC5A; // frames the effect model stays hidden
    /* 0xBC5C */ s16 mBC5C;
    /* 0xBC5E */ s16 mBC5E;
    /* 0xBC60 */ s8 mBC60;
    /* 0xBC61 */ s8 mBC61;
    /* 0xBC62 */ s8 mBC62;
    /* 0xBC63 */ u8 unkBC63[1];
    /* 0xBC64 */ int mBC64;
    /* 0xBC68 */ s8 mBC68;
    /* 0xBC69 */ u8 mBC69; // the playing animation's priority
    /* 0xBC6A */ s8 mBC6A[3];
    /* 0xBC6D */ s8 mShadowOn2; // cleared while hidden by a doppelganger (placeholder)
    /* 0xBC6E */ s8 mBC6E; // the eyes are closed
    /* 0xBC6F */ s8 mBC6F; // the last blink was a double
    /* 0xBC70 */ int mMode; // 2: no attached models
    /* 0xBC74 */ f32 mBobPhase; // placeholder
    /* 0xBC78 */ class TFHModelSubstance* mBC78;
    /* 0xBC7C */ s8 mBound; // the hands hold the bound creature
    /* 0xBC7D */ s8 mShadowOn; // cleared while a field feat plays (placeholder)
    /* 0xBC7E */ s16 mBC7E;
    /* 0xBC80 */ struct JointMarker* mMarker; // follows joint 6 (placeholder)
    /* 0xBC84 */ f32 mShieldTurn;  // placeholder
    /* 0xBC88 */ f32 mShieldGlow;  // placeholder
    /* 0xBC8C */ f32 mShieldFade;  // placeholder
    /* 0xBC90 */ s16 mBC90;
    /* 0xBC92 */ u8 unkBC92[0xE];
};

// An NPC's model (AppearanceCNpc.cpp), allocated from its own cell pool.
class AppearanceCNpc : public AppearanceCCreature {
public:
    AppearanceCNpc(CCreature* owner);
    virtual ~AppearanceCNpc();
    static void* operator new(unsigned long size);
    static void operator delete(void* p);
    static void InitPool();
    static void ReleasePool();
    static void UpdateAll();
};

// A player's model (AppearanceCPlayer.cpp), with the weapon and shield
// models. Placeholder names.
class AppearanceCPlayer : public AppearanceCCreature {
public:
    // A sword-trail point.
    struct TrailPoint {
        f32 x, y, z;
    };

    AppearanceCPlayer(CCreature* owner);
    virtual ~AppearanceCPlayer();
    static void* operator new(unsigned long size);
    static void operator delete(void* p);
    static void InitPool();
    static void ReleasePool();
    static void UpdateAll();
    virtual void V14();
    virtual void V18();

    void LoadSlot(int item);
    void FreeSlot(int slot);
    void SetSlotTimer(int slot, s16 frames);
    void UpdateSlotTimers();
    void RefreshSlot(int slot);
    void SetWeaponShow(int show);
    void SetShieldShow(int show);
    void UpdateVisibility();
    void UpdateTrail();
    void UpdateTint();
    void SetMotionModel(int slot, int motion);
    void Hold(u8 which);
    void Release();
    void StartFlash(int a);
    void UpdateFlash();

    /* 0x0BCA0 */ u8 mSlotBuffers[2][0x1400];
    /* 0x0E4A0 */ u8 mHeldBuffer[0x400];
    /* 0x0E8A0 */ u8 mMotionBuffers[4][0x1400];
    /* 0x138A0 */ s16 mSlotTimers[2]; // frames until the slot is refreshed
    /* 0x138A4 */ u16 mSlotItems[2];
    /* 0x138A8 */ class TFHModelSubstance* mSlotModels[2]; // weapon, shield
    /* 0x138B0 */ class TFHModelSubstance* mEffect;        // the sword trail
    /* 0x138B4 */ TrailPoint mTrailBase[8];
    /* 0x13914 */ TrailPoint mTrailTip[8];
    /* 0x13974 */ int mWeaponShow; // 0: while acting, 1: always, 2: never
    /* 0x13978 */ int mShieldShow; // 0: always, 1: never
    /* 0x1397C */ s8 mWeaponVisible;
    /* 0x1397D */ s8 mShieldVisible;
    /* 0x1397E */ s8 mTrailReset;
    /* 0x13980 */ s16 mBlink;
    /* 0x13984 */ class TFHModelSubstance* mMotionModels[4];
    /* 0x13994 */ u8 mHeldKind; // 0xFF: none
    /* 0x13998 */ class TFHModelSubstance* mHeld;
    /* 0x1399C */ s16 mFlashFrame;
    /* 0x1399E */ s8 mFlash;
};

// Parameters of a visual/sound effect started on a creature (0x28 bytes?).
// Placeholder names.
struct EffectParam {
    /* 0x00 */ int mId;
    /* 0x04 */ s16 unk4;
    /* 0x08 */ int unk8;
    /* 0x0C */ union {
        int unkC;
        u8 mTechnique;
    };
    /* 0x10 */ int unk10;
    /* 0x14 */ s8 unk14;
    /* 0x18 */ int unk18;
    /* 0x1C */ u8 unk1C[0x8]; // size: two records sit 0x24 apart (fn_3_DB18)

    EffectParam() {}
    EffectParam(int id, s8 b) {
        mId = id;
        unk8 = 0xAE;
        unkC = 0;
        unk10 = 0;
        unk14 = b;
        unk18 = 0;
    }
    // The same setup on an existing parameter block.
    void Set(int id, s8 b) {
        mId = id;
        unk8 = 0xAE;
        unkC = 0;
        unk10 = 0;
        unk14 = b;
        unk18 = 0;
    }
};

// The name and speech balloon over a creature (Balloon.cpp; creature+0xA8,
// also the talk window's name). It shows three lines of 31 characters and
// keeps a three-line log; a pending message is shown a character at a
// time. Placeholder names.
class CCreature;
class Balloon {
public:
    Balloon();                  // fn_3_8BC4
    void Set(const void* message);
    void SetText(const char* name); // the name (20 bytes)
    void Clear();
    void ClearIcon();
    void AddIcon(u16 id);       // one character

    // Its data (the vtable pointer follows it, at 0x1A0).
    /* 0x000 */ int mWidth; // the line width (CNetPlayer sets its style here)
    /* 0x004 */ f32 mPos[3]; // where it is drawn from
    /* 0x010 */ f32 mHeight; // scales the camera's up vector over mPos
    /* 0x014 */ u8 unk14[4];
    /* 0x018 */ f32 mPos18[3];
    /* 0x024 */ char mName[0x15];
    /* 0x039 */ char mLines[3][31];
    /* 0x096 */ char mLog[3][31];
    /* 0x0F4 */ int mLogPos;
    /* 0x0F8 */ s16 mF8;
    /* 0x0FC */ int mLogTimer;
    /* 0x100 */ int unk100; // frames left shown
    /* 0x104 */ u8 unk104;  // shown
    /* 0x106 */ s16 mWait;
    /* 0x108 */ s16 mSpeed;
    /* 0x10A */ u16 mFlags; // 1 typing, 2 (placeholder)
    /* 0x10C */ s16 mBlink;
    /* 0x10E */ s16 mBlinkFrame;
    /* 0x110 */ u8 mRestart;
    /* 0x114 */ const char* mPending;
    /* 0x118 */ char mBuffer[0x7C];
    /* 0x194 */ int mMode;
    /* 0x198 */ s16 m198;
    /* 0x19A */ s16 m19A;
    /* 0x19C */ u8 mHideName;
    /* 0x19D */ u8 unk19D[3];

    virtual void SetLineChar(int line, int i, char c); // fn_3_8D8C
    virtual void SetLine(int line, const char* text);  // fn_3_AA6C
    virtual s16 Width();                                // fn_3_8C9C: 30
    virtual char* Line(int line);                       // fn_3_99AC
    virtual void SetLogChar(int line, int i, char c);  // fn_3_AC54
    virtual s16 LogWidth();                             // fn_3_AD9C: 30
    virtual char* LogLine(int line);                    // fn_3_99C0
    virtual char* Buffer();                             // fn_3_8CA4
    virtual s16 BufferSize();                           // fn_3_B098: 0x78
#ifndef MODULE_SERVER
    virtual void Draw(CCreature* owner, int height);    // fn_3_8DA0 (the server's has no Draw)
#endif

    /* 0x1A0 */ // vtable
};

// Text shown floating over a creature (creature+0x24C; also used by the
// 0x1B0 message). Placeholder names.
extern "C" const u32 gFloatTextColor;

extern "C" {
void* fn_3_73700(void* text);                            // FloatText's constructor
}

class FloatText {
public:
    FloatText() { fn_3_73700(this); }
    void Show(const char* text, const u32* color);
    void ShowNumber(int value, int kind); // fn_3_73A48 (placeholder)
    void ShowParam(const char* text, const u32* color); // fn_3_73860 (placeholder)
    void Clear();                                       // fn_3_73730 (placeholder)
    void ShowParamColored(const char* const& text, const u32& color) {
        unk90 = 0;
        u32 c = color;
        ShowParam(text, &c);
    }
    // Callers take the FloatText pointer into a local first (see
    // MotionStateCCGuardStart.cpp); text and colour go by reference.
    void ShowDefault(const char* text) {
        unk90 = 0;
        u32 c = gFloatTextColor;
        Show(text, &c);
    }
    void ShowColored(const char* const& text, const u32& color) {
        unk90 = 0;
        u32 c = color;
        Show(text, &c);
    }

    /* 0x00 */ f32 mPos[3]; // where the text rises from
    // Three lines: the newest first; a line with a delay pops in bigger.
    struct Line {
        /* 0x00 */ u16 mTime; // frames left (fading under 100)
        /* 0x02 */ u8 mColor[4];
        /* 0x06 */ char mText[0x1F];
        /* 0x25 */ u8 unk25[3];
        /* 0x28 */ u32 mDelay;
    };
    /* 0x0C */ Line mLines[3];
    /* 0x90 */ u32 unk90;  // the delay the next line gets
    /* 0x94 */ int mRise;  // the older lines' rise when one is added
};

class MotionStateCCreature;

// Runs the creature's motion states (creature+0x398); the vtable pointer
// is at +0x10. The CCreature specialization of TStateHandlerExtBuf
// (StateCCP.h), with its own placeholder member names.
template <class T>
class TStateHandlerExtBuf;
template <>
class TStateHandlerExtBuf<CCreature> {
public:
    void Change(TState<CCreature>* state) {
        if (state && mCurrent == state) {
            while (true) {
            }
        }
        if (mCurrent) {
            mCurrent->Exit(mOwner);
        }
        mCurrent = state;
        if (mCurrent) {
            mCurrent->Enter(mOwner);
        }
    }

    /* 0x00 */ TState<CCreature>* mCurrent;
    /* 0x04 */ CCreature* mOwner;
    /* 0x08 */ u8 unk8[8];
    /* 0x10 */ // vtable
    TStateHandlerExtBuf() : mCurrent(0), mOwner(0) {}
    ~TStateHandlerExtBuf() {}
    virtual MotionStateCCreature* Current() { return (MotionStateCCreature*)mCurrent; } // slot 0x08; inline (weak copy in the first caller)
};
typedef TStateHandlerExtBuf<CCreature> CreatureMotionMachine;

// Moves a creature to a point (creature+0x88, unk_037E70.cpp); the 0x188
// move message drives it too. Placeholder names.
class CreatureMover {
public:
    CreatureMover();                     // fn_3_37E70
    void Start(class CCreature* creature, const Vec2* to, const f32* angle, int force, int moving, int mode, f32 speed);
    void Update(class CCreature* creature); // fn_3_37FF4: a frame
    void Finish(class CCreature* creature); // fn_3_3831C: arrived (or gave up)
    void Stop(class CCreature* creature);   // fn_3_3843C
    f32 Speed(class CCreature* creature);   // fn_3_3848C: its own, else the creature's

    /* 0x00 */ Vec2 mTo;
    /* 0x08 */ f32 mAngle;    // the facing when it arrives
    /* 0x0C */ f32 mSpeed;    // per frame (0: the creature's)
    /* 0x10 */ int mTimeout;  // frames without progress left
    /* 0x14 */ int mMode;     // 1: no turning, 2: backwards (also the creature's mWalkMode)
    /* 0x18 */ u16 mFaceId;   // a creature to face meanwhile (0xFFFF: none)
    /* 0x1A */ s8 mActive;    // non-zero while it moves
    /* 0x1B */ s8 mPaused;    // set while a damage motion plays
    /* 0x1C */ s8 mMovingFlag; // the model's moving flag when it arrives
    /* 0x1D */ s8 mForce;     // arrive even where it can't stand
    /* 0x1E */ u8 unk1E[2];
};

// Whether a kind is the golem ace (0x10E or 0x10F).
inline u8 IsGolemAce(u16 kind) {
    u8 is = 0;
    if (kind == 0x10E || kind == 0x10F) {
        is = 1;
    }
    return is;
}

inline bool operator!=(const Vec2& a, const Vec2& b) {
    return a.x != b.x || a.y != b.y;
}

// A creature on the client (CCreature.cpp): players, monsters, citizens,
// objects. Only the fields used so far. Data is declared before the
// virtuals so the vtable pointer lands at +0x54; virtual names are
// placeholders (slot = vtable offset).
// Base stats of the NPC and monster kinds (unk_00CEE4, unk_00CFC8 /
// alone unk_00CED4). Placeholder names.
struct NpcStats {
    /* 0x00 */ s16 mHp;
    /* 0x02 */ s16 mMp;
    /* 0x04 */ u8 mA;
    /* 0x05 */ u8 mB;
    /* 0x06 */ u8 mC;
    /* 0x07 */ u8 unk7[0xE - 7];
    /* 0x0E */ u8 mBase;
    /* 0x0F */ u8 mRates[13];
};
extern const NpcStats gNpcStats[6]; // kinds 0x21-0x26 (client unk_00CEE4)

struct MonsterStats {
    // 0x00: its brain kind (BrainKind); 0x04: the exp it gives (int).
    /* 0x00 */ u8 unk0[8];
    /* 0x08 */ int mMoney; // the money it carries
    /* 0x0C */ s16 mHp;
    /* 0x0E */ s16 mMp;
    /* 0x10 */ u8 unk10;
    /* 0x11 */ u8 mA;
    /* 0x12 */ u8 mB;
    /* 0x13 */ u8 mC;
    // 0x14/0x16: s16s (SMonster::V30/V34); 0x18/0x19: the hit and evade bonuses.
    /* 0x14 */ u8 unk14[0x1A - 0x14];
    /* 0x1A */ u8 mBase;
    /* 0x1B */ u8 mRates[13];
    /* 0x28 */ u8 unk28[0x2C - 0x28];
};
extern const MonsterStats gMonsterStats[]; // kinds 0x27-0x147
// (The fields inside its byte arrays; placeholder names.)
inline u8 MonsterBrain(const MonsterStats& s) { return s.unk0[0]; }
inline int MonsterExp(const MonsterStats& s) { return *(const int*)&s.unk0[4]; }
inline s16 MonsterStat14(const MonsterStats& s) { return *(const s16*)&s.unk14[0]; }
inline s16 MonsterStat16(const MonsterStats& s) { return *(const s16*)&s.unk14[2]; }
inline s8 MonsterHitBonus(const MonsterStats& s) { return (s8)s.unk14[4]; }
inline s8 MonsterEvadeBonus(const MonsterStats& s) { return (s8)s.unk14[5]; }

// Up to as many creatures as the object table holds (CCreature::VA4).
// Placeholder names.
#ifdef MODULE_ALONE
#define BINDER_LIST_MAX 18
#else
#define BINDER_LIST_MAX 35
#endif
struct BinderList {
    BinderList() { mCount = 0; }

    /* 0x00 */ int mCount;
    /* 0x04 */ CCreature* mItems[BINDER_LIST_MAX];

    void Add(CCreature* creature) {
        mItems[mCount++] = creature;
        if (mCount > BINDER_LIST_MAX) {
            while (true) {
            }
        }
    }
};

// The name shown over a creature (CCreature+0xA8). Placeholder names.
typedef Balloon NameLabel;

// The creature base shared by CCreature and (to come) SCreature, named by
// its RTTI. It owns fields 0x00-0x53; the vtable pointer follows at 0x54.
class Creature;
inline void CreatureInit(Creature* c, int type, int a, int b, const f32* facing); // CCreature.cpp
class Creature {
public:
    Creature(int type, int a, int b, const f32* facing) { CreatureInit(this, type, a, b, facing); }
    Creature(int type, int kind); // the host's (Creature_2.cpp)
    // Fields 0x00-0x53, shared by the client (CCreature) and host
    // (SCreature) trees. Where the two trees' drafts named a field
    // differently, an anonymous union keeps both names, each with the type
    // its code was matched with (placeholders; unify when one wins).
    /* 0x000 */ u16 mId;   // network object ID
    /* 0x002 */ u16 unk2;  // model/kind (passed to motion lookups)
    /* 0x004 */ u16 mType; // e.g. 0x4011 for the local player kind
    /* 0x006 */ u8 unk6[2];
    /* 0x008 */ f32 mRadius; // placeholder
    /* 0x00C */ s16 mBaseHp; // max HP before the level scaling (set from the kind/level stats; GetMaxHp)
    /* 0x00E */ s16 mHp;
    /* 0x010 */ int mExp;
    /* 0x014 */ union { u8 mLevel; u8 unk14; };
    /* 0x015 */ u8 mBaseParams[3]; // STR, AGI, INT (placeholder)
    /* 0x018 */ s16 m18; // power regeneration divisor (placeholder)
    /* 0x01A */ s16 mPower;
    /* 0x01C */ union { u32 mBuffs; u32 mResistFlags; }; // element guards (placeholder)
    /* 0x020 */ union { s8 m20; s8 mSkill20; }; // the direct attacks' power cost (placeholder)
    /* 0x021 */ union { s8 mFlags21; u8 unk21; }; // 0x10: cleared while warping in (placeholder)
    /* 0x022 */ u8 mFlags22; // 0x04: cleared while warping in; 0x80: cannot be revived (placeholder)
    /* 0x023 */ union { s8 mFlags23; u8 mFlags23U; }; // 0x10: facing locked
    /* 0x024 */ union { u16 m24; s16 m24S; }; // a monster's name index while it is in state 0x11 (placeholder)
    /* 0x026 */ u8 unk26[2];
    /* 0x028 */ Vec2 mPos;
    /* 0x030 */ f32 m30; // set by the constructor; sent with message 0x199 (placeholder)
    /* 0x034 */ union { s16 mCells[4]; s16 mArea; }; // the field cells it stands in (-1: none)
    /* 0x03C */ union { s16 mWarpCount; s16 m3C; }; // non-zero while warping (placeholder)
    /* 0x03E */ union { s16 m3E; u16 m3EU; }; // placeholder
    /* 0x040 */ union { u8 mBlockLevel; u8 mState40; }; // set by MotionStateCCFeatBlock (1-6)
    /* 0x041 */ u8 unk41[3];
    /* 0x044 */ union { int mAnimOverride; int m44; }; // 0xFF: none; sent as a byte with message 0x17C (placeholder)
    /* 0x048 */ union { u8 unk48; u8 mFlags48; }; // 0x8: (placeholder; STechniqueFeatSubPlayerReturn)
    /* 0x049 */ s8 mActive49; // placeholder
    /* 0x04A */ s8 unk4A;
    /* 0x04B */ union { u8 m4B; u8 unk4B[1]; }; // placeholder
    /* 0x04C */ union { s8 m4C; s8 mTeam4C; }; // placeholder
    /* 0x04D */ u8 unk4D[3];
    /* 0x050 */ f32 mFacing;
    /* 0x054 */ // vtable
    // Virtual slots 0x08-0x8C, shared by CCreature and SCreature. Names are
    // the host drafts' placeholders (CCreature keeps the client's old names
    // as forwarders). The server's copies of most are inline (weak copies
    // land in SAbio_2); alone's and the client's are in Creature_2.cpp.
#ifdef MODULE_SERVER
#define CREATURE_SLOT(decl, body) virtual decl body
#else
#define CREATURE_SLOT(decl, body) virtual decl;
#endif
    // NONMATCHING (alone Creature_2, client CCreature, server SCreature weak
    // copies, 65%): the original spills the hidden short argument (sth r4,8(r1),
    // lha before the delete), uses a 0x20 frame and returns this. No other
    // function in the binary has that shape. An out-of-class inline under
    // optimization_level 0-3 or opt_propagation/dead_assignments/lifetimes/
    // common_subs off does not reproduce it (O0/O1 reach ~71%).
    virtual ~Creature() {}
    CREATURE_SLOT(void SetRank(s8 rank), { m20 = rank; }) // slot 0x0C
#ifdef MODULE_SERVER
    // Declared inline (defined below SCreature) so that SetHp is the key
    // function: the vtable is emitted only in Creature.cpp, as the original.
    virtual inline const char* GetName(); // slot 0x10
#else
    virtual const char* GetName();        // slot 0x10
#endif
    virtual u8 IsFriendOf(Creature* other) = 0;          // slot 0x14
    virtual void SetHp(s16 hp);                          // slot 0x18: clamped to the maximum
    CREATURE_SLOT(int GetHitBonus(), { return 0; })      // slot 0x1C: equipment stats (players)
    CREATURE_SLOT(int GetEvadeBonus(), { return 0; })    // slot 0x20
    CREATURE_SLOT(int V24(), { return 0; })              // slots 0x24-0x38
    CREATURE_SLOT(int V28(), { return 0; })
    CREATURE_SLOT(int V2C(), { return 0; })
    CREATURE_SLOT(int V30(), { return 0; })
    CREATURE_SLOT(int V34(), { return 0; })
    CREATURE_SLOT(int V38(), { return 0; })
    CREATURE_SLOT(int* GetCharge(), { return 0; })       // slot 0x3C: the weapon charge
    CREATURE_SLOT(int* V40(), { return 0; })
    CREATURE_SLOT(struct CreatureWeapon* GetWeapon(), { return 0; }) // slot 0x44
    virtual u16* V48();                                  // slot 0x48: the equipped item IDs (players)
    virtual struct SCondition* V4C() = 0;                // slot 0x4C
    virtual struct SCreatureStatus* GetStatus() = 0;     // slot 0x50
    virtual u8 V54(void* area, f32 step, f32* facing, f32* turn, f32* distance, int a, int b); // a free path
    virtual u8 V58(void* area, const Vec2* to);          // whether it can stand at to
    virtual bool V5C();                                  // whether it can act (server: below SCreature)
    virtual bool V60();                                  // whether it can be acted on
    virtual u8 V64(Creature* other) { return 0; }        // slot 0x64: an ally (client IsAlly)
    virtual u8 V68(int condition);                       // whether it has the condition
    CREATURE_SLOT(u8 CanGuard() const, { return 0; })          // slot 0x6C
    CREATURE_SLOT(u8 V70() const, { return 0; })
    virtual bool V74() const = 0;
    virtual bool V78() const = 0;
    virtual Creature* V7C(int side) = 0;                 // slot 0x7C (client Resolve)
    virtual u8 V80() { return 0; }                       // slot 0x80 (client CanConnect)
    virtual int V84() = 0;                               // slot 0x84 (client GetCamera)
    CREATURE_SLOT(struct FlagAndValue* V88(), { return 0; }) // a charge
    CREATURE_SLOT(struct FlagAndValue* V8C(), { return 0; }) // players: the same charge as V88
};

// Whether it is linked to another creature on either side (held or
// holding).
inline u8 CreatureLinked(Creature* c) {
    u8 linked = 0;
    if (c->V74() || c->V78()) {
        linked = 1;
    }
    return linked;
}

class CCreature : public Creature {
public:
    CCreature(u16 id, int flags, int a, int b, int c, int d, s16 e, s16 power); // fn_3_1F300 (placeholder args)
    static void* operator new(unsigned long size); // fn_3_1F868: from the object table
    static void operator delete(void* p);                                   // fn_3_1F8B4
    void InitModel(int model, int a); // fn_3_21738 (placeholder)
    void UpdateModel();               // fn_3_217D4 (placeholder)
    // Host-side helpers, in alone and server (placeholders).
    void SetPower(int power);  // alone fn_2_1E254
    s16 AddPower(int amount);  // alone fn_2_1E344: the new power
    u8 IsUndead();             // alone fn_2_2088C: healing hurts it
    void SetModelFlag(u8 value); // byte in the object at +0x300 (fn_3_206A8)
    void ToIdleMotion();         // back to the idle motion (fn_3_22E50)
    Balloon* GetBalloon();       // fn_3_1F8FC
    u16 GetId() const { return mId; }
    int Kind() const { return gCreatureKindTable[unk2]; }
    void StartEffect(const EffectParam* param); // fn_3_24678
    // Plays the weapon swing sound, `frame` frames from now plus the
    // weapon's own delay (MotionStateCCAttack.cpp).
    void PlayAttackSound(int frame);
    u8 UseAltSwing();                           // fn_3_8738C (placeholder)
    void StartAttack(int swing, CCreature* target); // fn_3_23A9C (placeholder)
    void SetFlagPair(int a, int b);             // fn_3_231CC (placeholder)
    void SetExpression(int a, int b);           // fn_3_248AC (placeholder)
    Vec3 GetPosition();                         // fn_3_20E94 (placeholder)
    void StopMotionEffect();                    // fn_3_219F8 (placeholder)
    void OnLanded();                            // fn_3_2A9B0 (placeholder)
    void Knockback(int a, int frames, f32 distance, f32 power); // fn_3_248F4 (placeholder)
    f32 WalkSpeed(int a);                       // fn_3_87460 (placeholder)
    void SnapToGround();                        // fn_3_20E18 (placeholder)
    f32 GroundHeight();                         // fn_3_20F44 (placeholder)
    f32 CenterHeight();                         // fn_3_21258 (placeholder)
    // Stats (Creature_2.cpp; placeholders). The Base* getters exclude
    // equipment and effects.
    s16 GetMaxHp();          // fn_3_85544
    void ApplyStats(); // fn_3_85EF8 (placeholder)
    int GetMaxPower();       // fn_3_85FC4
    int GetForce();           // fn_3_85740
    int GetAgility();         // fn_3_857F8
    int GetMind();            // fn_3_85894
    u8 GetBaseForce();       // fn_3_85930
    u8 GetBaseAgility();     // fn_3_859E0
    u8 GetBaseMind();        // fn_3_85A60
    int GetAttack(int hand); // fn_3_85AE0
    int GetDefense();        // fn_3_85D18
    void ShowFieldReflect(int kind, int frame); // fn_3_20380 (placeholder)
    void EndFieldReflect();                     // fn_3_24938 (placeholder)
    u8 FieldCheckA();                           // fn_3_201E0 (placeholder)
    u8 FieldCheckB();                           // fn_3_201A8 (placeholder)
    void PlayLoopMotion(int motion);            // fn_3_20D28 (placeholder)
    f32 GroundY();                              // fn_3_211B8 (placeholder)
    void ResetModel();                          // fn_3_216C4 (placeholder)
    void ChangeMotion(MotionStateCCreature* state); // fn_3_22DC4: switch to a new motion state (placeholder)
    void SetPart(int slot, int part);           // fn_3_354E0 (placeholder)
    void SetForm(int form);                     // fn_3_2150C (placeholder)
    void SetCostume(int on);                    // fn_3_21564 (placeholder)
    void SetFacing(f32 facing) {
        if (!(mFlags23 & 0x10)) {
            mFacing = facing;
        }
    }

    // Slots 0x08-0x8C it overrides (the rest are Creature's).
    virtual ~CCreature();
    virtual void SetRank(s8 a);              // slot 0x0C
    virtual u8 IsFriendOf(Creature* other);  // slot 0x14
    virtual struct SCondition* V4C();        // slot 0x4C (its condition)
    virtual struct SCreatureStatus* GetStatus(); // slot 0x50
    virtual u8 V68(int condition);           // whether it has the condition (placeholder)
    virtual bool V74() const;
    virtual bool V78() const;
    virtual CCreature* V7C(int a);           // slot 0x7C (placeholder)
    virtual int V84();                       // slot 0x84: its camera (placeholder)
    // Typed views of Creature's slots.
    struct Camera* GetCamera() { return (struct Camera*)V84(); }

    virtual void V90();
    virtual void SetStats(int a, int b, s16 c) ; // slot 0x94 (placeholder)
    virtual void V98(int a, int b); // placeholder
    virtual u8 SetControl(int a, int b, int c, int d); // slot 0x9C: whether anything changed (placeholder)
    virtual u8 VA0();
    virtual struct BinderList VA4(int flags); // the creatures binding it (flags 1, 2), placeholder
    virtual void VA8();
    virtual void VAC(s16 hp, s16 power); // revives (placeholder)
    virtual void VB0(const Vec2* to);
    virtual void VB4(const f32* facing); // placeholder
    virtual class SlotArray3* VB8(); // the equipment slots (players only; placeholder)
    virtual void VBC();
    virtual u8 VC0(); // players: whether holding a monster (placeholder)
    virtual void VC4(int which, u16 id); // sets who it holds (1) or is held by (0), placeholder
    virtual void VC8(CCreature* other, int a); // links it to another creature (placeholder)
    virtual int VCC(); // how far it is from the camera's view (0-3, placeholder)
    virtual int VD0() = 0;
    virtual void VD4();
    virtual void VD8();
    virtual void VDC();
    /* 0x058 */ CCondition mCondition;
    /* 0x088 */ CreatureMover mMover;
    /* 0x0A8 */ NameLabel mLabel; // the name shown over the creature
    /* 0x24C */ FloatText mFloatText;
    /* 0x2E4 */ u16 mBeamNode; // where beams attach (placeholder)
    /* 0x2E6 */ u8 unk2E6[2];
    /* 0x2E8 */ f32 mFacing2E8;
    /* 0x2EC */ f32 mFacingLo; // the facing's limits while held or holding (31.415928: none)
    /* 0x2F0 */ f32 mFacingHi;
    /* 0x2F4 */ f32 mBobPhase; // the bob while hovering
    /* 0x2F8 */ Vec2 mMoveTo; // where a monster is led to (placeholder)
    /* 0x300 */ AppearanceCCreature* mModel;
    /* 0x304 */ CCondition mShownCondition; // the conditions shown (catch up with mCondition)
    /* 0x334 */ s16 mDelayedHp;       // the HP shown: catches up with mHp after mHpDelay frames
    /* 0x336 */ s16 mDelayedMaxHp;    // the maximum HP shown
    /* 0x338 */ s16 mDelayedPower;    // the power shown (also after mHpDelay)
    /* 0x33A */ s16 mDelayedMaxPower; // the maximum power shown
    /* 0x33C */ s16 mHpDelay;    // frames until the shown HP and power catch up
    /* 0x33E */ u8 unk33E[2];
    /* 0x340 */ int mDelayedExp;
    /* 0x344 */ s16 mExpDelay;   // frames until the shown experience catches up
    /* 0x346 */ u8 mDelayedLevel;
    /* 0x347 */ u8 unk347;
    /* 0x348 */ s16 mLevelDelay; // frames until the shown level catches up
    /* 0x34A */ s16 mGuardFrames; // the guard look's time (-1: until stopped)
    /* 0x34C */ u16 mHeldBy;  // the creature holding it (0xFFFF: none; V74)
    /* 0x34E */ u16 mHolding; // the creature it holds (0xFFFF: none; V78)
    /* 0x350 */ int mShakeKind;   // 1: sideways, 2: up and down (0: none)
    /* 0x354 */ f32 mShakeSpeed;
    /* 0x358 */ f32 mShakeSize;
    /* 0x35C */ f32 mShakePhase;
    /* 0x360 */ s16 mShakeFrames; // -1: until stopped
    /* 0x362 */ s16 mHoldCount;   // counts down from 60 while held
    /* 0x364 */ s8 mBinds; // bind flags (SetFlagPair)
    /* 0x365 */ s8 mSunk;  // sunk into the ground (fn_3_213D4)
    /* 0x366 */ s8 mDodgeFree; // cleared while dodging (placeholder)
    /* 0x367 */ s8 mTurnFree; // cleared while a feat spins the model (placeholder)
    /* 0x368 */ s8 unk368;
    /* 0x369 */ s8 m369; // delete at the end of the frame (placeholder)
    /* 0x36A */ u8 unk36A;
    /* 0x36B */ u8 m36B; // the name may show (placeholder)
    /* 0x36C */ u8 m36C; // the name's alpha (placeholder)
    /* 0x36D */ s8 mFlags36D; // bit 0: hidden (blinks while vanishing)
    /* 0x36E */ u8 unk36E[2];
    /* 0x370 */ Vec2 mSentPos;   // the control last sent to the host
    /* 0x378 */ f32 mSentFacing;
    /* 0x37C */ f32 mHeight; // vertical offset (warp rise/fall)
    /* 0x380 */ int mWalkMode; // 3: running (placeholder)
    /* 0x384 */ s8 mTurning;  // placeholder
    /* 0x385 */ s8 m385; // placeholder
    /* 0x386 */ s8 m386; // placeholder
    /* 0x387 */ u8 mBlink;       // blinks while it turns invisible
    /* 0x388 */ f32 mFade;       // the local player's fade (condition 0x17)
    /* 0x38C */ f32 mFadeStep;
    /* 0x390 */ f32 mTurnSpeed;  // 0: by kind
    /* 0x394 */ s16 mTurnFrames;
    /* 0x396 */ u8 unk396[2];
    /* 0x398 */ CreatureMotionMachine mMotions;
    /* 0x3AC */ void* m3AC; // placeholder
    /* 0x3B0 */ MotionStateCCreature* mReflect; // field reflect running beside the motions (placeholder)
    /* 0x3B4 */ u8 m3B4;
    /* 0x3B5 */ u8 unk3B5[3];
};

#endif
