// A creature's model (alone and client): the skeleton with its animations,
// scale and pose, the creature-level effects drawn with it, and the
// per-frame updates. Names are placeholders.
// NONMATCHING: all 71 functions written and in the original order; .data
// and .rodata match. 58 functions match exactly. Close (98-99.9%):
// UpdateBind, V14, Scale, IsState4C, UpdateIdle, StoreArenaA/B, StartAnim,
// V18. Further: JointPosition, PoseOffset, HeadPosition, ScaledSize.
// - JointPosition, HeadPosition, ScaledSize and PoseOffset (with KindInfo,
//   GetWeaponKind and GetJoint) are very likely const members: their
//   loads through this are scheduled above stack stores, as only a const
//   this allows. Declared const in CCreature.h (and renamed in symbols.txt)
//   the first three match and PoseOffset reaches 99.8% (a cmpw operand
//   order); that header change is not made here.
// - V18: the tint loop's "condition == 5" test is a copy of the condition
//   (mr r0) in the original, with i * 8 kept live across Find. Not
//   reproduced by a switch (either case order), a named copy, a const
//   reference to the table entry, or a reload of gConditionTints[i].
// - StartAnim: on the not-found path the original copies one zero
//   register into size and found; ours materialises each zero. Not fixed by
//   chained assignments, pointer or reference outputs, or a found out-param.
// - UpdateIdle: "reverse = (bool)mBC6A[1]" gives 99.64% (the clrlwi + mr)
//   but is only a same-value cast, so it is not used.
#ifdef MODULE_ALONE
#ifdef MODULE_ALONE
#define gCreatureKindInfo lbl_2_rodata_18258 // link-all: the alone name (tools/linkall/map_nowhere.py)
#endif
#include "alone/AppearanceCCreature.h"
#endif
#include "game/CCreature.h"
#include "game/BitArray.h"
#include "game/Effect.h"
#include "game/main/TFHFCurve.h"
#include "game/main/TFHSubstNode.h"
#include "game/main/SerLoader.h"
#include "game/Camera.h"

// Unreferenced file statics (as in MenuWorldFilterStrategy and
// EffectCCrBeam).
static u32 sRed = 0xA40025FF;
static u32 sYellow = 0xFFD63FFF;
static u32 sGreen = 0x67CC67FF;
static u8 sUnkC = 1;
static f64 sUnk10 = 3.0;
static f64 sUnk18 = 0.5;
static const u32 sUnused[6] = {0xEBEBEBE6, 0x10101010, 0, 0, 6, 0};

f32 GetMassRatio(int a, int b);

// A creature kind's animations: the default one and sixteen by slot.
struct CreatureAnims {
    int mDefault;
    int mIds[16];
};
// Defined at the end of the file, as in the original. Declared with an
// explicit section: a const table defined after its first use otherwise
// goes to .data.
__declspec(section ".rodata") extern const CreatureAnims gCreatureAnims[229];

// Extra animations of some creature kinds, by animation number.
struct AnimOverride {
    int mAnim;
    int mId;
    s8 mLoop;
};
struct AnimOverrides {
    int mKind;
    const AnimOverride* mItems;
    u32 mCount;
};
extern AnimOverrides gAnimOverrides[]; // defined at the end

extern "C" void* fn_800182A8(int heap, u32 size); // allocates from a heap (main.dol)
extern "C" void fn_80018378(void* p);             // frees from a heap (main.dol)

// 80 blocks of 0x7000 bytes and which are in use.
class BlockPool {
public:
    int IndexOf(void* p);
    void Free(void* p);
    void* Alloc();
    void* Block(u32 i);

    /* 0x000000 */ u8 mBlocks[80][0x7000];
    /* 0x230000 */ BitArray<80> mUsed;
    /* 0x23000A */ u8 unk23000A[0x16];
};

// The blocks with reference counts.
class RefBlockPool : public BlockPool {
public:
    RefBlockPool();
    int IndexOf(void* p);
    void* Alloc();
    u32 RefCount(u32 i);
    void* AddRef(u32 i);
    u8 Release(u32 i);
    void* Block(u32 i);

    /* 0x230020 */ u32 mRefs[80];
};

// Blocks loaded by key, shared while referenced.
class ModelCache : public RefBlockPool {
public:
    ModelCache();
    static void* operator new(unsigned long size, int heap) { return fn_800182A8(heap, size); }
    static void operator delete(void* p) { fn_80018378(p); }
    void Free(void* p);
    void ReleaseIndex(u32 i);
    bool IsLocked(u32 key);
    void* Load(u32 key, int arg);

    /* 0x230160 */ u32 mKeys[80]; // 0xFFFFFFFF: free
    /* 0x2302A0 */ BitArray<80> mLocked;
    /* 0x2302AA */ u8 unk2302AA[0x16]; // as after BlockPool::mUsed
};

static inline TFHSubstNodeTransform* Root(ModelSkeleton* model) {
    return model->mBones ? (TFHSubstNodeTransform*)model->mBones[0] : 0;
}

const AnimOverride* FindAnimOverride(int model, int anim);

// --- A batch from the second half (the bigger functions come later). ---

extern "C" {
int fn_3_85440(int kind); // the kind's creature class (Creature_2.cpp)
class TFHModelSubstance* fn_80036FB8(u32 id, void* buffer, int size, int align); // loads a model (main.dol)
int fn_80037130(class TFHModelSubstance* model);
void fn_800370C8(class TFHModelSubstance* model); // frees a model
}

// A value with a set flag (unk_00C2A0.cpp).
struct FlagAndValue {
    u8 IsSet();
    u16 Get();
};

// Per creature kind (0xD0 bytes). Placeholder.
// A point relative to a joint: the joint (0: the root), and whether the
// offset is a point in the joint's space (mode 1) or added after rotating
// it by the root (mode 0).
struct JointVec {
    f32 x, y, z;
};
struct JointOffset {
    int mJoint;
    int mMode;
    JointVec mOffset;
};
struct CreatureKindInfo {
    /* 0x00 */ f32 mSize;
    /* 0x04 */ u32 unk4;
    /* 0x08 */ JointOffset mJoints[10]; // 5: the head
};
extern const CreatureKindInfo gCreatureKindInfo[];

// A model as main.dol loads it: its size at 0x10.
struct LoadedModel {
    u8 unk0[0x10];
    u32 mSize;
};

extern "C" {
void* fn_80036B6C(u32 key, int arg, void* buffer, int size, int align, int flag); // loads into a buffer (main.dol)
void* __nw__FUli(unsigned long size, int heap); // operator new(size, heap) (main.dol)
void* fn_800182A8(int heap, u32 size);          // allocates from a heap (main.dol)
void fn_80036DA8(u32 key);                      // (main.dol)
}
extern "C" bool fn_3_2114C(CCreature* creature); // (CCreature.cpp)

// A linear heap of N bytes (mBase is the next free byte) holding the keys
// of up to K models loaded into it.
template <u32 N, int K>
struct KeyHeap {
    KeyHeap() {
        mBase = this;
        mCount = 0;
    }
    ~KeyHeap() { Reset(); }
    static void* operator new(unsigned long size, int heap) { return __nw__FUli(size, heap); }
    void Reset() {
        for (u32 i = 0; i < mCount; i++) {
            fn_80036DA8(mKeys[i]);
        }
        mCount = 0;
        mBase = this;
    }
    // Loads a model once per key into the free space.
    void Load(u32 key, SerLoader* loader, u32 max) {
        for (u32 i = 0; i < mCount; i++) {
            if (mKeys[i] == key) {
                return;
            }
        }
        if (mCount >= max) {
            while (true) {
            }
        }
        LoadedModel* model =
            (LoadedModel*)fn_80036B6C(key, (int)loader, mBase, N - ((u8*)mBase - (u8*)this), 4, 1);
        if (!model) {
            while (true) {
            }
        }
        if (model == mBase) {
            mKeys[mCount] = key;
            mBase = (u8*)mBase + model->mSize;
            mCount++;
        }
    }

    u8 mData[N];
    void* mBase;
    u32 mCount;
    u32 mKeys[K];
};

// Where model data was copied to ARAM: up to 256 (and 192) entries, and
// the next free ARAM address.
struct ArenaEntry {
    u32 mKey;
    u32 mAddr;
    u32 mSize;
};
struct ArenaA {
    ArenaA() {
        mCount = 0;
        mNext = 0xA04000;
    }
    bool Find(u32 key, u32& addr, u32& size) {
        u32 i;
        for (i = 0; i < mCount; i++) {
            if (key == mEntries[i].mKey) {
                break;
            }
        }
        if (i >= mCount) {
            addr = 0;
            size = 0;
            return false;
        }
        addr = mEntries[i].mAddr;
        size = mEntries[i].mSize;
        return true;
    }
    ArenaEntry mEntries[256];
    u32 mCount;
    u32 mNext;
};
struct ArenaB {
    ArenaB() {
        mCount = 0;
        mNext = 0xD14000;
    }
    bool Find(u32 key, u32& addr, u32& size) {
        u32 i;
        for (i = 0; i < mCount; i++) {
            if (key == mEntries[i].mKey) {
                break;
            }
        }
        if (i >= mCount) {
            addr = 0;
            size = 0;
            return false;
        }
        addr = mEntries[i].mAddr;
        size = mEntries[i].mSize;
        return true;
    }
    ArenaEntry mEntries[192];
    u32 mCount;
    u32 mNext;
};
extern ArenaA gArenaA;
extern ArenaB gArenaB;
extern KeyHeap<0x1A4000, 22>* gModelHeapA;
extern KeyHeap<0x13B000, 14>* gModelHeapB;
extern ModelCache* gModelCache;
extern void* gModelScratch;

void ResetArenaA();
void ResetArenaB();

// The model's vertical offset for some kind and pose pairs.
struct PoseOffset {
    int mKind;
    int mPose;
    f32 mOffset;
};

extern "C" {
void fn_80037360(void* anim);  // frees an animation (main.dol)
void fn_3_9EE00(void* object); // (unk_09ECDC)
void* memcpy(void* dst, const void* src, unsigned long n);
u32 fn_80023394(int a, int b); // reads a file (main.dol)
}
class AMemManager {
public:
    static u8 Store(void* src, u32 aramAddr, u32 size);
};

// Reads from a block of memory (SerLoaderLinear.cpp).
class SerLoaderLinear : public SerLoaderBuffered {
public:
    SerLoaderLinear(void* data, u32 size) : SerLoaderBuffered(size, 0) {
        mData = (u8*)data;
        mBuffer = (u8*)data;
    }
    virtual ~SerLoaderLinear() {}
    virtual u32 Tell() {
        return mPos;
    }

    /* 0x14 */ u8* mData;
};

extern "C" void PSMTXMultVec(const Mtx m, const void* src, void* dst);
extern "C" void PSMTXMultVecSR(const Mtx m, const void* src, void* dst);

extern "C" {
void* fn_8001983C(void* table, u16 id); // the object with an ID (main.dol)
void fn_8003A4E8(ModelSkeleton* model, u32 flags, int anim, TFHSubstNodeTransform* node);
void fn_8003A418(ModelSkeleton* model, int variant);
void* fn_80037250(int id, void* buffer, int size, int align); // loads an animation (main.dol)
void fn_800373BC(void* anim);
void fn_800322AC(void* anim, ModelSkeleton* model);
extern u8 gObjectTable[];
extern int gAppearanceModelId; // the model of a creature without a kind (placeholder)
extern u32 gAppearanceAnimId;  // and its animation
}
extern const u8 gModelVariants[];
int AnimationId(int model, int anim);

extern "C" u32 fn_8001A988(void* rng, int lo, int hi); // a random number in [lo, hi] (main.dol)
extern "C" u8 lbl_801ACAA4[];                        // the game's random generator
extern s8 gAnimLoops[16]; // whether each standard animation loops
const AnimOverride* FindAnimOverride(int model, int anim);

extern "C" {
void* fn_3_875A0(CCreature* creature);           // the first creature of a chain (Creature_2.cpp)
CCreature* fn_3_22EC0(CCreature* creature, int a); // the creature holding it (CCreature.cpp)
void fn_80029A78(int sound, u8 volume, u8 pan, int delay, int fade, s8 force); // plays a sound (main.dol)
}

// One-pointer holders (unk_0385AC.cpp, unk_00CB2C.cpp).
struct PointerSlot {
    void Set(void* p);
    void* Get();

    void* mPtr;
};
struct CreatureRef {
    void Refresh();
    CCreature* mCreature;
};

static inline bool NoneSet(const s8* flags, int count) {
    while (count--) {
        if (flags[count]) {
            return false;
        }
    }
    return true;
}

extern "C" {
f32 fn_3_20644(CCreature* creature);  // the creature's walking speed (placeholder)
}
extern "C" double cos(double);
extern "C" double floor(double);

// The root's position, by value.
static inline Vec3 RootPosition(ModelSkeleton* model) {
    TFHSubstNodeTransform* root = Root(model);
    Vec3 pos;
    pos.x = root->mPos.x;
    pos.y = root->mPos.y;
    pos.z = root->mPos.z;
    return pos;
}
static inline void SetRootPosition(ModelSkeleton* model, Vec3 pos) {
    TFHSubstNodeTransform* root = Root(model);
    root->mPos.x = pos.x;
    root->mPos.y = pos.y;
    root->mPos.z = pos.z;
}

extern "C" {
u8 fn_8001A830(void* rng, u8 lo, u8 hi);   // a random number in [lo, hi] (main.dol)
s16 fn_8001A888(void* rng, s16 lo, s16 hi); // a random number in [lo, hi] (main.dol)
}
extern "C" void fn_8002A3F8(int sound, const Vec3& pos, u8 volume, s16 a, u8 attenuate); // plays a sound at a place (main.dol)

// An effect overlay: shown while its test holds (the first 11, cycled
// through) or for a while once set (the rest).
typedef bool (AppearanceCCreature::*EffectTest)(int arg);
struct EffectOverlay {
    /* 0x00 */ EffectTest mTest;
    /* 0x0C */ int mArg;
    /* 0x10 */ u32 mModel; // 0xFFFFFFFF: none
    /* 0x14 */ u32 mAnim;  // 0xFFFFFFFF: none
    /* 0x18 */ int mVariant;
    /* 0x1C */ s8 mLoop;
};

#define EFFECT_TESTS 11
EffectOverlay gEffectOverlays[] = {
    {&AppearanceCCreature::HasCondition, 1, 0x59E, 0x59F, 0, 1},
    {&AppearanceCCreature::HasCondition, 4, 0x5AF, 0x5B0, 0, 1},
    {&AppearanceCCreature::HasCondition, 9, 0x5A7, 0x5A8, 0, 1},
    {&AppearanceCCreature::HasCondition, 10, 0x5A3, 0x5A4, 0, 1},
    {(EffectTest)&AppearanceCCreature::IsState4C, 0, 0x5B6, 0xFFFFFFFF, 0, 0},
    {(EffectTest)&AppearanceCCreature::IsState4C, 1, 0x5B8, 0xFFFFFFFF, 0, 0},
    {(EffectTest)&AppearanceCCreature::IsState4C, 2, 0x5B5, 0xFFFFFFFF, 0, 0},
    {(EffectTest)&AppearanceCCreature::IsState4C, 3, 0x5B7, 0xFFFFFFFF, 0, 0},
    {(EffectTest)&AppearanceCCreature::IsState4C, 4, 0x5B9, 0xFFFFFFFF, 0, 0},
    {(EffectTest)&AppearanceCCreature::IsState4C, -2, 0x5B4, 0xFFFFFFFF, 0, 0},
    {(EffectTest)&AppearanceCCreature::IsCharged, 0, 0x5A0, 0xFFFFFFFF, 0, 0},
    {0, 0, 0xFFFFFFFF, 0xFFFFFFFF, 0, 0},
    {0, 0, 0x59C, 0x59D, 0, 0},
    {0, 0, 0x5A5, 0x5A6, 0, 1},
    {0, 0, 0x5B1, 0x5B2, 0, 0},
    {0, 0, 0x5AD, 0x5AE, 0, 1},
    {0, 0, 0x5A9, 0x5AA, 0, 0},
    {0, 0, 0x5A1, 0x5A2, 0, 0},
    {0, 0, 0x5AB, 0x5AC, 0, 0},
    {0, 0, 0x1614, 0x1615, 0, 0},
    {0, 0, 0x1612, 0x1613, 0, 0},
};

static inline f32 WrapAngle(f32 a) {
    while (a < 0.0f) {
        a += 6.2831855f;
    }
    while (a > 6.2831855f) {
        a -= 6.2831855f;
    }
    return a;
}

// A marker placed at a joint (unk_09ECDC). Placeholder names.
struct JointMarker {
    static void* operator new(unsigned long size);
    JointMarker();

    /* 0x00 */ Vec3 mPos;
    /* 0x0C */ u8 unkC[0x10];
};

extern "C" {
Vec2* fn_80008738(Vec2* out, const Vec3* in);  // (x, z) (main.dol)
f32 fn_8000874C(const Vec2* a, const Vec2* b); // the distance (main.dol)
void fn_8003A9B4(ModelSkeleton* model, int index, MtxPtr out); // a node's world matrix (main.dol)
void fn_8003A888(ModelSkeleton* model, int mode);
void fn_8003A8D0(ModelSkeleton* model, const TFHColor& color);
u8 fn_80005C64();
double acos(double);
double sin(double);
int abs(int);
}
CCreature* fn_3_22EC0(CCreature* creature, int a);
extern "C" u8 fn_3_22F28(CCreature* creature); // hidden from the local player (CCreature.cpp, placeholder)
u8 CanSeeHidden(CCreature* player); // (CCreature.cpp, placeholder)
u8 IsDrawn(CCreature* creature);    // (CCreature.cpp, placeholder)
extern CCreature* gLocalPlayer;
extern s8 lbl_3_bss_5B78C;

// The tint of each condition, cycled through.
struct ConditionTint {
    int mCondition;
    u8 mColor[4];
};
const ConditionTint gConditionTints[9] = {
    {0, {0xFF, 0xFF, 0x80, 0}},  {3, {0xFF, 0x40, 0x40, 0}}, {6, {0x40, 0x40, 0xFF, 0}},
    {0xB, {0xAA, 0x3C, 0xFF, 0}}, {0xC, {0x64, 0x1E, 0x8C, 0}}, {5, {0xFF, 0xFF, 0xFF, 0}},
    {0x18, {0xA0, 0x28, 0, 0}},  {0x19, {0, 0xA0, 0x28, 0}},   {0x1A, {0xFF, 0xFF, 0xFF, 0}},
};
#define CONDITION_TINTS 9

#define IsBadFloat(x) ((*(u32*)&(x) & 0x7FFFFFFF) == 0x7FFFFFFF)

static inline void PlaceAt(TFHModelSubstance* model, const Vec3& pos) {
    TFHSubstNodeTransform* root = Root((ModelSkeleton*)model);
    root->mPos.x = pos.x;
    root->mPos.y = pos.y;
    root->mPos.z = pos.z;
}

// --- The model block cache. Placeholder names. ---

extern "C" {
void fn_80036DA8(u32 key);                                                          // (main.dol)
void* fn_80036B6C(u32 key, int arg, void* buffer, int size, int align, int flag); // loads into a block (main.dol)
}

AppearanceCCreature::AppearanceCCreature(CCreature* owner) {
    mBC24 = 0;
    mAnim = 0;
    mEffectModel = 0;
    mEffectAnim = 0;
    mBC34 = 0;
    mBC38 = 0;
    mBC3C = 0;
    mOwner = owner;
    mKind = 0;
    m50 = -1;
    mBC54 = 0;
    mBC56 = 0;
    mBC5A = 0;
    mBC5C = 0;
    mBC5E = 0;
    mBC60 = -1;
    mBC61 = -1;
    mBC62 = -1;
    mBC6E = 1;
    mBC6F = 1;
    mBC78 = 0;
    mShadowOn = 1;
    mBC7E = 0;
    mMarker = 0;
    mBC90 = 0;
}

AppearanceCCreature::~AppearanceCCreature() {
    if (!gModelCache) {
        while (true) {
        }
    }
    if (mBC78) {
        fn_800370C8(mBC78);
        mBC78 = 0;
    }
    if (mSkeleton) {
        fn_800370C8((TFHModelSubstance*)mSkeleton);
        mSkeleton = 0;
    }
    if (mAnim) {
        fn_80037360(mAnim);
        mAnim = 0;
    }
    if (mBC24) {
        gModelCache->Free(mBC24);
        mBC24 = 0;
    }
    if (mEffectModel) {
        fn_800370C8(mEffectModel);
        mEffectModel = 0;
    }
    if (mEffectAnim) {
        fn_80037360(mEffectAnim);
        mEffectAnim = 0;
    }
    if (mBC34) {
        fn_800370C8((TFHModelSubstance*)mBC34);
        mBC34 = 0;
    }
    if (mMarker) {
        fn_3_9EE00(mMarker);
        mMarker = 0;
    }
    if (mBC38) {
        fn_800370C8((TFHModelSubstance*)mBC38);
        mBC38 = 0;
    }
    if (mBC3C) {
        fn_80037360(mBC3C);
        mBC3C = 0;
    }
}

u8 AppearanceCCreature::Setup(int kind, const Vec3* pos, int mode, f32 angle) {
    mKind = kind;
    mMode = mode;
    mShadowOn2 = 1;
    *(u8*)&mPose48 = 0xFF;
    mBC64 = 0;
    mBC69 = 0;
    mBC6A[0] = 0;
    mBC6A[1] = 0;
    mBC6A[2] = 0;
    mShieldTurn = 0.017453292f;
    mShieldGlow = 0.0f;
    if (kind) {
        u32 id = AnimationId(kind, -1);
        if (id == 0xFFFFFFFF) {
            while (true) {
            }
        }
        mSkeleton = (ModelSkeleton*)fn_80036FB8(id, mModelBuffer, 0x7000, 4);
        if (!mSkeleton) {
            while (true) {
            }
        }
        if (fn_80037130((TFHModelSubstance*)mSkeleton) < 0) {
            while (true) {
            }
        }
        SetPosition(pos);
        SetAngle(angle);
        fn_8003A418(mSkeleton, gModelVariants[mKind]);
        mSkeleton->mShown = 1;
        mSkeleton->mLength = gModelInfo[kind].mLength;
        SetScale(1.0f);
        bool start = false;
        if (mMode == 2 && mKind != 0) {
            start = true;
        }
        if (start) {
            StartAnim(0, 1, 1);
        }
    } else {
        if (mMode != 2) {
            while (true) {
            }
        }
        mSkeleton = (ModelSkeleton*)fn_80036FB8(gAppearanceModelId, mModelBuffer, 0x7000, 4);
        if (!mSkeleton) {
            while (true) {
            }
        }
        if (fn_80037130((TFHModelSubstance*)mSkeleton) < 0) {
            while (true) {
            }
        }
        ((TFHModelSubstance*)mSkeleton)->mLightMask = 2;
        if (gAppearanceAnimId != 0xFFFFFFFF) {
            mAnim = (ModelAnimSlot*)fn_80037250(gAppearanceAnimId, mAnimBuffer, 0x2800, 4);
            if (!mAnim) {
                while (true) {
                }
            }
            fn_800373BC(mAnim);
            fn_800322AC(mAnim, mSkeleton);
            *(s8*)&mAnim->mNode->mLoop = 1;
        }
    }
    return 1;
}

// The ID of a model's animation (-1 for the default one).
int AnimationId(int model, int anim) {
    int id = -1;
    if (anim < 16) {
        int kind = gCreatureKindTable[model];
        if (anim == -1) {
            id = gCreatureAnims[kind].mDefault;
        } else {
            id = gCreatureAnims[kind].mIds[anim];
        }
    } else {
        const AnimOverride* item = FindAnimOverride(model, anim);
        if (item) {
            id = item->mId;
        }
    }
    return id;
}

const AnimOverride* FindAnimOverride(int model, int anim) {
    int kind = gCreatureKindTable[model];
    for (const AnimOverrides* table = gAnimOverrides; table->mItems; table++) {
        if (kind == table->mKind) {
            const AnimOverride* item = table->mItems;
            for (u32 i = 0; i < table->mCount; i++, item++) {
                if (anim == item->mAnim) {
                    return item;
                }
            }
            break;
        }
    }
    return 0;
}

void AppearanceCCreature::InitHeaps() {
    gModelHeapA = new (2) KeyHeap<0x1A4000, 22>;
    gModelHeapB = new (2) KeyHeap<0x13B000, 14>;
    gModelCache = new (2) ModelCache;
    gModelScratch = fn_800182A8(2, 0x7000);
    if (!gModelScratch) {
        while (true) {
        }
    }
    AppearanceCPlayer::InitPool();
    AppearanceCNpc::InitPool();
}

void AppearanceCCreature::ReleaseHeaps() {
    AppearanceCNpc::ReleasePool();
    AppearanceCPlayer::ReleasePool();
    ResetAll();
    if (gModelHeapA) {
        delete gModelHeapA;
        gModelHeapA = 0;
    }
    if (gModelHeapB) {
        delete gModelHeapB;
        gModelHeapB = 0;
    }
    if (gModelCache) {
        delete gModelCache;
        gModelCache = 0;
    }
    if (gModelScratch) {
        operator delete(gModelScratch);
        gModelScratch = 0;
    }
}

void AppearanceCCreature::Sync() {
    SyncModel();
}

void AppearanceCCreature::SetPosition(const Vec3* pos) {
    Appearance::SetPosition(pos);
}

void AppearanceCCreature::SetAngle(f32 angle) {
    if (mMode != 2) {
        Appearance::SetAngle(angle);
    }
}

Vec3 AppearanceCCreature::Position() {
    TFHSubstNodeTransform* root = Root(mSkeleton);
    Vec3 pos;
    pos.x = root->mPos.x;
    pos.y = root->mPos.y;
    pos.z = root->mPos.z;
    return pos;
}

f32 AppearanceCCreature::Scale() {
    if (mKind != 0) {
        if (((CreatureStatus*)mOwner->GetStatus())->mState == 0x11 && (mOwner->mType & 0x10)) {
            return GetMassRatio(mOwner->unk2, mKind);
        }
        return gModelInfo[mKind].mScale;
    }
    return 1.0f;
}

void AppearanceCCreature::SetScale(f32 scale) {
    f32 s = scale * Scale();
    TFHSubstNodeTransform* root = Root(mSkeleton);
    root->mScale.x = s;
    root->mScale.y = s;
    root->mScale.z = s;
}

void AppearanceCCreature::SetScale3(f32 x, f32 y, f32 z) {
    f32 scale = Scale();
    TFHSubstNodeTransform* root = Root(mSkeleton);
    root->mScale.x = scale * x;
    root->mScale.y = scale * y;
    root->mScale.z = scale * z;
}

void AppearanceCCreature::PlayAnim(int mode, int anim, u8 priority, bool hold, int arg, int speed) {
    if (priority < mBC69) {
        return;
    }
    StartAnim(anim, speed, 0);
    mBC69 = priority;
    mBC68 = hold;
    mBC64 = arg;
    if (hold && mAnim) {
        *(s8*)&mAnim->mNode->mLoop = 0;
    }
    if (mode == 2) {
        if (fn_3_2114C(mOwner)) {
            mode = 0;
        } else {
            mode = 1;
        }
    }
    switch (mode) {
    case 0:
        mOwner->SetFlagPair(0, 0);
        break;
    case 1:
        mOwner->SetFlagPair(0, 1);
        break;
    }
}

void AppearanceCCreature::ClearFlag69() {
    mBC69 = 0;
    mOwner->SetFlagPair(0, 0);
}

void AppearanceCCreature::Shake(f32 time) {
    if (mMode != 2 && mAnim) {
        TFHSubstNodeAnimation* node = mAnim->mNode;
        node->mTime = time;
        node->WrapTime();
    }
}

void AppearanceCCreature::ShakeToEnd() {
    if (mMode != 2 && mAnim) {
        TFHSubstNodeAnimation* node = mAnim->mNode;
        node->mTime = node->mNode->mEndTime;
        node->WrapTime();
    }
}

void AppearanceCCreature::SetPose(int pose) {
    if (mMode != 2 && mAnim) {
        *(s8*)&mAnim->mNode->mLoop = pose;
    }
}

void AppearanceCCreature::SetGlow(f32 speed) {
    if (mMode != 2 && mAnim) {
        mAnim->mNode->mSpeed = speed;
    }
}

void AppearanceCCreature::StartAnim(int anim, int force, int randomize) {
    bool noModel = false;
    if (mMode == 2 && mKind == 0) {
        noModel = true;
    }
    if (noModel) {
        return;
    }
    if (!(u8)force && anim == *(u8*)&mPose48) {
        return;
    }
    if (mAnim) {
        fn_80037360(mAnim);
        mAnim = 0;
    }
    if (mBC24) {
        gModelCache->Free(mBC24);
        mBC24 = 0;
    }
    *(u8*)&mPose48 = anim;
    mHeight = PoseOffset();
    u32 id = AnimationId(mKind, anim);
    if (id == 0xFFFFFFFF) {
        return;
    }
    if (anim < 16) {
        u32 addr;
        u32 size;
        bool found;
        found = gArenaA.Find(id, addr, size);
        if (!found) {
            gArenaB.Find(id, addr, size);
        }
        if (size == 0) {
            while (true) {
            }
        }
        if (size > 0x7000) {
            while (true) {
            }
        }
        SerLoaderAMem loader(addr, size, gModelScratch, 0);
        mBC24 = gModelCache->Load(id, (int)&loader);
        if (!mBC24) {
            while (true) {
            }
        }
        if (!gModelCache->IsLocked(id)) {
            while (true) {
            }
        }
    }
    mAnim = (ModelAnimSlot*)fn_80037250(id, mAnimBuffer, 0x2800, 4);
    if (!mAnim) {
        return;
    }
    fn_800373BC(mAnim);
    fn_800322AC(mAnim, mSkeleton);
    if ((u8)randomize) {
        u32 frames = mAnim->mNode->mNode->mEndTime;
        if (frames) {
            u32 frame = fn_8001A988(lbl_801ACAA4, 0, frames - 1);
            TFHSubstNodeAnimation* node = mAnim->mNode;
            node->mTime = frame;
            node->WrapTime();
        }
    }
    if (anim < 16) {
        *(s8*)&mAnim->mNode->mLoop = gAnimLoops[anim] != 0;
    } else {
        *(s8*)&mAnim->mNode->mLoop = FindAnimOverride(mKind, anim)->mLoop != 0;
    }
    if (anim == 0 || anim == 1) {
        mBC5E = 0;
        mBC6E = 1;
        mBC6F = 1;
    }
}

void AppearanceCCreature::UpdateIdle() {
    CCreature* owner = mOwner;
    CCondition* conditions = &owner->mShownCondition;
    int anim;
    int moveMode = 0;
    int random = 0;
    u8 reverse = 0;
    f32 speed = -1.0f;
    if (owner->mAnimOverride != 0xFF) {
        anim = owner->mAnimOverride;
    } else if ((!(owner->mFlags23 & 1) && (s16)owner->mDelayedHp == 0) ||
               conditions->Id(conditions->Find(4)) == 4) {
        anim = 6;
    } else if (conditions->mSlots[2] == 3) {
        anim = 0;
        moveMode = 1;
        f32 phase = mBobPhase + 1.5707964f;
        while (phase < 0.0f) {
            phase += 6.2831855f;
        }
        while (phase > 6.2831855f) {
            phase -= 6.2831855f;
        }
        mBobPhase = phase;
        Vec3 pos = RootPosition(mSkeleton);
        pos.x += 0.05f * (f32)cos(mBobPhase);
        SetRootPosition(mSkeleton, pos);
    } else if (mOwner->m385) {
        speed = 0.0f;
        anim = 1;
    } else if (mBC6A[0]) {
        anim = 1;
        moveMode = 2;
        reverse = mBC6A[1] != 0;
    } else if (mOwner->CanGuard() || ((mOwner->mType & 0x20) && mOwner->V70())) {
        anim = 2;
        moveMode = 1;
        random = 1;
    } else {
        anim = 0;
        moveMode = 1;
        random = 1;
    }
    if (*(u8*)&mPose48 != 0xFF) {
        random = 0;
    }
    StartAnim(anim, 0, random);
    if (speed >= 0.0f) {
        Shake(speed);
    } else {
        speed = 1.0f;
        switch (moveMode) {
        case 1:
            if (conditions->Id(conditions->Find(2)) == 2) {
                speed = 0.5f;
            }
            if (conditions->Id(conditions->Find(3)) == 3) {
                speed = 0.0f;
            }
            break;
        case 2: {
            f32 v;
            if (mOwner->mMover.mActive) {
                v = mOwner->mMover.Speed(mOwner);
            } else {
                v = fn_3_20644(mOwner);
            }
            f32 rate = 0.5f * (f32)floor((v / gModelInfo[mOwner->unk2].mWalkSpeed + 0.25f) / 0.5f);
            speed = 3.0f;
            if (rate < speed) {
                speed = rate;
            }
            speed = speed > 0.5f ? speed : 0.5f;
            break;
        }
        }
        if (reverse) {
            speed = -speed;
        }
        SetGlow(speed);
    }
    mBC69 = 0;
}

void AppearanceCCreature::V14() {
    CCreature* owner = mOwner;
    if (mMode == 2) {
        return;
    }
    if (owner->mShownCondition.mSlots[2] != 3) {
        mBobPhase = 0.0f;
    }
    if (mBC69) {
        if (mBC68) {
            if (mAnim) {
                bool done = false;
                TFHSubstNodeAnimation* node = mAnim->mNode;
                if (!node->mLoop && node->mTime >= node->mNode->mEndTime) {
                    done = true;
                }
                if (done) {
                    ClearFlag69();
                }
            } else {
                ClearFlag69();
            }
        } else if (mBC64 > 0 && --mBC64 <= 0) {
            ClearFlag69();
        }
    }
    if (!mBC69) {
        UpdateIdle();
    }

    // a hum for three kinds while they stand
    if (*(u8*)&mPose48 == 1) {
        if (mKind == 0x25E || mKind == 0x25F || mKind == 0x260) {
            if (--mBC5C <= 0) {
                fn_8002A3F8(0x120, mOwner->GetPosition(), 100, 0, 1);
                mBC5C = 40;
            }
        }
    } else {
        mBC5C = 0;
    }

    // blinking
    if (*(u8*)&mPose48 == 0 || *(u8*)&mPose48 == 1) {
        TFHSubstNodeMaterial* eye0;
        TFHSubstNodeMaterial* eye2;
        TFHSubstNodeMaterial* eye1;
        if (mOwner->mFlags23 & 4) {
            mBC6E = 1;
            mBC5E = 0;
            mBC6F = 1;
        } else if (--mBC5E <= 0) {
            if (mBC6E) {
                mBC6E = 0;
                if (!mBC6F && !fn_8001A830(lbl_801ACAA4, 0, 9)) {
                    mBC5E = 2;
                    mBC6F = 1;
                } else {
                    mBC5E = fn_8001A888(lbl_801ACAA4, 30, 150);
                    mBC6F = 0;
                }
            } else {
                mBC6E = 1;
                mBC5E = 3;
            }
        }
        int closed = mBC6E ? 1 : 0;
        if ((mKind >= 1 && mKind <= 0x20) || (mKind >= 0x148 && mKind <= 0x24B)) {
            eye0 = (TFHSubstNodeMaterial*)mSkeleton->Bone(9);
            eye1 = (TFHSubstNodeMaterial*)mSkeleton->Bone(10);
            eye2 = (TFHSubstNodeMaterial*)mSkeleton->Bone(11);
            if (eye0->mType == 5 && eye1->mType == 5 && eye2->mType == 5) {
                eye0->Vfunc2C(closed);
                eye1->Vfunc2C(closed);
                eye2->Vfunc2C(closed);
            }
        }
    }

    // the shield spins
    if (GetWeaponKind() == 0x71) {
        f32 target;
        f32 step;
        if (mShieldGlow != 0.0f) {
            step = mShieldGlow;
            target = mShieldFade;
        } else {
            step = 0.0017453294f;
            switch (*(u8*)&mPose48) {
            case 0:
            case 1:
                target = 0.017453292f;
                break;
            default:
                target = 0.034906585f;
                break;
            }
        }
        if (mShieldTurn < target - step) {
            mShieldTurn += step;
        } else if (mShieldTurn > target + step) {
            mShieldTurn -= step;
        } else {
            mShieldTurn = target;
        }
        ModelBone* shield = mSkeleton->Bone(45);
        BoneRot rot = shield->mRot;
        rot.y += mShieldTurn;
        shield->mRot = rot;
        shield->mRot.x = WrapAngle(shield->mRot.x);
        shield->mRot.y = WrapAngle(shield->mRot.y);
        shield->mRot.z = WrapAngle(shield->mRot.z);
    }

    // the effect overlay: a timed one, else the next test that holds
    if (mBC61 != -1 && mBC58 >= 0) {
        if (mBC58-- <= 0) {
            mBC61 = -1;
        }
    }
    if (mBC61 == -1) {
        if (mBC60 != -1 && mBC56 > 0) {
            EffectOverlay* effect = &gEffectOverlays[mBC60];
            if (!effect->mTest || !(this->*effect->mTest)(effect->mArg)) {
                mBC60 = -1;
                mBC56 = 0;
            }
        }
        if (mBC56 <= 0) {
            int i = (mBC60 + 1) % EFFECT_TESTS;
            u32 n;
            for (n = 0; n < EFFECT_TESTS; n++) {
                EffectOverlay* effect = &gEffectOverlays[i];
                if (effect->mTest && (this->*effect->mTest)(effect->mArg)) {
                    mBC60 = i;
                    mBC56 = 20;
                    break;
                }
                i = (i + 1) % EFFECT_TESTS;
            }
            if (n >= EFFECT_TESTS) {
                mBC60 = -1;
                mBC56 = 0;
            }
        }
        if (mBC56 > 0) {
            mBC56--;
        }
    }
    s8 shown = mBC61 != -1 ? mBC61 : mBC60;
    if (mBC62 == shown) {
        return;
    }
    mBC62 = shown;
    if (mEffectModel) {
        fn_800370C8(mEffectModel);
        mEffectModel = 0;
    }
    if (mEffectAnim) {
        fn_80037360(mEffectAnim);
        mEffectAnim = 0;
    }
    if (mBC62 == -1) {
        return;
    }
    EffectOverlay* effect = &gEffectOverlays[mBC62];
    if (effect->mModel == 0xFFFFFFFF) {
        return;
    }
    mEffectModel = fn_80036FB8(effect->mModel, mEffectBuffer, 0xC00, 4);
    if (!mEffectModel) {
        return;
    }
    ((ModelSkeleton*)mEffectModel)->mShown15 = 1;
    fn_8003A418((ModelSkeleton*)mEffectModel, effect->mVariant);
    fn_80037130(mEffectModel);
    if (effect->mAnim == 0xFFFFFFFF) {
        return;
    }
    mEffectAnim = (ModelAnimSlot*)fn_80037250(effect->mAnim, mEffectAnimBuffer, 0x400, 4);
    if (!mEffectAnim) {
        return;
    }
    fn_800373BC(mEffectAnim);
    fn_800322AC(mEffectAnim, (ModelSkeleton*)mEffectModel);
    *(s8*)&mEffectAnim->mNode->mLoop = effect->mLoop != 0;
}

bool AppearanceCCreature::HasCondition(int id) {
    CCondition& conditions = mOwner->mShownCondition;
    return conditions.mSlots[conditions.Find(id)] == id;
}

bool AppearanceCCreature::IsState4C(s8 state) {
    return mOwner->m4C == state;
}

u8 AppearanceCCreature::IsCharged() {
    if (mOwner->V88()) {
        if (mOwner->V88()->IsSet()) {
            return 1;
        }
        if (mOwner->V88()->Get() >= 100) {
            return 1;
        }
    }
    return 0;
}

void AppearanceCCreature::UpdateAll() {
    AppearanceCPlayer::UpdateAll();
    AppearanceCNpc::UpdateAll();
}

#pragma push
#pragma opt_common_subs off
void AppearanceCCreature::V18() {
    if (mSkeleton) {
        // the name fades in near the camera
        Vec2 camera;
        fn_80008738(&camera, &gCamera.mFollow.mCur.mTarget);
        f32 distance = fn_8000874C(&mOwner->mPos, &camera) - mOwner->mRadius;
        CCreature* owner = mOwner;
        if (owner->m36B && distance <= 30.0f) {
            int alpha = owner->m36C + 0x40;
            owner->m36C = alpha < 0xFF ? alpha : 0xFF;
        } else {
            int alpha = owner->m36C - 0x40;
            owner->m36C = alpha > 0 ? alpha : 0;
        }

        // the arm reaches for the creature it holds
        if (mMode != 2 && mOwner->V78()) {
            CCreature* held = fn_3_22EC0(mOwner, 1);
            f32 reach = ScaledSize();
            f32 size = held->mModel->ScaledSize();
            ModelSkeleton* other = held->mModel->mSkeleton;
            Mtx hand;
            Mtx target;
            fn_8003A9B4(mSkeleton, 7, hand);
            if (!(held->mType & 0x80)) {
                fn_8003A9B4(other, 8, target);
            } else {
                fn_8003A9B4(other, 2, target);
                size = 0.0f;
            }
            Vec d;
            Vec pos;
            d.y = target[1][3] - hand[1][3];
            d.z = target[2][3] - hand[2][3];
            d.x = target[0][3] - hand[0][3];
            f32 length = PSVECMag(&d);
            if (reach + size >= length) {
                f32 c = (length * length + reach * reach - size * size) / (2.0f * length * reach);
                if (c > 1.0f) {
                    c = 1.0f;
                } else if (c < -1.0f) {
                    c = -1.0f;
                }
                f32 angle = acos(c);
                Vec dir = d;
                Vec up = {0.0f, 1.0f, 0.0f};
                Vec side;
                PSVECNormalize(&dir, &dir);
                PSVECCrossProduct(&dir, &up, &side);
                PSVECNormalize(&side, &side);
                PSVECCrossProduct(&side, &dir, &up);
                Mtx m;
                m[0][0] = dir.x;
                m[1][0] = dir.y;
                m[2][0] = dir.z;
                m[0][1] = up.x;
                m[1][1] = up.y;
                m[2][1] = up.z;
                m[0][2] = side.x;
                m[1][2] = side.y;
                m[2][2] = side.z;
                m[0][3] = hand[0][3];
                m[1][3] = hand[1][3];
                m[2][3] = hand[2][3];
                pos.x = reach * (f32)cos(angle);
                pos.y = -(reach * (f32)sin(angle));
                pos.z = 0.0f;
                PSMTXMultVec(m, &pos, &pos);
            } else {
                pos.x = 0.5f * (hand[0][3] + target[0][3]);
                pos.y = 0.5f * (hand[1][3] + target[1][3]);
                pos.z = 0.5f * (hand[2][3] + target[2][3]);
            }
            if (!IsBadFloat(pos.x) && !IsBadFloat(pos.y) && !IsBadFloat(pos.z)) {
                PlaceAt(mBC78, *(Vec3*)&pos);
            }
        }

        CCondition* conditions;
        u8 shown = 0;
        conditions = &mOwner->mShownCondition;
        if (mShadowOn2 && IsDrawn(mOwner)) {
            shown = 1;
        }
        Root(mSkeleton)->mVisible = shown;
        if (mBC34) {
            Vec3 joint;
            GetJoint(&joint, 8);
            PlaceAt(mBC34, joint);
            Root((ModelSkeleton*)mBC34)->mVisible = shown;
        }

        // the tint of the conditions, cycled through
        CCreature* local = gLocalPlayer;
        if (mOwner != local && fn_3_22F28(mOwner)) {
            m50 = 5;
            mBC54 = 0;
        } else if (mBC54 == 0) {
            int i = (m50 + 1) % CONDITION_TINTS;
            u32 n;
            for (n = 0; n < CONDITION_TINTS; n++) {
                int condition = gConditionTints[i].mCondition;
                if (conditions->Id(conditions->Find(condition)) == condition) {
                    if (condition == 5) {
                        m50 = i;
                        mBC54 = 20;
                    } else {
                        m50 = i;
                        mBC54 = 20;
                    }
                    break;
                }
                i = (i + 1) % CONDITION_TINTS;
            }
            if (n >= CONDITION_TINTS) {
                m50 = -1;
            }
        } else {
            int condition = gConditionTints[m50].mCondition;
            if (conditions->Id(conditions->Find(condition)) != condition) {
                m50 = -1;
                mBC54 = 0;
            }
        }
        if (m50 == -1 && mBC54 != 0) {
            while (true) {
            }
        }
        if (mKind != 0x12 && !mTinted) {
            TFHColor color = {0xFF, 0xFF, 0xFF, 0xFF};
            int mode = 0;
            if (m50 != -1) {
                f32 t = 1.0f - (f32)abs(mBC54 - 10) / 10.0f;
                const u8* rgb = gConditionTints[m50].mColor;
                color.r = rgb[0];
                color.g = rgb[1];
                color.b = rgb[2];
                if (m50 != 5) {
                    mode = 1;
                    color.a = 200.0f * t;
                } else {
                    color.a = 0xFF;
                    if (!CanSeeHidden(local)) {
                        color.a = 0;
                    }
                    mode = 0;
                }
            }
            if (mBC54) {
                mBC54--;
            }
            fn_8003A888(mSkeleton, mode);
            fn_8003A8D0(mSkeleton, color);
        }

        if (mMode != 2 && mEffectModel) {
            Vec3 joint;
            GetJoint(&joint, 5);
            PlaceAt(mEffectModel, joint);
            u8 on = 0;
            if (shown && mBC5A == 0) {
                on = 1;
            }
            Root((ModelSkeleton*)mEffectModel)->mVisible = on;
        }
        if (mMode != 2 && mBC38) {
            Vec3 joint;
            GetJoint(&joint, 5);
            PlaceAt(mBC38, joint);
            Root((ModelSkeleton*)mBC38)->mVisible = shown;
        }
        UpdateField();

        // the shadow fades with height
        f32 height = mOwner->GroundHeight();
        height = height < 30.0f ? height : 30.0f;
        height = height > 10.0f ? height : 10.0f;
        mSkeleton->mShadow = (30.0f - height) / 20.0f;

        if (!fn_80005C64()) {
            if (lbl_3_bss_5B78C && mOwner->unk48 == 0 && !((mOwner->mFlags21 >> 7) & 1) && (mOwner->mFlags22 & 0x40)) {
                if (!mMarker) {
                    mMarker = new JointMarker;
                }
            } else if (mMarker) {
                fn_3_9EE00(mMarker);
                mMarker = 0;
            }
        }
        if (mMarker) {
            Vec3 joint;
            GetJoint(&joint, 6);
            mMarker->mPos = joint;
        }
    }
    int left = mBC5A - 1;
    mBC5A = left > 0 ? left : 0;
}
#pragma pop

#ifdef MODULE_ALONE
// In alone these CCreature defaults live here (client: CAbio_3.cpp).
bool CCreature::V78() const {
    return mHolding != 0xFFFF;
}
#endif

u8 AppearanceCCreature::IsCreatureKind() {
    switch (fn_3_85440(mKind)) {
    case 0x10:
    case 0x12:
    case 0x40:
    case 0x80:
        return 1;
    }
    return 0;
}

void AppearanceCCreature::Hold(u16 target, u8 effect) {
    if (mMode == 2) {
        while (true) {
        }
    }
    if (!IsCreatureKind()) {
        while (true) {
        }
    }
    CCreature* other = (CCreature*)fn_8001983C(gObjectTable, target);
    if (!other->mModel->IsCreatureKind()) {
        while (true) {
        }
    }
    if (mOwner->mType & 0x10) {
        ((AppearanceCPlayer*)this)->Release();
    }
    if (other->mType & 0x10) {
        ((AppearanceCPlayer*)other->mModel)->Release();
    }
    mBC78 = fn_80036FB8(0x70000009, mHeldBuffer, 0x400, 4);
    fn_80037130(mBC78);
    Root((ModelSkeleton*)mBC78)->mVisible = 0;
    if (mOwner->mType & 0x80) {
        while (true) {
        }
    }
    UpdateBind(1);
    other->mModel->UpdateBind(1);
    if (effect && !(other->mType & 0x80)) {
        EffectSpec spec = {0x5ED, 0xF, 0, 1.0f, 10, 0, 1, 0, 0x101, 0};
        DropIfDead(new (4) EffectCCr(&spec, mOwner));
        spec.unkC = 4;
        spec.unk4 += 30;
        PointerSlot chain;
        for (chain.Set(fn_3_875A0(mOwner)); chain.mPtr; ((CreatureRef*)&chain)->Refresh()) {
            DropIfDead(new (4) EffectCCr(&spec, (CCreature*)chain.Get()));
        }
        fn_80029A78(7, 100, 0x40, 0, 0, 0);
    }
}

void AppearanceCCreature::Detach(u16 held) {
    if (mMode == 2) {
        while (true) {
        }
    }
    CCreature* other = (CCreature*)fn_8001983C(gObjectTable, held);
    ModelSkeleton* mine = mSkeleton;
    ModelSkeleton* theirs = other->mModel->mSkeleton;
    if (mOwner->mType & 0x80) {
        while (true) {
        }
    }
    fn_8003A4E8(mine, 0x80000000, 4, 0);
    ((TFHSubstNodeTransform*)mine->Bone(7))->SetAnimated(1);
    if (!(other->mType & 0x80)) {
        fn_8003A4E8(theirs, 0x80000000, 5, 0);
        ((TFHSubstNodeTransform*)theirs->Bone(8))->SetAnimated(1);
    }
    if (mBC78) {
        fn_800370C8(mBC78);
        mBC78 = 0;
    }
}

void AppearanceCCreature::UpdateBind(u8 force) {
    CCreature* owner = mOwner;
    if (owner->mType & 0x80) {
        return;
    }
    if (mMode == 2) {
        return;
    }
    bool bound = NoneSet(&owner->mBinds, 1) && !(owner->mFlags21 & 0x80);
    if (!force && mBound == bound) {
        return;
    }
    mBound = bound;
    if (mBound) {
        if (mOwner->V74()) {
            AppearanceCCreature* holder = fn_3_22EC0(mOwner, 0)->mModel;
            if (!holder->mBC78) {
                while (true) {
                }
            }
            fn_8003A4E8(mSkeleton, 0x80000000, 5, Root((ModelSkeleton*)holder->mBC78));
            TFHSubstNodeTransform* hand = (TFHSubstNodeTransform*)mSkeleton->Bone(8);
            hand->SetAnimated(0);
            hand->ResetPose();
        }
        if (mOwner->V78()) {
            if (!mBC78) {
                while (true) {
                }
            }
            fn_8003A4E8(mSkeleton, 0x80000000, 4, Root((ModelSkeleton*)mBC78));
            TFHSubstNodeTransform* hand = (TFHSubstNodeTransform*)mSkeleton->Bone(7);
            hand->SetAnimated(0);
            hand->ResetPose();
        }
    } else {
        if (mOwner->V74()) {
            fn_8003A4E8(mSkeleton, 0x80000000, 5, 0);
            ((TFHSubstNodeTransform*)mSkeleton->Bone(8))->SetAnimated(1);
        }
        if (mOwner->V78()) {
            fn_8003A4E8(mSkeleton, 0x80000000, 4, 0);
            ((TFHSubstNodeTransform*)mSkeleton->Bone(7))->SetAnimated(1);
        }
    }
}

#ifdef MODULE_ALONE
bool CCreature::V74() const {
    return mHeldBy != 0xFFFF;
}
#endif

void AppearanceCCreature::SetEffect(u32 effect, int frames) {
    if (mMode == 2) {
        while (true) {
        }
    }
    if (effect < 0x15) {
        mBC61 = effect;
        mBC58 = frames;
        mBC56 = 0;
    }
}

void AppearanceCCreature::ClearEffect() {
    mBC61 = -1;
    mBC58 = 0;
    mBC56 = 0;
}

// Loads a model into one of the key heaps.
void LoadIntoHeap(u32 key, SerLoader* loader, int which) {
    switch (which) {
    case 0:
        gModelHeapA->Load(key, loader, 16);
        break;
    case 1:
        gModelHeapB->Load(key, loader, 12);
        break;
    }
}

void AppearanceCCreature::SyncModel() {
    gModelHeapB->Reset();
    ResetArenaB();
}

void AppearanceCCreature::ResetAll() {
    gModelHeapA->Reset();
    gModelHeapB->Reset();
    ResetArenaA();
    ResetArenaB();
}

void ResetArenaA() {
    gArenaA.mCount = 0;
    gArenaA.mNext = 0xA04000;
}

void ResetArenaB() {
    gArenaB.mCount = 0;
    gArenaB.mNext = 0xD14000;
}

// Copies model data to ARAM once per key.
void StoreArenaA(u32 key, void* data, u32 size) {
    for (u32 i = 0; i < gArenaA.mCount; i++) {
        if (key == gArenaA.mEntries[i].mKey) {
            return;
        }
    }
    if (gArenaA.mCount >= 256) {
        while (true) {
        }
    }
    const u32 aligned = (size + 31) & ~31;
    if (gArenaA.mNext - 0xA04000 + aligned > 0x310000) {
        return;
    }
    void* copy = 0;
    if ((u32)data & 0x1F) {
        copy = fn_800182A8(4, aligned);
        if (!copy) {
            while (true) {
            }
        }
        memcpy(copy, data, aligned);
        data = copy;
    }
    if (!AMemManager::Store(data, gArenaA.mNext, aligned)) {
        while (true) {
        }
    }
    gArenaA.mEntries[gArenaA.mCount].mKey = key;
    gArenaA.mEntries[gArenaA.mCount].mAddr = gArenaA.mNext;
    gArenaA.mEntries[gArenaA.mCount].mSize = aligned;
    gArenaA.mCount++;
    gArenaA.mNext += aligned;
    if (copy) {
        fn_80018378(copy);
    }
}

void StoreArenaB(u32 key, void* data, u32 size) {
    for (u32 i = 0; i < gArenaB.mCount; i++) {
        if (key == gArenaB.mEntries[i].mKey) {
            return;
        }
    }
    if (gArenaB.mCount >= 192) {
        while (true) {
        }
    }
    u32 aligned = (size + 31) & ~31;
    if (gArenaB.mNext - 0xD14000 + aligned > 0x24C000) {
        return;
    }
    void* copy = 0;
    if ((u32)data & 0x1F) {
        copy = fn_800182A8(4, aligned);
        if (!copy) {
            while (true) {
            }
        }
        memcpy(copy, data, aligned);
        data = copy;
    }
    if (!AMemManager::Store(data, gArenaB.mNext, aligned)) {
        while (true) {
        }
    }
    gArenaB.mEntries[gArenaB.mCount].mKey = key;
    gArenaB.mEntries[gArenaB.mCount].mAddr = gArenaB.mNext;
    gArenaB.mEntries[gArenaB.mCount].mSize = aligned;
    gArenaB.mCount++;
    gArenaB.mNext += aligned;
    if (copy) {
        fn_80018378(copy);
    }
}

// A pack of models: a count, then count + 1 offsets. The first model goes
// into a key heap, the rest to ARAM.
void LoadModelPack(void* pack, u32 size, int mode) {
    u32 count = *(u32*)pack;
    u32* offsets = (u32*)pack + 1;
    for (u32 i = 0; i < count; i++) {
        u32 start = offsets[i];
        u32 length = offsets[i + 1] - start;
        u8* data = (u8*)pack + start;
        u32 key = (data[0] << 24) | (data[1] << 16) | (data[2] << 8) | data[3];
        if (i == 0) {
            SerLoaderLinear loader(data, length);
            LoadIntoHeap(key, &loader, mode);
        } else {
            switch (mode) {
            case 0:
                StoreArenaA(key, data, length);
                break;
            case 1:
                StoreArenaB(key, data, length);
                break;
            }
        }
    }
}

int AppearanceCCreature::GetWeaponKind() const {
    return gCreatureKindTable[mKind];
}

#ifdef MODULE_ALONE
// A creature kind's info, by kind (alone's figure menu).
extern "C" const CreatureKindInfo* fn_2_26F4C(int kind) {
    return &gCreatureKindInfo[gCreatureKindTable[kind]];
}
#endif

const CreatureKindInfo* AppearanceCCreature::KindInfo() const {
    return &gCreatureKindInfo[GetWeaponKind()];
}

// Reads a model pack file into the buffer and loads it.
void LoadModelPackFile(int a, int b, void* buffer) {
    LoadModelPack(buffer, fn_80023394(a, b), 0);
    fn_80018378(buffer);
}

u8 AppearanceCCreature::GetJoint(Vec3* out, int joint) const {
    if ((u8)joint >= 11) {
        while (true) {
        }
    }
    if (mMode == 2) {
        if ((u8)(joint - 4) > 2 && (u8)joint != 0) {
            while (true) {
            }
        }
        const JointOffset* offset;
        switch ((u8)joint) {
        case 5: {
            JointOffset head = {0, 0, {0.0f, 1.7f, 0.0f}};
            offset = &head;
            break;
        }
        case 4:
        case 6: {
            JointOffset hand = {0, 0, {0.0f, 0.8f, 0.0f}};
            offset = &hand;
            break;
        }
        default:
            while (true) {
            }
        case 0: {
            JointOffset root = {0, 0, {0.0f, 0.0f, 0.0f}};
            offset = &root;
            break;
        }
        }
        JointPosition(out, offset);
    } else if ((u8)joint < 10) {
        JointPosition(out, &KindInfo()->mJoints[(u8)joint]);
    } else {
        switch ((u8)joint) {
        case 10: {
            Mtx m;
            ((TFHSubstNodeTransform*)mSkeleton->Bone(5))->CalcWorldMatrix(m);
            out->x = m[0][3];
            out->y = m[1][3];
            out->z = m[2][3];
            break;
        }
        default:
            while (true) {
            }
        }
    }
    return 1;
}

void AppearanceCCreature::JointPosition(Vec3* out, const JointOffset* offset) const {
    TFHSubstNodeTransform* node;
    if (offset->mJoint == 0) {
        node = Root(mSkeleton);
    } else {
        u32 bone;
        switch (offset->mJoint) {
        case 1:
            bone = 2;
            break;
        case 2:
            bone = 3;
            break;
        case 3:
            bone = 4;
            break;
        case 4:
            bone = 6;
            break;
        case 5:
            bone = 5;
            break;
        }
        node = (TFHSubstNodeTransform*)mSkeleton->Bone(bone);
    }
    JointVec v = offset->mOffset;
    Mtx m;
    if (offset->mMode == 0) {
        node->CalcWorldMatrix(m);
        out->x = m[0][3];
        out->y = m[1][3];
        out->z = m[2][3];
        Root(mSkeleton)->CalcWorldMatrix(m);
        PSMTXMultVecSR(m, &v, &v);
        out->x += v.x;
        out->y += v.y;
        out->z += v.z;
    } else {
        node->CalcWorldMatrix(m);
        PSMTXMultVec(m, &v, out);
    }
}

f32 AppearanceCCreature::PoseOffset() const {
    ::PoseOffset offsets[29] = {
        {1, 6, -2.5f}, {2, 6, -2.5f}, {3, 6, -2.5f}, {4, 6, -2.5f}, {5, 6, -2.5f}, {6, 6, -2.5f},
        {7, 6, -2.5f}, {8, 6, -2.5f}, {9, 6, -2.5f}, {10, 6, -2.5f}, {11, 6, -2.5f}, {12, 6, -2.5f},
        {13, 6, -2.5f}, {16, 109, -3.0f}, {16, 108, -3.0f}, {16, 6, -2.5f}, {16, 107, -3.0f},
        {22, 107, -3.0f}, {148, 109, -3.0f}, {148, 107, -3.0f}, {160, 6, -2.5f}, {151, 107, -3.0f},
        {78, 8, 3.5f}, {185, 107, -3.5f}, {111, 6, -4.0f}, {168, 6, -2.5f}, {205, 109, -2.5f},
        {139, 109, -6.5f}, {139, 116, -3.0f},
    };
    if (mMode != 2) {
        int pose = (u8)mPose48;
        for (u32 i = 0; i < 29; i++) {
            if (offsets[i].mKind == GetWeaponKind() && offsets[i].mPose == pose) {
                return offsets[i].mOffset;
            }
        }
    }
    return 0.0f;
}

// Where the head is: from the kind's head offset raised by the model's
// height, or the head joint when there are no attached models.
u8 AppearanceCCreature::HeadPosition(Vec3* out) const {
    if (mMode != 2) {
        JointOffset offset = KindInfo()->mJoints[5];
        offset.mOffset.y += mHeight;
        JointPosition(out, &offset);
        return 1;
    }
    return GetJoint(out, 5);
}

f32 AppearanceCCreature::ScaledSize() const {
    TFHSubstNodeTransform* root = Root(mSkeleton);
    return root->mScale.x * KindInfo()->mSize;
}

f32 AppearanceCCreature::MassRatio() {
    if (mKind != 0) {
        return gModelInfo[mKind].mMass / gModelInfo[15].mMass;
    }
    return 1.0f;
}

void AppearanceCCreature::SetShadow(u8 on) {
    if (on) {
        if (!mBC34) {
            mBC34 = fn_80036FB8(0xF6, 0, 0, 4);
            if (mBC34) {
                fn_80037130((TFHModelSubstance*)mBC34);
            }
        }
    } else if (mBC34) {
        fn_800370C8((TFHModelSubstance*)mBC34);
        mBC34 = 0;
    }
}

void AppearanceCCreature::UpdateField() {
    int field = mOwner->mShownCondition.mSlots[0xC];
    if (field != 0x21 && mShadowOn) {
        if (mBC7E-- > 0) {
            return;
        }
        EffectPtr<EffectCCrField> effect;
        effect.Set(new (4) EffectCCrField(mOwner, field, 1, 0, 0));
        mBC7E = 120;
    } else {
        mBC7E = 120;
    }
}

void AppearanceCCreature::SetVisible(u8 on) {
    mSkeleton->mShown = on ? 1 : -1;
}

void ModelCache::Free(void* p) {
    if (p) {
        int i = IndexOf(p);
        if (i < 0) {
            while (true) {
            }
        }
        ReleaseIndex(i);
    }
}

int RefBlockPool::IndexOf(void* p) {
    return BlockPool::IndexOf(p);
}

int BlockPool::IndexOf(void* p) {
    if (!p) {
        return -1;
    }
    if (p < this) {
        while (true) {
        }
    }
    if (p > mBlocks[79]) {
        while (true) {
        }
    }
    u32 offset = (u8*)p - (u8*)this;
    if (offset % 0x7000 != 0) {
        while (true) {
        }
    }
    return (int)offset / 0x7000;
}

void ModelCache::ReleaseIndex(u32 i) {
    if (i >= 80) {
        while (true) {
        }
    }
    if (RefCount(i) == 1) {
        fn_80036DA8(mKeys[i]);
    }
    if (Release(i)) {
        mKeys[i] = 0xFFFFFFFF;
        mLocked.Set(i, 0);
    }
}

bool ModelCache::IsLocked(u32 key) {
    for (u32 i = 0; i < 80; i++) {
        if (mKeys[i] == key) {
            return mLocked.Get(i);
        }
    }
    return 0;
}

void* ModelCache::Load(u32 key, int arg) {
    for (u32 i = 0; i < 80; i++) {
        if (mKeys[i] == key) {
            return AddRef(i);
        }
    }
    void* block = Alloc();
    if (!block) {
        return 0;
    }
    int index = IndexOf(block);
    mKeys[index] = key;
    if (fn_80036B6C(key, arg, block, 0x7000, 4, 1) != block) {
        while (true) {
        }
    }
    mLocked.Set(index, 1);
    return block;
}

ModelCache::ModelCache() {
    mLocked.Clear();
    for (int i = 0; i < 80; i++) {
        mKeys[i] = 0xFFFFFFFF;
    }
}

void* RefBlockPool::Alloc() {
    void* block = BlockPool::Alloc();
    if (block) {
        if (mRefs[IndexOf(block)] != 0) {
            while (true) {
            }
        }
        mRefs[IndexOf(block)]++;
    }
    return block;
}

u32 RefBlockPool::RefCount(u32 i) {
    if (i >= 80) {
        while (true) {
        }
    }
    return mRefs[i];
}

void* RefBlockPool::AddRef(u32 i) {
    if (i >= 80) {
        while (true) {
        }
    }
    if (mRefs[i] == 0) {
        while (true) {
        }
    }
    mRefs[i]++;
    return Block(i);
}

u8 RefBlockPool::Release(u32 i) {
    if (i >= 80) {
        while (true) {
        }
    }
    if (mRefs[i] == 0) {
        while (true) {
        }
    }
    mRefs[i]--;
    if (mRefs[i] != 0) {
        return 0;
    }
    BlockPool::Free(Block(i));
    return 1;
}

void BlockPool::Free(void* p) {
    if (!p) {
        return;
    }
    if (p < this) {
        while (true) {
        }
    }
    if (p > mBlocks[79]) {
        while (true) {
        }
    }
    u32 offset = (u8*)p - (u8*)this;
    if (offset % 0x7000 != 0) {
        while (true) {
        }
    }
    u32 i = (int)offset / 0x7000;
    bool used = mUsed.Get(i);
    if (used == 0) {
        while (true) {
        }
    }
    mUsed.Set(i, 0);
}

void* BlockPool::Alloc() {
    for (u32 i = 0; i < 80; i++) {
        if (i >= 80) {
            while (true) {
            }
        }
        bool used = mUsed.Get(i);
        if (used == 0) {
            mUsed.Set(i, 1);
            return mBlocks[i];
        }
    }
    return 0;
}

RefBlockPool::RefBlockPool() {
    mUsed.Clear();
    for (int i = 0; i < 80; i++) {
        mRefs[i] = 0;
    }
}

void* RefBlockPool::Block(u32 i) {
    return BlockPool::Block(i);
}

void* BlockPool::Block(u32 i) {
    if (i >= 80) {
        while (true) {
        }
    }
    return mBlocks[i];
}

// --- The animation tables (after the functions, as in the original). ---

// Extra animations by creature kind (the arrays gAnimOverrides points to).
static const AnimOverride sOverrides4AF34[13] = {{0x65, 0x581, 0}, {0x64, 0x57C, 0}, {0x66, 0x57A, 0}, {0x67, 0x57B, 0}, {0x6A, 0x572, 1}, {0x6D, 0x578, 0}, {0x6B, 0x582, 0}, {0x6C, 0x575, 0}, {0x75, 0x739, 0}, {0x68, 0xDE4, 0}, {0x69, 0xDE5, 0}, {0x95, 0x384, 0}, {0x96, 0x385, 0}};
static const AnimOverride sOverrides4AFD0[8] = {{0x65, 0x531, 0}, {0x64, 0x52C, 0}, {0x66, 0x52A, 0}, {0x67, 0x52B, 0}, {0x6A, 0x523, 1}, {0x6B, 0x532, 0}, {0x6C, 0x526, 0}, {0x77, 0x535, 0}};
static const AnimOverride sOverrides4B030[7] = {{0x65, 0x569, 0}, {0x64, 0x564, 0}, {0x66, 0x562, 0}, {0x67, 0x563, 0}, {0x6A, 0x55B, 1}, {0x6B, 0x56A, 0}, {0x6C, 0x55E, 0}};
static const AnimOverride sOverrides4B084[3] = {{0x64, 0xB45, 0}, {0x66, 0xB44, 0}, {0x6D, 0xB43, 0}};
static const AnimOverride sOverrides4B0A8[1] = {{0x6B, 0xB35, 0}};
static const AnimOverride sOverrides4B0B4[2] = {{0x76, 0x1B7C, 0}, {0x9D, 0x229F, 0}};
static const AnimOverride sOverrides4B0CC[4] = {{0x64, 0x1B5F, 0}, {0x66, 0x1B5D, 0}, {0x67, 0x1B5E, 0}, {0x70, 0x1B5A, 0}};
static const AnimOverride sOverrides4B0FC[4] = {{0x65, 0x1B4B, 0}, {0x64, 0x1B48, 0}, {0x6D, 0x1B47, 0}, {0x6B, 0x1B4C, 0}};
static const AnimOverride sOverrides4B12C[5] = {{0x97, 0x2030, 0}, {0x98, 0x2031, 1}, {0x99, 0x2032, 1}, {0x9A, 0x2033, 1}, {0x9B, 0x2034, 0}};
static const AnimOverride sOverrides4B168[2] = {{0x65, 0xA58, 0}, {0x64, 0xA53, 0}};
static const AnimOverride sOverrides4B180[2] = {{0x65, 0xA4F, 0}, {0x64, 0xA4C, 0}};
static const AnimOverride sOverrides4B198[1] = {{0x9C, 0x12F3, 1}};
static const AnimOverride sOverrides4B1A4[1] = {{0x64, 0x20B, 0}};
static const AnimOverride sOverrides4B1B0[2] = {{0x7F, 0x166A, 1}, {0x83, 0xDC3, 0}};
static const AnimOverride sOverrides4B1C8[5] = {{0x65, 0x53E, 0}, {0x64, 0x53B, 0}, {0x66, 0x53A, 0}, {0x6D, 0x539, 0}, {0x68, 0xDD7, 0}};
static const AnimOverride sOverrides4B204[7] = {{0x65, 0xB14, 0}, {0x64, 0xB0F, 0}, {0x66, 0xB0E, 0}, {0x74, 0x17B5, 1}, {0x75, 0x17BB, 0}, {0x89, 0x1308, 0}, {0x68, 0x1307, 0}};
static const AnimOverride sOverrides4B258[5] = {{0x65, 0xB2D, 0}, {0x64, 0xB28, 0}, {0x66, 0xB27, 0}, {0x73, 0xB24, 0}, {0x68, 0x1312, 0}};
static const AnimOverride sOverrides4B294[2] = {{0x6D, 0xB65, 0}, {0x6B, 0xB68, 1}};
static const AnimOverride sOverrides4B2AC[20] = {{0x65, 0x1137, 0}, {0x64, 0x1132, 0}, {0x66, 0x1130, 0}, {0x67, 0x1131, 0}, {0x6D, 0x112E, 0}, {0x6B, 0x1138, 0}, {0x71, 0x1127, 1}, {0x78, 0x112B, 1}, {0x81, 0x7DB, 0}, {0x82, 0x7DC, 0}, {0x75, 0x7DD, 0}, {0x68, 0x150C, 0}, {0x69, 0x150D, 0}, {0x90, 0x150E, 0}, {0x91, 0x150F, 1}, {0x92, 0x1510, 0}, {0x93, 0x1509, 0}, {0x94, 0x150A, 0}, {0x6E, 0x150B, 0}, {0x6F, 0x1511, 1}};
static const AnimOverride sOverrides4B39C[20] = {{0x65, 0x111F, 0}, {0x64, 0x111A, 0}, {0x66, 0x1118, 0}, {0x67, 0x1119, 0}, {0x6D, 0x1116, 0}, {0x6B, 0x1120, 0}, {0x71, 0x1110, 1}, {0x78, 0x1113, 1}, {0x81, 0x1A47, 0}, {0x82, 0x7D9, 0}, {0x75, 0x7DA, 0}, {0x68, 0x1503, 0}, {0x69, 0x1504, 0}, {0x90, 0x1505, 0}, {0x91, 0x1506, 1}, {0x92, 0x1507, 0}, {0x93, 0x1500, 0}, {0x94, 0x1501, 0}, {0x6E, 0x1502, 0}, {0x6F, 0x1508, 1}};
static const AnimOverride sOverrides4B48C[1] = {{0x72, 0x1572, 0}};
static const AnimOverride sOverrides4B498[1] = {{0x6D, 0x1593, 0}};
static const AnimOverride sOverrides4B4A4[1] = {{0x6D, 0x1599, 0}};
static const AnimOverride sOverrides4B4B0[3] = {{0x6D, 0x1CD3, 0}, {0x74, 0x1CD2, 0}, {0x79, 0x1CD5, 1}};
static const AnimOverride sOverrides4B4D4[16] = {{0xAC, 0x420, 0}, {0xAE, 0x421, 0}, {0xAD, 0x422, 0}, {0xA8, 0x423, 0}, {0xA7, 0x424, 0}, {0xA1, 0x426, 1}, {0xA0, 0x427, 1}, {0xA2, 0x428, 0}, {0xA4, 0x429, 0}, {0xA3, 0x42A, 0}, {0xA6, 0x42B, 0}, {0xA5, 0x42C, 0}, {0xA9, 0x42D, 1}, {0xAB, 0x42E, 1}, {0xAA, 0x42F, 1}, {0x81, 0xDD4, 0}};
static const AnimOverride sOverrides4B594[1] = {{0x6B, 0xBBB, 0}};
static const AnimOverride sOverrides4B5A0[1] = {{0x7A, 0x17B8, 1}};
static const AnimOverride sOverrides4B5AC[3] = {{0x75, 0x7F6, 0}, {0x74, 0x7F5, 1}, {0x7B, 0x7F4, 1}};
static const AnimOverride sOverrides4B5D0[2] = {{0x9E, 0x2175, 0}, {0x9F, 0x2176, 1}};
static const AnimOverride sOverrides4B5E8[1] = {{0xAF, 0x21BB, 0}};
static const AnimOverride sOverrides4B5F4[1] = {{0x7C, 0x21D5, 1}};
static const AnimOverride sOverrides4B600[2] = {{0x7D, 0x227B, 0}, {0x84, 0x12F4, 0}};
static const AnimOverride sOverrides4B618[3] = {{0x7E, 0x226B, 1}, {0x80, 0x226C, 0}, {0x6D, 0x26A, 0}};
static const AnimOverride sOverrides4B63C[9] = {{0x6C, 0x12AE, 0}, {0x6D, 0x12AF, 0}, {0x66, 0xDDA, 0}, {0x8E, 0xDD8, 0}, {0x8F, 0xDD9, 0}, {0x8A, 0xDDD, 1}, {0x8B, 0x22DD, 0}, {0x8C, 0xDDB, 1}, {0x8D, 0xDDC, 0}};
static const AnimOverride sOverrides4B6A8[1] = {{0x6B, 0x22AD, 0}};
static const AnimOverride sOverrides4B6B4[1] = {{0x6B, 0x1702, 0}};
static const AnimOverride sOverrides4B6C0[1] = {{0x6C, 0xDD3, 0}};
static const AnimOverride sOverrides4B6CC[11] = {{0x6C, 0x1647, 0}, {0x6D, 0x1648, 0}, {0x66, 0x1649, 0}, {0x67, 0x164A, 0}, {0x64, 0x164B, 0}, {0x65, 0x164C, 0}, {0x88, 0xDE2, 0}, {0x6A, 0xDDF, 1}, {0x75, 0xDE3, 0}, {0x68, 0xDE0, 0}, {0x69, 0xDE1, 0}};
static const AnimOverride sOverrides4B750[2] = {{0x6C, 0x1671, 0}, {0x6D, 0x1672, 0}};
static const AnimOverride sOverrides4B768[7] = {{0x66, 0x130C, 0}, {0x8E, 0x1309, 0}, {0x8F, 0x130A, 0}, {0x8A, 0x1310, 1}, {0x8B, 0x130D, 0}, {0x8C, 0x130E, 1}, {0x8D, 0x130F, 0}};
static const AnimOverride sOverrides4B7BC[3] = {{0x85, 0x16AB, 0}, {0x86, 0x16AC, 0}, {0x87, 0x16AD, 0}};

// The standard animations of each model kind: a default, then 16 by
// animation number (-1: none).
const CreatureAnims gCreatureAnims[229] = {
    {0x199C, {0x19A5, 0x19AA, 0x199F, 0x199E, 0x19A1, 0x19A0, 0x19A4, -1, 0x19A2, 0x19A6, 0x19A7, 0x19A3, 0x199D, 0x19A8, -1, 0x19A9}},
    {0xA33, {0xA3C, 0xA42, 0xA36, 0xA35, 0xA38, 0xA37, 0xA3B, 0xA40, 0xA39, 0xA3D, 0xA3E, 0xA3A, 0xA34, 0xA3F, -1, 0xA41}},
    {0xA77, {0xA80, 0xA86, 0xA7A, 0xA79, 0xA7C, 0xA7B, 0xA7F, 0xA84, 0xA7D, 0xA81, 0xA82, 0xA7E, 0xA78, 0xA83, -1, 0xA85}},
    {0x1CE4, {0x1CED, 0x1CF3, 0x1CE7, 0x1CE6, 0x1CE9, 0x1CE8, 0x1CEC, 0x1CF1, 0x1CEA, 0x1CEE, 0x1CEF, 0x1CEB, 0x1CE5, 0x1CF0, -1, 0x1CF2}},
    {0xB4E, {0xB57, 0xB5D, 0xB51, 0xB50, 0xB53, 0xB52, 0xB56, 0xB5B, 0xB54, 0xB58, 0xB59, 0xB55, 0xB4F, 0xB5A, -1, 0xB5C}},
    {0x6BB, {0x6C4, 0x6CA, 0x6BE, 0x6BD, 0x6C0, 0x6BF, 0x6C3, 0x6C8, 0x6C1, 0x6C5, 0x6C6, 0x6C2, 0x6BC, 0x6C7, -1, 0x6C9}},
    {0x1B2B, {0x1B34, 0x1B3A, 0x1B2E, 0x1B2D, 0x1B30, 0x1B2F, 0x1B33, 0x1B38, 0x1B31, 0x1B35, 0x1B36, 0x1B32, 0x1B2C, 0x1B37, -1, 0x1B39}},
    {0x218, {0x221, 0x227, 0x21B, 0x21A, 0x21D, 0x21C, 0x220, 0x225, 0x21E, 0x222, 0x223, 0x21F, 0x219, 0x224, -1, 0x226}},
    {0xBC7, {0xBD0, 0xBD6, 0xBCA, 0xBC9, 0xBCC, 0xBCB, 0xBCF, 0xBD4, 0xBCD, 0xBD1, 0xBD2, 0xBCE, 0xBC8, 0xBD3, -1, 0xBD5}},
    {0x1577, {0x1580, 0x1586, 0x157A, 0x1579, 0x157C, 0x157B, 0x157F, 0x1584, 0x157D, 0x1581, 0x1582, 0x157E, 0x1578, 0x1583, -1, 0x1585}},
    {0x164, {0x16D, 0x173, 0x167, 0x166, 0x169, 0x168, 0x16C, 0x171, 0x16A, 0x16E, 0x16F, 0x16B, 0x165, 0x170, -1, 0x172}},
    {0x1B76, {0x1B80, 0x1B86, 0x1B79, 0x1B78, 0x1B7B, 0x1B7A, 0x1B7F, 0x1B84, 0x1B7D, 0x1B81, 0x1B82, 0x1B7E, 0x1B77, 0x1B83, -1, 0x1B85}},
    {0x247, {0x250, 0x256, 0x24A, 0x249, 0x24C, 0x24B, 0x24F, 0x254, 0x24D, 0x251, 0x252, 0x24E, 0x248, 0x253, -1, 0x255}},
    {0x44, {0x4D, 0x52, 0x47, 0x46, 0x49, 0x48, 0x4C, -1, 0x4A, 0x4E, 0x4F, 0x4B, 0x45, 0x50, -1, 0x51}},
    {0x1123, {0x1133, 0x113A, 0x1126, 0x1125, 0x112A, 0x1129, 0x112F, 0x1512, 0x112C, 0x1134, 0x1135, 0x112D, 0x1124, 0x1136, -1, 0x1139}},
    {0x110C, {0x111B, 0x1122, 0x110F, 0x110E, 0x1112, 0x1111, 0x1117, 0x13D7, 0x1114, 0x111C, 0x111D, 0x1115, 0x110D, 0x111E, -1, 0x1121}},
    {0x56E, {0x57D, 0x585, 0x571, 0x570, 0x574, 0x573, 0x579, 0x583, 0x576, 0x57E, 0x57F, 0x577, 0x56F, 0x580, -1, 0x584}},
    {0x1B53, {0x1B60, 0x1B66, 0x1B56, 0x1B55, 0x1B58, 0x1B57, 0x1B5C, 0x1B64, 0x1B59, 0x1B61, 0x1B62, 0x1B5B, 0x1B54, 0x1B63, -1, 0x1B65}},
    {0x1B8C, {0x1B8E, 0x1B90, 0x16FC, 0x16FB, 0x16FE, 0x16FD, 0x16FF, 0x1701, 0x1B8D, 0x1700, 0x1B8F, -1, -1, -1, -1, -1}},
    {0x145, {0x14E, 0x154, 0x148, 0x147, 0x14A, 0x149, 0x14D, 0x152, 0x14B, 0x14F, 0x150, 0x14C, 0x146, 0x151, -1, 0x153}},
    {0x1CBB, {0x1CC4, 0x1CCA, 0x1CBE, 0x1CBD, 0x1CC0, 0x1CBF, 0x1CC3, 0x1CC8, 0x1CC1, 0x1CC5, 0x1CC6, 0x1CC2, 0x1CBC, 0x1CC7, -1, 0x1CC9}},
    {0xA43, {0xA54, 0xA5B, 0xA46, 0xA45, 0xA48, 0xA47, 0xA52, 0xA59, 0xA49, 0xA55, 0xA56, 0xA51, 0xA44, 0xA57, -1, 0xA5A}},
    {0xBB7, {0xBB9, 0xBBC, 0x1692, 0x1691, 0x1694, 0x1693, 0x1695, -1, 0xBB8, 0x1696, 0xBBA, -1, -1, -1, -1, -1}},
    {0x1B21, {0x1B23, 0x1B25, 0x21E7, -1, 0x21E9, 0x21E8, 0x2180, -1, 0x1B22, 0x21EA, 0x1B24, -1, -1, -1, -1, -1}},
    {0x1B40, {0x1B42, 0x1B44, -1, -1, -1, -1, -1, -1, 0x1B41, -1, 0x1B43, -1, -1, -1, -1, -1}},
    {0xC0A, {0xC10, 0xC13, 0xC0B, -1, 0xC0D, 0xC0C, 0xC0F, 0xC12, 0xC0E, 0xC11, -1, -1, -1, -1, -1, -1}},
    {0x202, {0x20C, 0x212, 0x205, 0x204, 0x207, 0x206, 0x20A, 0x210, 0x208, 0x20D, 0x20E, 0x209, 0x203, 0x20F, -1, 0x211}},
    {0xA4A, {0xA4D, 0xA50, -1, -1, -1, -1, -1, -1, 0xA4B, -1, 0xA4E, -1, -1, -1, -1, -1}},
    {0x58, {0x5E, 0x60, 0x59, -1, 0x5B, 0x5A, 0x5D, -1, 0x5C, 0x5F, -1, -1, -1, -1, -1, -1}},
    {0x61, {0x67, 0x6A, 0x62, -1, 0x64, 0x63, 0x66, 0x69, 0x65, 0x68, -1, -1, -1, -1, -1, -1}},
    {0x6B, {0x71, 0x74, 0x6C, -1, 0x6E, 0x6D, 0x70, 0x73, 0x6F, 0x72, -1, -1, -1, -1, -1, -1}},
    {0x75, {0x7B, 0x7E, 0x76, -1, 0x78, 0x77, 0x7A, 0x7D, 0x79, 0x7C, -1, -1, -1, -1, -1, -1}},
    {0x7F, {0x85, 0x88, 0x80, -1, 0x82, 0x81, 0x84, 0x87, 0x83, 0x86, -1, -1, -1, -1, -1, -1}},
    {0x89, {0x8F, 0x92, 0x8A, -1, 0x8C, 0x8B, 0x8E, 0x91, 0x8D, 0x90, -1, -1, -1, -1, -1, -1}},
    {0x93, {0x99, 0x9C, 0x94, -1, 0x96, 0x95, 0x98, 0x9B, 0x97, 0x9A, -1, -1, -1, -1, -1, -1}},
    {0x441, {0x447, 0x44A, 0x442, -1, 0x444, 0x443, 0x446, 0x449, 0x445, 0x448, -1, -1, -1, -1, -1, -1}},
    {0x44B, {0x451, 0x454, 0x44C, -1, 0x44E, 0x44D, 0x450, 0x453, 0x44F, 0x452, -1, -1, -1, -1, -1, -1}},
    {0x455, {0x45B, 0x45E, 0x456, -1, 0x458, 0x457, 0x45A, 0x45D, 0x459, 0x45C, -1, -1, -1, -1, -1, -1}},
    {0x45F, {0x465, 0x468, 0x460, -1, 0x462, 0x461, 0x464, 0x467, 0x463, 0x466, -1, -1, -1, -1, -1, -1}},
    {0x469, {0x46F, 0x472, 0x46A, -1, 0x46C, 0x46B, 0x46E, 0x471, 0x46D, 0x470, -1, -1, -1, -1, -1, -1}},
    {0x473, {0x479, 0x47C, 0x474, -1, 0x476, 0x475, 0x478, 0x47B, 0x477, 0x47A, -1, -1, -1, -1, -1, -1}},
    {0xC14, {0xC1A, 0xC1D, 0xC15, -1, 0xC17, 0xC16, 0xC19, 0xC1C, 0xC18, 0xC1B, -1, -1, -1, -1, -1, -1}},
    {0xC1E, {0xC24, 0xC27, 0xC1F, -1, 0xC21, 0xC20, 0xC23, 0xC26, 0xC22, 0xC25, -1, -1, -1, -1, -1, -1}},
    {0xC28, {0xC2E, 0xC31, 0xC29, -1, 0xC2B, 0xC2A, 0xC2D, 0xC30, 0xC2C, 0xC2F, -1, -1, -1, -1, -1, -1}},
    {0xC32, {0xC38, 0xC3B, 0xC33, -1, 0xC35, 0xC34, 0xC37, 0xC3A, 0xC36, 0xC39, -1, -1, -1, -1, -1, -1}},
    {0xC3C, {0xC42, 0xC45, 0xC3D, -1, 0xC3F, 0xC3E, 0xC41, 0xC44, 0xC40, 0xC43, -1, -1, -1, -1, -1, -1}},
    {0x867, {0x86D, 0x870, 0x868, -1, 0x86A, 0x869, 0x86C, 0x86F, 0x86B, 0x86E, -1, -1, -1, -1, -1, -1}},
    {0x871, {0x877, 0x87A, 0x872, -1, 0x874, 0x873, 0x876, 0x879, 0x875, 0x878, -1, -1, -1, -1, -1, -1}},
    {0x87B, {0x881, 0x884, 0x87C, -1, 0x87E, 0x87D, 0x880, 0x883, 0x87F, 0x882, -1, -1, -1, -1, -1, -1}},
    {0x885, {0x88B, 0x88E, 0x886, -1, 0x888, 0x887, 0x88A, 0x88D, 0x889, 0x88C, -1, -1, -1, -1, -1, -1}},
    {0x141C, {0x1422, 0x1425, 0x141D, -1, 0x141F, 0x141E, 0x1421, 0x1424, 0x1420, 0x1423, -1, -1, -1, -1, -1, -1}},
    {0x1426, {0x142C, 0x142F, 0x1427, -1, 0x1429, 0x1428, 0x142B, 0x142E, 0x142A, 0x142D, -1, -1, -1, -1, -1, -1}},
    {0x1430, {0x1436, 0x1439, 0x1431, -1, 0x1433, 0x1432, 0x1435, 0x1438, 0x1434, 0x1437, -1, -1, -1, -1, -1, -1}},
    {0x143A, {0x1440, 0x1443, 0x143B, -1, 0x143D, 0x143C, 0x143F, 0x1442, 0x143E, 0x1441, -1, -1, -1, -1, -1, -1}},
    {0x1444, {0x144A, 0x144D, 0x1445, -1, 0x1447, 0x1446, 0x1449, 0x144C, 0x1448, 0x144B, -1, -1, -1, -1, -1, -1}},
    {0xB6A, {0xB70, 0xB73, 0xB6B, 0x1313, 0xB6D, 0xB6C, 0xB6F, 0xB72, 0xB6E, 0xB71, -1, -1, -1, -1, -1, -1}},
    {0xB74, {0xB7A, 0xB7D, 0xB75, 0x1340, 0xB77, 0xB76, 0xB79, 0xB7C, 0xB78, 0xB7B, -1, -1, -1, -1, -1, -1}},
    {0x835, {0x83B, 0x83E, 0x836, -1, 0x838, 0x837, 0x83A, 0x83D, 0x839, 0x83C, -1, -1, -1, -1, -1, -1}},
    {0x83F, {0x845, 0x848, 0x840, -1, 0x842, 0x841, 0x844, 0x847, 0x843, 0x846, -1, -1, -1, -1, -1, -1}},
    {0x849, {0x84F, 0x852, 0x84A, -1, 0x84C, 0x84B, 0x84E, 0x851, 0x84D, 0x850, -1, -1, -1, -1, -1, -1}},
    {0x853, {0x859, 0x85C, 0x854, -1, 0x856, 0x855, 0x858, 0x85B, 0x857, 0x85A, -1, -1, -1, -1, -1, -1}},
    {0x85D, {0x863, 0x866, 0x85E, -1, 0x860, 0x85F, 0x862, 0x865, 0x861, 0x864, -1, -1, -1, -1, -1, -1}},
    {7, {0xD, 0x10, 8, -1, 0xA, 9, 0xC, 0xF, 0xB, 0xE, -1, -1, -1, -1, -1, -1}},
    {0xAA2, {0xAA8, 0xAAB, 0xAA3, -1, 0xAA5, 0xAA4, 0xAA7, 0xAAA, 0xAA6, 0xAA9, -1, -1, -1, -1, -1, -1}},
    {0xAAC, {0xAB2, 0xAB5, 0xAAD, -1, 0xAAF, 0xAAE, 0xAB1, 0xAB4, 0xAB0, 0xAB3, -1, -1, -1, -1, -1, -1}},
    {0xAB6, {0xABC, 0xABF, 0xAB7, -1, 0xAB9, 0xAB8, 0xABB, 0xABE, 0xABA, 0xABD, -1, -1, -1, -1, -1, -1}},
    {0x1083, {0x1089, 0x108C, 0x1084, -1, 0x1086, 0x1085, 0x1088, 0x108B, 0x1087, 0x108A, -1, -1, -1, -1, -1, -1}},
    {0x108D, {0x1093, 0x1096, 0x108E, -1, 0x1090, 0x108F, 0x1092, 0x1095, 0x1091, 0x1094, -1, -1, -1, -1, -1, -1}},
    {0x1097, {0x109D, 0x10A0, 0x1098, -1, 0x109A, 0x1099, 0x109C, 0x109F, 0x109B, 0x109E, -1, -1, -1, -1, -1, -1}},
    {0x10A1, {0x10A7, 0x10AA, 0x10A2, -1, 0x10A4, 0x10A3, 0x10A6, 0x10A9, 0x10A5, 0x10A8, -1, -1, -1, -1, -1, -1}},
    {0x10AB, {0x10B1, 0x10B4, 0x10AC, -1, 0x10AE, 0x10AD, 0x10B0, 0x10B3, 0x10AF, 0x10B2, -1, -1, -1, -1, -1, -1}},
    {0xFF, {0x105, 0x108, 0x100, -1, 0x102, 0x101, 0x104, 0x107, 0x103, 0x106, -1, -1, -1, -1, -1, -1}},
    {0x109, {0x10F, 0x112, 0x10A, 0x6EA, 0x10C, 0x10B, 0x10E, 0x111, 0x10D, 0x110, -1, -1, -1, -1, -1, -1}},
    {0x113, {0x119, 0x11C, 0x114, 0x34C, 0x116, 0x115, 0x118, 0x11B, 0x117, 0x11A, -1, -1, -1, -1, -1, -1}},
    {0x11D, {0x123, 0x126, 0x11E, -1, 0x120, 0x11F, 0x122, 0x125, 0x121, 0x124, -1, -1, -1, -1, -1, -1}},
    {0x127, {0x12D, 0x130, 0x128, -1, 0x12A, 0x129, 0x12C, 0x12F, 0x12B, 0x12E, -1, -1, -1, -1, -1, -1}},
    {0x131, {0x137, 0x13A, 0x132, -1, 0x134, 0x133, 0x136, 0x139, 0x135, 0x138, -1, -1, -1, -1, -1, -1}},
    {0x1408, {0x140E, 0x1411, 0x1409, -1, 0x140B, 0x140A, 0x140D, 0x1410, 0x140C, 0x140F, -1, -1, -1, -1, -1, -1}},
    {0x1412, {0x1418, 0x141B, 0x1413, -1, 0x1415, 0x1414, 0x1417, 0x141A, 0x1416, 0x1419, -1, -1, -1, -1, -1, -1}},
    {0x179, {0x17F, 0x182, 0x17A, -1, 0x17C, 0x17B, 0x17E, 0x181, 0x17D, 0x180, -1, -1, -1, -1, -1, -1}},
    {0x183, {0x189, 0x18C, 0x184, -1, 0x186, 0x185, 0x188, 0x18B, 0x187, 0x18A, -1, -1, -1, -1, -1, -1}},
    {0x18D, {0x193, 0x196, 0x18E, -1, 0x190, 0x18F, 0x192, 0x195, 0x191, 0x194, -1, -1, -1, -1, -1, -1}},
    {0x197, {0x19D, 0x1A0, 0x198, -1, 0x19A, 0x199, 0x19C, 0x19F, 0x19B, 0x19E, -1, -1, -1, -1, -1, -1}},
    {0x1A1, {0x1A7, 0x1AA, 0x1A2, -1, 0x1A4, 0x1A3, 0x1A6, 0x1A9, 0x1A5, 0x1A8, -1, -1, -1, -1, -1, -1}},
    {0x1AB, {0x1B1, 0x1B4, 0x1AC, -1, 0x1AE, 0x1AD, 0x1B0, 0x1B3, 0x1AF, 0x1B2, -1, -1, -1, -1, -1, -1}},
    {0x1B5, {0x1BB, 0x1BE, 0x1B6, -1, 0x1B8, 0x1B7, 0x1BA, 0x1BD, 0x1B9, 0x1BC, -1, -1, -1, -1, -1, -1}},
    {0x1BF, {0x1C5, 0x1C8, 0x1C0, -1, 0x1C2, 0x1C1, 0x1C4, 0x1C7, 0x1C3, 0x1C6, -1, -1, -1, -1, -1, -1}},
    {0xBD8, {0xBDE, 0xBE1, 0xBD9, -1, 0xBDB, 0xBDA, 0xBDD, 0xBE0, 0xBDC, 0xBDF, -1, -1, -1, -1, -1, -1}},
    {0xBE2, {0xBE8, 0xBEB, 0xBE3, -1, 0xBE5, 0xBE4, 0xBE7, 0xBEA, 0xBE6, 0xBE9, -1, -1, -1, -1, -1, -1}},
    {0xBEC, {0xBF2, 0xBF5, 0xBED, -1, 0xBEF, 0xBEE, 0xBF1, 0xBF4, 0xBF0, 0xBF3, -1, -1, -1, -1, -1, -1}},
    {0xBF6, {0xBFC, 0xBFF, 0xBF7, -1, 0xBF9, 0xBF8, 0xBFB, 0xBFE, 0xBFA, 0xBFD, -1, -1, -1, -1, -1, -1}},
    {0xC00, {0xC06, 0xC09, 0xC01, -1, 0xC03, 0xC02, 0xC05, 0xC08, 0xC04, 0xC07, -1, -1, -1, -1, -1, -1}},
    {0x1863, {0x1869, 0x186B, 0x1864, -1, 0x1866, 0x1865, 0x1868, -1, 0x1867, 0x186A, -1, -1, -1, -1, -1, -1}},
    {0x186C, {0x1872, 0x1874, 0x186D, -1, 0x186F, 0x186E, 0x1871, -1, 0x1870, 0x1873, -1, -1, -1, -1, -1, -1}},
    {0x1875, {0x187B, 0x187D, 0x1876, -1, 0x1878, 0x1877, 0x187A, -1, 0x1879, 0x187C, -1, -1, -1, -1, -1, -1}},
    {0x187E, {0x1884, 0x1886, 0x187F, -1, 0x1881, 0x1880, 0x1883, -1, 0x1882, 0x1885, -1, -1, -1, -1, -1, -1}},
    {0x1887, {0x188D, 0x188F, 0x1888, -1, 0x188A, 0x1889, 0x188C, -1, 0x188B, 0x188E, -1, -1, -1, -1, -1, -1}},
    {0x1890, {0x1896, 0x1898, 0x1891, -1, 0x1893, 0x1892, 0x1895, -1, 0x1894, 0x1897, -1, -1, -1, -1, -1, -1}},
    {0x1899, {0x189F, 0x18A1, 0x189A, -1, 0x189C, 0x189B, 0x189E, -1, 0x189D, 0x18A0, -1, -1, -1, -1, -1, -1}},
    {0x18A2, {0x18A8, 0x18AA, 0x18A3, -1, 0x18A5, 0x18A4, 0x18A7, -1, 0x18A6, 0x18A9, -1, -1, -1, -1, -1, -1}},
    {0xA91, {0xA97, 0xA99, 0xA92, -1, 0xA94, 0xA93, 0xA96, 0x7CC, 0xA95, 0xA98, 0x21A5, -1, -1, -1, -1, -1}},
    {0x137E, {0x1384, 0x1386, 0x137F, -1, 0x1381, 0x1380, 0x1383, -1, 0x1382, 0x1385, -1, -1, -1, -1, -1, -1}},
    {0x1387, {0x138D, 0x138F, 0x1388, -1, 0x138A, 0x1389, 0x138C, -1, 0x138B, 0x138E, -1, -1, -1, -1, -1, -1}},
    {0x1390, {0x1396, 0x1398, 0x1391, -1, 0x1393, 0x1392, 0x1395, -1, 0x1394, 0x1397, -1, -1, -1, -1, -1, -1}},
    {0x1399, {0x139F, 0x13A1, 0x139A, -1, 0x139C, 0x139B, 0x139E, -1, 0x139D, 0x13A0, -1, -1, -1, -1, -1, -1}},
    {0x13A2, {0x13A8, 0x13AA, 0x13A3, -1, 0x13A5, 0x13A4, 0x13A7, -1, 0x13A6, 0x13A9, -1, -1, -1, -1, -1, -1}},
    {0x18AB, {0x18B1, 0x18B3, 0x18AC, -1, 0x18AE, 0x18AD, 0x18B0, -1, 0x18AF, 0x18B2, -1, -1, -1, -1, -1, -1}},
    {0x18B4, {0x18BA, 0x18BD, 0x18B5, -1, 0x18B7, 0x18B6, 0x18B9, 0x18BC, 0x18B8, 0x18BB, -1, -1, -1, -1, -1, -1}},
    {0x18BE, {0x18C4, 0x18C7, 0x18BF, 0x180B, 0x18C1, 0x18C0, 0x18C3, 0x18C6, 0x18C2, 0x18C5, -1, -1, -1, -1, -1, -1}},
    {0x18C8, {0x18CE, 0x18D1, 0x18C9, 0x1346, 0x18CB, 0x18CA, 0x18CD, 0x18D0, 0x18CC, 0x18CF, -1, -1, -1, -1, -1, -1}},
    {0x18D2, {0x18D8, 0x18DB, 0x18D3, 0x1347, 0x18D5, 0x18D4, 0x18D7, 0x18DA, 0x18D6, 0x18D9, -1, -1, -1, -1, -1, -1}},
    {0x18DC, {0x18E2, 0x18E5, 0x18DD, -1, 0x18DF, 0x18DE, 0x18E1, 0x18E4, 0x18E0, 0x18E3, -1, -1, -1, -1, -1, -1}},
    {0x183B, {0x1841, 0x1844, 0x183C, 0x180A, 0x183E, 0x183D, 0x1840, 0x1843, 0x183F, 0x1842, -1, -1, -1, -1, -1, -1}},
    {0x1822, {0x1825, -1, 0x1823, -1, 0x1824, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1}},
    {0x1826, {0x218B, 0x182D, 0x1827, 0x1807, -1, 0x1828, 0x182A, 0x182C, 0x1829, 0x182B, -1, -1, -1, -1, -1, -1}},
    {0x3ED, {0x3F3, 0x3F6, 0x3EE, -1, 0x3F0, 0x3EF, 0x3F2, 0x3F5, 0x3F1, 0x3F4, -1, -1, -1, -1, -1, -1}},
    {0x3F7, {0x3FD, 0x400, 0x3F8, -1, 0x3FA, 0x3F9, 0x3FC, 0x3FF, 0x3FB, 0x3FE, -1, -1, -1, -1, -1, -1}},
    {0x2084, {0x208A, 0x208C, 0x2085, -1, 0x2087, 0x2086, 0x2089, -1, 0x2088, 0x208B, -1, -1, -1, -1, -1, -1}},
    {0x208D, {0x2093, 0x2095, 0x208E, -1, 0x2090, 0x208F, 0x2092, -1, 0x2091, 0x2094, -1, -1, -1, -1, -1, -1}},
    {0x2096, {0x209C, 0x209E, 0x2097, -1, 0x2099, 0x2098, 0x209B, -1, 0x209A, 0x209D, -1, -1, -1, -1, -1, -1}},
    {0x209F, {0x20A5, 0x20A7, 0x20A0, -1, 0x20A2, 0x20A1, 0x20A4, -1, 0x20A3, 0x20A6, -1, -1, -1, -1, -1, -1}},
    {0x1845, {0x184B, 0x184E, 0x1846, -1, 0x1848, 0x1847, 0x184A, 0x184D, 0x1849, 0x184C, -1, -1, -1, -1, -1, -1}},
    {0x184F, {0x1855, 0x1858, 0x1850, -1, 0x1852, 0x1851, 0x1854, 0x1857, 0x1853, 0x1856, -1, -1, -1, -1, -1, -1}},
    {0x1859, {0x185F, 0x1862, 0x185A, -1, 0x185C, 0x185B, 0x185E, 0x1861, 0x185D, 0x1860, -1, -1, -1, -1, -1, -1}},
    {0xA87, {0xA8B, 0xA8D, 0xA88, -1, -1, 0xA89, 0xA8A, -1, -1, 0xA8C, -1, -1, -1, -1, -1, -1}},
    {0x1992, {0x1994, 0x1996, -1, -1, -1, -1, -1, -1, 0x1993, -1, 0x1995, -1, -1, -1, -1, -1}},
    {0x1997, {0x1999, 0x199B, -1, -1, -1, -1, -1, -1, 0x1998, -1, 0x199A, -1, -1, -1, -1, -1}},
    {0x19AB, {0x19AD, 0x19AF, -1, -1, -1, -1, -1, -1, 0x19AC, -1, 0x19AE, -1, -1, -1, -1, -1}},
    {0x198D, {0x198F, 0x1991, -1, -1, -1, -1, -1, -1, 0x198E, -1, 0x1990, -1, -1, -1, -1, -1}},
    {0xA29, {0xA2B, 0xA2D, -1, -1, -1, -1, -1, -1, 0xA2A, -1, 0xA2C, -1, -1, -1, -1, -1}},
    {0xA2E, {0xA30, 0xA32, -1, -1, -1, -1, -1, -1, 0xA2F, -1, 0xA31, -1, -1, -1, -1, -1}},
    {0xA24, {0xA26, 0xA28, -1, -1, -1, -1, -1, -1, 0xA25, -1, 0xA27, -1, -1, -1, -1, -1}},
    {0xA5E, {0xA60, 0xA62, -1, -1, -1, -1, -1, -1, 0xA5F, -1, 0xA61, -1, -1, -1, -1, -1}},
    {0xA63, {0xA65, 0xA67, -1, -1, -1, -1, -1, -1, 0xA64, -1, 0xA66, -1, -1, -1, -1, -1}},
    {0xA68, {0xA6A, 0xA6C, -1, -1, -1, -1, -1, -1, 0xA69, -1, 0xA6B, -1, -1, -1, -1, -1}},
    {0xA72, {0xA74, 0xA76, -1, -1, -1, -1, -1, -1, 0xA73, -1, 0xA75, -1, -1, -1, -1, -1}},
    {0xA6D, {0xA6F, 0xA71, -1, -1, -1, -1, -1, -1, 0xA6E, -1, 0xA70, -1, -1, -1, -1, -1}},
    {0x1CF4, {0x1CF6, 0x1CF8, -1, -1, -1, -1, -1, -1, 0x1CF5, -1, 0x1CF7, -1, -1, -1, -1, -1}},
    {0x1CCB, {0x1CCD, 0x1CCF, -1, -1, -1, -1, -1, -1, 0x1CCC, -1, 0x1CCE, -1, -1, -1, -1, -1}},
    {0x1CD0, {0x1CD4, 0x1CD7, -1, -1, -1, -1, -1, -1, 0x1CD1, -1, 0x1CD6, -1, -1, -1, -1, -1}},
    {0x1CD8, {0x1CDF, 0x1CE3, 0x1CDA, 0x1CD9, 0x210D, 0x1CDB, 0x1CDE, 0x1CE2, 0x1CDD, 0x1CE0, 0x1CE1, -1, -1, -1, -1, -1}},
    {0xB41, {0xB46, 0xB48, -1, -1, -1, -1, -1, -1, 0xB42, -1, 0xB47, -1, -1, -1, -1, -1}},
    {0xB49, {0xB4B, 0xB4D, -1, -1, -1, -1, -1, -1, 0xB4A, -1, 0xB4C, -1, -1, -1, -1, -1}},
    {0xB00, {0xB02, 0xB04, -1, -1, -1, -1, -1, -1, 0xB01, -1, 0xB03, -1, -1, -1, -1, -1}},
    {0xB05, {0xB10, 0xB17, 0xB08, 0xB07, 0xB0A, 0xB09, 0xB0D, 0xB15, 0xB0B, 0xB11, 0xB12, 0xB0C, 0xB06, 0xB13, -1, 0xB16}},
    {0xB18, {0xB1A, 0xB1C, -1, -1, -1, -1, -1, -1, 0xB19, -1, 0xB1B, -1, -1, -1, -1, -1}},
    {0xB1D, {0xB29, 0xB30, 0xB20, 0xB1F, 0xB22, 0xB21, 0xB26, 0xB2E, 0xB23, 0xB2A, 0xB2B, 0xB25, 0xB1E, 0xB2C, -1, 0xB2F}},
    {0x1938, {0x193D, 0x193E, 0x193A, 0x1939, -1, 0x193B, 0x193C, -1, 0x130B, 0x1311, -1, -1, -1, -1, -1, -1}},
    {0xB63, {0xB66, 0xB69, -1, -1, -1, -1, -1, -1, 0xB64, -1, 0xB67, -1, -1, -1, -1, -1}},
    {0xB37, {0xB39, 0xB3B, -1, -1, -1, -1, -1, -1, 0xB38, -1, 0xB3A, -1, -1, -1, -1, -1}},
    {0xAFB, {0xAFD, 0xAFF, -1, -1, -1, -1, -1, -1, 0xAFC, -1, 0xAFE, -1, -1, -1, -1, -1}},
    {0xB31, {0xB33, 0xB36, -1, -1, -1, -1, -1, -1, 0xB32, -1, 0xB34, -1, -1, -1, -1, -1}},
    {0xB3C, {0xB3E, 0xB40, -1, -1, -1, -1, -1, -1, 0xB3D, -1, 0xB3F, -1, -1, -1, -1, -1}},
    {0xB5E, {0xB60, 0xB62, -1, -1, -1, -1, -1, -1, 0xB5F, -1, 0xB61, -1, -1, -1, -1, -1}},
    {0x6B0, {0x6B2, 0x6B4, -1, -1, -1, -1, -1, -1, 0x6B1, -1, 0x6B3, -1, -1, -1, -1, -1}},
    {0x6B5, {0x6B7, 0x6B9, -1, -1, -1, -1, -1, -1, 0x6B6, -1, 0x6B8, -1, -1, -1, -1, -1}},
    {0x6CB, {0x6CD, 0x6CF, -1, -1, -1, -1, -1, -1, 0x6CC, -1, 0x6CE, -1, -1, -1, -1, -1}},
    {0x1B3B, {0x1B3D, 0x1B3F, -1, -1, -1, -1, -1, -1, 0x1B3C, -1, 0x1B3E, -1, -1, -1, -1, -1}},
    {0x1B26, {0x1B28, 0x1B2A, -1, -1, -1, -1, -1, -1, 0x1B27, -1, 0x1B29, -1, -1, -1, -1, -1}},
    {0x22E, {0x230, 0x232, -1, -1, -1, -1, -1, -1, 0x22F, -1, 0x231, -1, -1, -1, -1, -1}},
    {0x228, {0x22B, 0x22D, -1, -1, -1, -1, 0x22A, -1, 0x229, -1, 0x22C, -1, -1, -1, -1, -1}},
    {0x1F8, {0x1FA, 0x1FC, -1, -1, -1, -1, -1, -1, 0x1F9, -1, 0x1FB, -1, -1, -1, -1, -1}},
    {0x1FD, {0x1FF, 0x201, -1, -1, -1, -1, -1, -1, 0x1FE, -1, 0x200, -1, -1, -1, -1, -1}},
    {0x213, {0x215, 0x217, -1, -1, -1, -1, -1, 0x26B, 0x214, -1, 0x216, -1, -1, -1, -1, -1}},
    {0xBBD, {0xBBF, 0xBC1, -1, -1, -1, -1, -1, -1, 0xBBE, -1, 0xBC0, -1, -1, -1, -1, -1}},
    {0xBC2, {0xBC4, 0xBC6, -1, -1, -1, -1, -1, -1, 0xBC3, -1, 0xBC5, -1, -1, -1, -1, -1}},
    {0xBB2, {0xBB4, 0xBB6, -1, -1, -1, -1, -1, -1, 0xBB3, -1, 0xBB5, -1, -1, -1, -1, -1}},
    {0x1587, {0x1589, 0x158B, -1, -1, -1, -1, -1, -1, 0x1588, -1, 0x158A, -1, -1, -1, -1, -1}},
    {0x158C, {0x158E, 0x1590, -1, -1, -1, -1, 0x1732, -1, 0x158D, -1, 0x158F, -1, -1, -1, -1, -1}},
    {0x1597, {0x159A, 0x159C, 0x21A6, -1, -1, -1, -1, -1, 0x1598, -1, 0x159B, -1, -1, -1, -1, -1}},
    {0x1591, {0x1594, 0x1596, -1, -1, -1, -1, -1, -1, 0x1592, -1, 0x1595, -1, -1, -1, -1, -1}},
    {0x1571, {0x1574, 0x1576, -1, -1, -1, -1, -1, -1, 0x1573, -1, 0x1575, -1, -1, -1, -1, -1}},
    {0xA2, {0xA4, 0xA6, -1, -1, -1, -1, -1, -1, 0xA3, -1, 0xA5, -1, -1, -1, -1, -1}},
    {0x9D, {0x9F, 0xA1, 0xD98, -1, -1, 0xD99, -1, -1, 0x9E, -1, 0xA0, -1, -1, -1, -1, -1}},
    {0x15A, {0x15C, 0x15E, -1, -1, -1, -1, -1, -1, 0x15B, -1, 0x15D, -1, -1, -1, -1, -1}},
    {0x15F, {0x161, 0x163, -1, -1, -1, -1, 0x119A, -1, 0x160, -1, 0x162, -1, -1, -1, -1, -1}},
    {0x174, {0x176, 0x178, -1, -1, -1, -1, -1, -1, 0x175, -1, 0x177, -1, -1, -1, -1, -1}},
    {0x140, {0x142, 0x144, -1, -1, -1, -1, -1, -1, 0x141, -1, 0x143, -1, -1, -1, -1, -1}},
    {0x13B, {0x13D, 0x13F, -1, -1, -1, -1, -1, -1, 0x13C, -1, 0x13E, -1, -1, -1, -1, -1}},
    {0x155, {0x157, 0x159, -1, -1, -1, -1, -1, -1, 0x156, -1, 0x158, -1, -1, -1, -1, -1}},
    {0x161F, {0x1640, 0x1646, 0x1622, 0x1621, 0x1624, 0x1623, 0x163F, 0x1644, 0x1625, 0x1641, 0x1642, 0x1626, 0x1620, 0x1643, -1, 0x1645}},
    {0x1B67, {0x1B69, 0x1B6B, -1, -1, -1, -1, -1, -1, 0x1B68, -1, 0x1B6A, -1, -1, -1, -1, -1}},
    {0x1B87, {0x1B89, 0x1B8B, -1, -1, -1, -1, -1, -1, 0x1B88, -1, 0x1B8A, -1, -1, -1, -1, -1}},
    {0x1B4E, {0x1B50, 0x1B52, -1, -1, -1, -1, -1, -1, 0x1B4F, -1, 0x1B51, -1, -1, -1, -1, -1}},
    {0x1B45, {0x1B49, 0x1B4D, -1, -1, -1, -1, -1, -1, 0x1B46, -1, 0x1B4A, -1, -1, -1, -1, -1}},
    {0x1B91, {0x1B93, 0x1B95, -1, -1, -1, -1, -1, -1, 0x1B92, -1, 0x1B94, -1, -1, -1, -1, -1}},
    {0x1B6C, {0x1B6E, 0x1B70, -1, -1, -1, -1, -1, -1, 0x1B6D, -1, 0x1B6F, -1, -1, -1, -1, -1}},
    {0x1B71, {0x1B73, 0x1B75, -1, -1, -1, -1, -1, -1, 0x1B72, -1, 0x1B74, -1, -1, -1, -1, -1}},
    {0x238, {0x23A, 0x23C, -1, -1, -1, -1, -1, -1, 0x239, -1, 0x23B, -1, -1, -1, -1, -1}},
    {0x257, {0x259, 0x25B, -1, -1, -1, -1, -1, -1, 0x258, -1, 0x25A, -1, -1, -1, -1, -1}},
    {0x233, {0x235, 0x237, -1, -1, -1, -1, -1, -1, 0x234, -1, 0x236, -1, -1, -1, -1, -1}},
    {0x23D, {0x23F, 0x241, -1, -1, -1, -1, -1, -1, 0x23E, -1, 0x240, -1, -1, -1, -1, -1}},
    {0x242, {0x244, 0x246, -1, -1, -1, -1, -1, -1, 0x243, -1, 0x245, -1, -1, -1, -1, -1}},
    {0x29, {0x2B, 0x2D, -1, -1, -1, -1, -1, -1, 0x2A, -1, 0x2C, -1, -1, -1, -1, -1}},
    {0x2E, {0x35, 0x38, 0x30, 0x2F, 0x32, 0x31, 0x34, -1, 0x33, 0x36, 0x37, -1, -1, -1, -1, -1}},
    {0x53, {0x55, 0x57, -1, -1, -1, -1, -1, -1, 0x54, -1, 0x56, -1, -1, -1, -1, -1}},
    {0x39, {0x40, 0x43, 0x3B, 0x3A, 0x3D, 0x3C, 0x3F, -1, 0x3E, 0x41, 0x42, -1, -1, -1, -1, -1}},
    {0x51F, {0x52D, 0x536, 0x522, 0x521, 0x525, 0x524, 0x529, 0x533, 0x527, 0x52E, 0x52F, 0x528, 0x520, 0x530, -1, 0x534}},
    {0x557, {0x565, 0x56D, 0x55A, 0x559, 0x55D, 0x55C, 0x561, 0x56B, 0x55F, 0x566, 0x567, 0x560, 0x558, 0x568, -1, 0x56C}},
    {0x547, {0x550, 0x556, 0x54A, 0x549, 0x54C, 0x54B, 0x54F, 0x554, 0x54D, 0x551, 0x552, 0x54E, 0x548, 0x553, -1, 0x555}},
    {0x540, {0x545, 0x546, 0x542, 0x541, 0x166B, 0x543, 0x544, 0x166E, 0x166D, 0xDDE, -1, -1, -1, -1, -1, -1}},
    {0x537, {0x53C, 0x53F, -1, -1, -1, -1, -1, -1, 0x538, -1, 0x53D, -1, -1, -1, -1, -1}},
    {0x113B, {0x113C, 0x113D, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1}},
    {0x1102, {0x1104, 0x1106, -1, -1, -1, -1, -1, -1, 0x1103, -1, 0x1105, -1, -1, -1, -1, -1}},
    {0x1107, {0x1109, 0x110B, -1, -1, -1, -1, -1, -1, 0x1108, -1, 0x110A, -1, -1, -1, -1, -1}},
    {0x586, {0x588, 0x58A, -1, -1, -1, 0x166F, -1, -1, 0x587, -1, 0x589, 0xCE5, -1, -1, -1, -1}},
    {0x1072, {0x1073, 0x22B1, 0x12D1, -1, 0x22AC, 0x12D2, 0x22AF, -1, 0x22AE, 0x22B0, -1, -1, -1, -1, -1, -1}},
    {0x1080, {0x1082, -1, -1, -1, -1, -1, -1, -1, 0x1081, -1, -1, -1, -1, -1, -1, -1}},
    {0x14F5, {0x14F6, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1}},
    {0xF9, {0xFD, 0xFE, 0xFB, 0xFA, 0xFC, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1}},
    {5, {0xD93, 0xD94, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1}},
    {6, {0xD91, 0xD92, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1}},
    {2, {0xD86, 0xD87, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1}},
    {3, {0xD8B, 0xD8C, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1}},
    {0, {0x1071, 0x3A1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1}},
    {1, {0x3A2, 0xD83, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1}},
    {0x355, {0xD84, 0xD85, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1}},
    {0x41F, {0x425, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1}},
    {0x127C, {0xD8D, 0xD8E, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1}},
    {0x225C, {0x225D, 0xD89, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1}},
    {0x225A, {0x225B, 0xD88, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1}},
    {0x22BF, {0x22C0, 0x1070, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1}},
    {0xCD5, {0xCD6, 0x269, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1}},
    {0x1237, {0x731, -1, -1, 0x37A, -1, -1, -1, -1, 0x1238, 0x37B, 0x732, -1, -1, -1, -1, -1}},
    {0x6E9, {0x2177, 0xD8A, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1}},
    {0x2178, {0xD8F, 0xD90, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1}},
    {0xD95, {0xD96, 0xD97, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1}},
    {0x1955, {0x1956, 0x1957, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1}},
    {0x1954, {0x1958, 0x1959, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1}},
};

// Whether each standard animation loops.
s8 gAnimLoops[16] = {1, 1, 1, 0, 1, 1, 1, 0, 1, 0, 1, 1, 1, 1, 1, 1};

AnimOverrides gAnimOverrides[] = {
    {0x10, sOverrides4AF34, 0xD},
    {0xC5, sOverrides4AFD0, 8},
    {0xC6, sOverrides4B030, 7},
    {0x8D, sOverrides4B084, 3},
    {0x97, sOverrides4B0A8, 1},
    {0xB, sOverrides4B0B4, 2},
    {0x11, sOverrides4B0CC, 4},
    {0xB8, sOverrides4B0FC, 4},
    {0x15, sOverrides4B168, 2},
    {0x1B, sOverrides4B180, 2},
    {0x1A, sOverrides4B1A4, 1},
    {0xC9, sOverrides4B1C8, 5},
    {0x90, sOverrides4B204, 7},
    {0x92, sOverrides4B258, 5},
    {0x94, sOverrides4B294, 2},
    {0xE, sOverrides4B2AC, 0x14},
    {0xF, sOverrides4B39C, 0x14},
    {0xAB, sOverrides4B48C, 1},
    {0xAA, sOverrides4B498, 1},
    {0xA9, sOverrides4B4A4, 1},
    {0x8B, sOverrides4B4B0, 3},
    {0xD9, sOverrides4B4D4, 0x10},
    {0x16, sOverrides4B594, 1},
    {0x19, sOverrides4B5A0, 1},
    {0x70, sOverrides4B5AC, 3},
    {0x72, sOverrides4B5D0, 2},
    {0xD1, sOverrides4B5E8, 1},
    {0x6E, sOverrides4B5F4, 1},
    {0x64, sOverrides4B600, 2},
    {0x13, sOverrides4B618, 3},
    {0xC8, sOverrides4B63C, 9},
    {0xB6, sOverrides4B6A8, 1},
    {0x73, sOverrides4B6C0, 1},
    {0xC7, sOverrides4B6CC, 0xB},
    {0xCD, sOverrides4B750, 2},
    {0xA0, sOverrides4B1B0, 2},
    {0xB9, sOverrides4B6B4, 1},
    {0x93, sOverrides4B768, 7},
    {0x4E, sOverrides4B7BC, 3},
    {0x12, sOverrides4B12C, 5},
    {1, sOverrides4B198, 1},
    {0xFF, 0, 0},
};

// Defined here, after their uses.
ArenaA gArenaA;
ArenaB gArenaB;
KeyHeap<0x1A4000, 22>* gModelHeapA;
KeyHeap<0x13B000, 14>* gModelHeapB;
ModelCache* gModelCache;
void* gModelScratch;
