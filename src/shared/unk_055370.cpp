// Picking a technique's targets (client and alone): the targets its filter
// allows, aimed with the stick or stepped through, marked with spinning
// models round the player. The state is a block of the player's data.
// Placeholder names.
// NONMATCHING: draft.
// - fn_3_553C4, fn_3_574C4: the original indexes the flags as
//   (gTechniqueClass + 4) + idx*8 (addi 4 + lhzx; also Creature fn_3_84C70).
//   MWCC does that when the index is in two variables: in fn_3_574C4, masking
//   gTechniqueClass[technique] and gTechniqueClass[t->mTechnique] separately
//   (technique a local copy) gives all but the last test (85.9 -> 93.5). Not
//   used: no reason for the copy is known, and it does nothing in fn_3_553C4.
//   No change: an array, sub-struct or wrapped table, flag or technique
//   classes, helpers taking the number by value or reference.
// - fn_3_574C4's end: "int mode = 1; if (area == 0x1000) mode = 2;" gives the
//   original's li/bnelr/li; ternaries and early returns fold to a compare.
// - fn_3_56BF0: each table copies one white key through the stack. A helper
//   returning the key by value gives 100% when only the first entry uses it
//   (all three: 90.8, a bigger frame). Not used: nothing explains the mix.
// - fn_3_55E64: n and the marked loops' offset swap r29/r31, and the angle
//   helper's local is one slot low. Passing the dim colour by value to an
//   inline (to move that slot) is worse (98.6).
// - The function order (and so the float offsets) depends on what each one
//   uses first: MWCC emits a function late when it is the first to need an
//   implicit copy. Without AreaKind, fn_3_55E64 comes out after fn_3_568D0.
#ifdef MODULE_ALONE
#define lbl_3_rodata_26EF4 lbl_2_rodata_3AA0C // link-all: the alone name (tools/linkall/map_nowhere.py)
#endif
#include "game/CCreature.h"
#include "game/StateCC.h"
#include "game/StateCCP.h"
#include "game/MaxPlayers.h"
#include "game/TargetFilter.h"
#include "game/Camera.h"
#include "game/Angle.h"
#include "game/main/Pad.h"
#include "game/common.h"
#ifdef MODULE_ALONE
#include "alone/unk_055370.h"
#endif

// Unreferenced in this unit; kept as in the original (see HostRodata.h).
static const u32 sRodataMask[2] = {0xEBEBEBE6, 0x10101010};
static const u32 sRodataHead[2] = {0, 0};
static const u32 sRodataHead6[2] = {6, 0};

#define PF(p, T, off) (*(T*)((u8*)(p) + (off)))

struct TFHSubstNodeTransform;
struct PlayerData;

extern "C" {
double asin(double x);
double sin(double x);
double cos(double x);
double pow(double x, double y);
ModelSkeleton* fn_80036FB8(u32 id, void* buffer, int size, int align); // loads a model (main.dol)
int fn_80037130(ModelSkeleton* model);
void fn_800370C8(ModelSkeleton* model);                         // frees a model
void* fn_80037250(int id, void* buffer, int size, int align);   // loads an animation
void fn_800373BC(void* anim);
void fn_80037360(void* anim);                                   // frees an animation
void fn_800322AC(void* anim, ModelSkeleton* model);
void fn_8003A888(ModelSkeleton* model, int mode);
void fn_8003A8D0(ModelSkeleton* model, const Color& color);
void* fn_8001983C(void* table, u16 id); // the object with an ID (main.dol)
f32 fn_800227C8(s8 x, s8 y);            // the stick's angle (main.dol)
f32 fn_80022840(s8 x, s8 y);            // how far the stick is pushed (main.dol)
void fn_800088D0(Vec2* pos, const f32* angle, f32 distance);
Vec3* fn_80008E84(Vec3* out, const Vec2* pos);
int fn_3_84D7C(int technique);                     // its target filter
ModelSkeleton* fn_3_37C64(PlayerData* data);       // the HUD's aim model
void fn_3_37D34(PlayerData* data);
extern u8 gObjectTable[];
extern const u32 lbl_3_rodata_367D4;               // a float text colour
extern const char* const lbl_3_rodata_26EF4;       // "no target"
}
f32 CreatureDistance(CCreature* a, CCreature* b);
void AngleBetween(f32* angle, CCreature* from, CCreature* to);
f32 NormalizeAngle(f32 angle);
u8 CanControlCamera(CCreature* creature);
// Angle::Distance (main.dol; not declared in Angle.h).
extern "C" f32 Distance__5AngleCFRC5Angle(const Angle* a, const Angle* b);
static inline f32 AngleDistance(const Angle& a, const Angle& b) {
    return Distance__5AngleCFRC5Angle(&a, &b);
}

// A node's position (plain data, copied whole).
struct NodeVec {
    f32 x, y, z;
};

struct TFHSubstNodeTransform {
    u8 unk0[0x20];
    NodeVec mPos;
    Vec3 mRot;
    Vec3 mScale;
    u8 unk44[0x110 - 0x44];
    u8 mVisible;
};

static inline TFHSubstNodeTransform* Root(ModelSkeleton* model) {
    return model->mBones ? (TFHSubstNodeTransform*)model->mBones[0] : 0;
}

struct ObjectRange {
    ObjectRange(Camera* area);
    // Written out: an implicit copy makes MWCC emit fn_3_55784 late.
    ObjectRange(const ObjectRange& o) : mBegin(o.mBegin), mEnd(o.mEnd), mCur(o.mCur) {}
    void Next();

    CCreature** mBegin;
    CCreature** mEnd;
    CCreature** mCur;
};

// The creatures a filter gives.
struct TargetList {
    CCreature* mItems[TargetFilter::kMax];
};

// Walks a list's creatures, skipping empty entries.
struct TargetIter {
    TargetIter() {}
    // Written out: an implicit one makes MWCC emit fn_3_56CD8 late.
    TargetIter& operator=(const TargetIter& o) {
        mBegin = o.mBegin;
        mCur = o.mCur;
        return *this;
    }
    TargetIter(TargetList& list) : mBegin(list.mItems), mCur(list.mItems) {
        if (!*mCur) {
            Next();
        }
    }
    void Next() {
        do {
            mCur++;
            if (*mCur) {
                break;
            }
        } while (mCur < mBegin + TargetFilter::kMax);
    }
    bool IsDone() const { return mCur >= mBegin + TargetFilter::kMax; }
    CCreature* Get() const { return *mCur; }

    CCreature** mBegin;
    CCreature** mCur;
};

static inline u16 CountTargets(const TargetList& list) {
    u16 n = 0;
    for (int i = 0; i < TargetFilter::kMax; i++) {
        if (list.mItems[i]) {
            n++;
        }
    }
    return n;
}

static inline bool Contains(const TargetList& list, CCreature* c) {
    for (int i = 0; i < TargetFilter::kMax; i++) {
        if (list.mItems[i] == c) {
            return 1;
        }
    }
    return 0;
}

// The target picker (a block of the player's data).
struct TechniqueTargeting {
    /* 0x0000 */ u8 mMarkerBuffers[40][0x400];
    /* 0xA000 */ u8 mCursorBuffer[0x400];
    /* 0xA400 */ u8 mCursorAnimBuffer[0x400];
    /* 0xA800 */ CCreature* mTarget;
    /* 0xA804 */ u16 mMarked[MAX_PLAYERS + 1]; // 0xFFFF-terminated
    /* 0xA84C */ TargetFilter* mFilter;
    /* 0xA850 */ CCreature* mActor;
    /* 0xA854 */ ModelSkeleton* mAimModel;
    /* 0xA858 */ ModelSkeleton* mCursor;
    /* 0xA85C */ void* mCursorAnim;
    /* 0xA860 */ ModelSkeleton* mMarkers[40];
    /* 0xA900 */ int mTechnique;
    /* 0xA904 */ Angle mCurAim;  // eased toward the aim
    /* 0xA908 */ f32 mCurDist;   // eased toward the target's distance
    /* 0xA90C */ f32 mSpin;
    /* 0xA910 */ f32 mRingRadius;
    /* 0xA914 */ Angle mAim;
    /* 0xA918 */ Vec2 mFrom;
    /* 0xA920 */ u16 mFocus;
    /* 0xA922 */ s16 mBlink;
};

extern "C" {
void fn_3_55E64(TechniqueTargeting* t, TargetList* list, u8 update);
void fn_3_568D0(TechniqueTargeting* t);
Color fn_3_56BF0(TechniqueTargeting* t);
void fn_3_56CD8(TechniqueTargeting* t, TargetList* list, PlayerPad* pad);
void fn_3_572E8(TechniqueTargeting* t, TargetList* list);
int fn_3_574C4(TechniqueTargeting* t);
void fn_3_57558(TechniqueTargeting* t);
void fn_3_575A4(TechniqueTargeting* t);
}

extern "C" void fn_3_55370(TechniqueTargeting* t) {
    t->mTarget = 0;
    t->mFilter = 0;
    t->mActor = 0;
    t->mAimModel = 0;
    t->mCursor = 0;
    t->mCursorAnim = 0;
    t->mTechnique = -1;
    t->mFocus = 0xFFFF;
    for (int i = 0; i < MAX_PLAYERS; i++) {
        t->mMarked[i] = 0xFFFF;
    }
}

static inline void SetScale(TFHSubstNodeTransform* n, f32 x, f32 y, f32 z) {
    n->mScale.x = x;
    n->mScale.y = y;
    n->mScale.z = z;
}

static inline PlayerData* DataOf(CCreature* c) {
    return ((CControllablePlayer*)c)->GetData();
}

// Starts picking targets for a technique: its filter, the first targets
// and the marker models.
extern "C" void fn_3_553C4(TechniqueTargeting* t, CCreature* actor, const int* technique) {
    t->mTechnique = *technique;
    t->mActor = actor;
    t->mFilter = TargetFilter::Create(fn_3_84D7C(t->mTechnique), t->mActor, 4);
    if (!t->mFilter) {
        while (true) {
        }
    }
    t->mTarget = 0;
    t->mFocus = 0xFFFF;
    t->mAim.value = PF(t->mActor, f32, 0x434);
    TargetList all;
    TargetFilter::Clear(all.mItems);
    TargetList found;
    TargetFilter::Clear(found.mItems);
    t->mFilter->Collect(all.mItems, 0);
    t->mFilter->FromList(found.mItems, all.mItems);
    for (int i = 0; i < MAX_PLAYERS; i++) {
        t->mMarked[i] = 0xFFFF;
    }
    if (fn_3_574C4(t)) {
        fn_3_572E8(t, &found);
    }
    t->mAimModel = fn_3_37C64(DataOf(t->mActor));
    TFHSubstNodeTransform* aim = Root(t->mAimModel);
    SetScale(aim, 3.0f, 3.0f, 3.0f);
    Root(t->mAimModel)->mVisible = 0;
    fn_3_55E64(t, &found, 0);
    t->mSpin = 0.0f;
    t->mRingRadius = 0.0f;
    t->mBlink = 0;
    Color color;
    *(u32*)&color = *(const u32*)&fn_3_56BF0(t); // a word copy, as the original
    for (u32 i = 0; i < 40; i++) {
        ModelSkeleton* m = fn_80036FB8(0x69C, t->mMarkerBuffers[i], 0x400, 4);
        if (!m) {
            while (true) {
            }
        }
        fn_80037130(m);
        t->mMarkers[i] = m;
        Root(m)->mVisible = 0;
        fn_8003A888(m, 1);
        fn_8003A8D0(m, color);
    }
    t->mCursor = fn_80036FB8(0x69C, t->mCursorBuffer, 0x400, 4);
    t->mCursorAnim = fn_80037250(0x69D, t->mCursorAnimBuffer, 0x400, 4);
    if (!t->mCursor) {
        while (true) {
        }
    }
    if (!t->mCursorAnim) {
        while (true) {
        }
    }
    fn_80037130(t->mCursor);
    fn_800373BC(t->mCursorAnim);
    Root(t->mCursor)->mVisible = 0;
    fn_800322AC(t->mCursorAnim, t->mCursor);
    (*(u8**)((u8*)t->mCursorAnim + 4))[0x18] = 1;
    fn_3_57558(t);
    DataOf(t->mActor)->mHud.mEnabled = 0;
    if (CanControlCamera(t->mActor)) {
        u16 kind = gTechniqueClass[t->mTechnique].mFlags & 0x3000;
        if (kind == 0x3000 || kind == 0x2000) {
            gCamera.mFollow.ResetDistance();
        }
    }
}

// Ends picking: frees the models and lets the targets go.
extern "C" void fn_3_55784(TechniqueTargeting* t) {
    fn_3_575A4(t);
    fn_3_37D34(DataOf(t->mActor));
    if (t->mCursorAnim) {
        fn_80037360(t->mCursorAnim);
        t->mCursorAnim = 0;
    }
    if (t->mCursor) {
        fn_800370C8(t->mCursor);
        t->mCursor = 0;
    }
    for (u32 i = 0; i < 40; i++) {
        if (t->mMarkers[i]) {
            fn_800370C8(t->mMarkers[i]);
            t->mMarkers[i] = 0;
        }
    }
    if (t->mActor->mType == 0x4011) {
        for (ObjectRange r = ObjectRange(&gCamera); r.mCur < r.mEnd; r.Next()) {
            ((Appearance*)PF(*r.mCur, void*, 0x300))->SetColor(0, &COLOR_WHITE);
        }
    }
    CCreature* focus = (CCreature*)fn_8001983C(gObjectTable, t->mFocus);
    if (focus && PF(focus, u8, 0x36B)) {
        PF(focus, u8, 0x36B)--;
    }
    t->mFocus = 0xFFFF;
    for (int i = 0; t->mMarked[i] != 0xFFFF; i++) {
        CCreature* c = (CCreature*)fn_8001983C(gObjectTable, t->mMarked[i]);
        if (c && PF(c, u8, 0x36B)) {
            PF(c, u8, 0x36B)--;
        }
        t->mMarked[i] = 0xFFFF;
    }
    if (t->mFilter) {
        ::operator delete(t->mFilter);
        t->mFilter = 0;
    }
    t->mTarget = 0;
    DataOf(t->mActor)->mHud.mEnabled = 1;
}


// A frame of picking: 0 picked, 1 cancelled, 2 still picking.
extern "C" int fn_3_5599C(TechniqueTargeting* t, PlayerPad* pad) {
    TargetList all;
    TargetFilter::Clear(all.mItems);
    TargetList found;
    TargetFilter::Clear(found.mItems);
    t->mFilter->Collect(all.mItems, 0);
    t->mFilter->FromList(found.mItems, all.mItems);
    if (((u8*)t->mActor->GetStatus())[4] == 6 && t->mFilter->Unk08()) {
        TargetList near;
        TargetFilter::Clear(near.mItems);
        t->mFilter->FromListInRange(near.mItems, found.mItems, 8.0f);
        found = near;
    }
    if (!Contains(found, t->mTarget)) {
        t->mTarget = 0;
    }
    switch (fn_3_574C4(t)) {
    case 1:
        fn_3_56CD8(t, &found, pad);
        break;
    case 2: {
        f32 angle = NormalizeAngle(fn_80022DE0(pad) ? fn_800227C8(lbl_8030A138[pad->mPort].mStickX,
                                                                  ((s8*)&lbl_8030A138[pad->mPort])[3])
                                                    : 0.0f);
        f32 push = fn_80022DE0(pad) ? fn_80022840(lbl_8030A138[pad->mPort].mStickX,
                                                  ((s8*)&lbl_8030A138[pad->mPort])[3])
                                    : 0.0f;
        if (push >= 50.0f) {
            t->mAim.value = angle;
        } else if (t->mTarget) {
            f32 a;
            AngleBetween(&a, t->mActor, t->mTarget);
            t->mAim.value = a;
        }
        fn_3_572E8(t, &found);
        break;
    }
    }
    fn_3_55E64(t, &found, 1);
    fn_3_568D0(t);
    if (PadConfirmHeld(pad)) {
        if (t->mTarget || (gTechniqueClass[t->mTechnique].mFlags & 3u) != 1) {
            return 0;
        }
        FloatText* ft = &t->mActor->mFloatText;
        ft->ShowColored(lbl_3_rodata_26EF4, lbl_3_rodata_367D4);
    } else if (PadCancelHeld(pad)) {
        return 1;
    }
    return 2;
}

extern "C" {
f32 PSVECMag(const Vec3* v);
u8 fn_3_22F28(CCreature* c); // hidden from the local player (CCreature.cpp)
extern f32 lbl_3_data_11968; // the aim's easing threshold
extern f32 lbl_3_data_1196C; // the cursor's easing threshold
}
extern "C" f32 Direction__5AngleCFRC5Angle(const Angle* a, const Angle* b);

static inline f32 WrapRad(f32 a) {
    while (a < 0.0f) {
        a += 6.2831855f;
    }
    while (a > 6.2831855f) {
        a -= 6.2831855f;
    }
    return a;
}

static inline void SetRot(TFHSubstNodeTransform* n, f32 x, f32 y, f32 z) {
    n->mRot.x = x;
    n->mRot.y = y;
    n->mRot.z = z;
    n->mRot.x = WrapRad(n->mRot.x);
    n->mRot.y = WrapRad(n->mRot.y);
    n->mRot.z = WrapRad(n->mRot.z);
}

static inline f32 NodeDistance(const NodeVec& a, const Vec3& b) {
    Vec3 d;
    d.x = a.x - b.x;
    d.y = a.y - b.y;
    d.z = a.z - b.z;
    return PSVECMag(&d);
}

// Whether anything is marked.
extern "C" u8 fn_3_55D5C(TechniqueTargeting* t) {
    if (t->mFocus != 0xFFFF) {
        return 1;
    }
    for (int i = 0; i < MAX_PLAYERS; i++) {
        if (t->mMarked[i] != 0xFFFF) {
            return 1;
        }
    }
    return 0;
}

// Whether a creature is within the aim (or too near to miss).
extern "C" bool fn_3_55DAC(TechniqueTargeting* t, CCreature* c, const Angle* aim) {
    f32 radius = c->mRadius;
    f32 d = CreatureDistance(t->mActor, c);
    if (0.0f == d || radius > d) {
        return 1;
    }
    f32 half = asin(radius / d);
    Angle a;
    AngleBetween(&a.value, t->mActor, c);
    return !(AngleDistance(*aim, a) > half);
}

static inline f32 AngleTo(CCreature* from, CCreature* to) {
    f32 a;
    AngleBetween(&a, from, to);
    return a;
}

// The iterator's creature, as a const value.
static inline CCreature* const TargetAt(const TargetIter& it) {
    return it.Get();
}

static inline f32 SinF(f32 x) {
    return sin(x);
}
static inline f32 CosF(f32 x) {
    return cos(x);
}

// Marks the targets: for a self technique each listed creature (keeping
// their marked counts), otherwise the target under the aim model, which
// eases there; the local player sees what it cannot target dimmed.
extern "C" void fn_3_55E64(TechniqueTargeting* t, TargetList* list, u8 ease) {
    static const u32 sOnTarget = 0xFF8080FF;
    static const u32 sOffTarget = 0x808080FF;
    static const u32 sDim = 0xA0A0FFFF;
    int mode = fn_3_574C4(t);
    if (mode == 0) {
        Root(t->mAimModel)->mVisible = 0;
        TargetList all;
        TargetFilter::Clear(all.mItems);
        TargetList found;
        TargetFilter::Clear(found.mItems);
        t->mFilter->Collect(all.mItems, 0);
        t->mFilter->FromList(found.mItems, all.mItems);
        u16 ids[MAX_PLAYERS + 2]; // the players listed (size from the stack frame)
        int n = 0;
        for (TargetIter it(*list); !it.IsDone(); it.Next()) {
            CCreature* c = TargetAt(it);
            if (c->mType & 0x10) {
                ids[n++] = c->mBeamNode;
            }
        }
        for (int i = 0; t->mMarked[i] != 0xFFFF; i++) {
            int k;
            for (k = 0; k < n; k++) {
                if (t->mMarked[i] == ids[k]) {
                    break;
                }
            }
            if (k == n) {
                CCreature* c = (CCreature*)fn_8001983C(gObjectTable, t->mMarked[i]);
                if (c && PF(c, u8, 0x36B)) {
                    PF(c, u8, 0x36B)--;
                }
            }
        }
        for (int k = 0; k < n; k++) {
            int i;
            for (i = 0; t->mMarked[i] != 0xFFFF; i++) {
                if (t->mMarked[i] == ids[k]) {
                    break;
                }
            }
            if (t->mMarked[i] == 0xFFFF) {
                CCreature* c = (CCreature*)fn_8001983C(gObjectTable, ids[k]);
                if (c && PF(c, u8, 0x36B) < 0xFF) {
                    PF(c, u8, 0x36B)++;
                }
            }
        }
        int k;
        for (k = 0; k < n; k++) {
            t->mMarked[k] = ids[k];
        }
        t->mMarked[k] = 0xFFFF;
    } else {
        Root(t->mAimModel)->mVisible = 1;
        CCreature* focus = (CCreature*)fn_8001983C(gObjectTable, t->mFocus);
        if (focus && focus != t->mTarget) {
            if (PF(focus, u8, 0x36B)) {
                PF(focus, u8, 0x36B)--;
            }
            t->mFocus = 0xFFFF;
        }
        Vec3 pos;
        Angle aim;
        f32 dist;
        f32 height;
        if (t->mTarget) {
            if (t->mTarget != focus) {
                if (PF(t->mTarget, u8, 0x36B) < 0xFF) {
                    PF(t->mTarget, u8, 0x36B)++;
                }
                t->mFocus = t->mTarget->mBeamNode;
            }
            switch (mode) {
            case 1:
                t->mTarget->mModel->GetJoint(&pos, 5);
                pos.y += 3.0f;
                break;
            case 2: {
                aim.value = AngleTo(t->mActor, t->mTarget);
                f32 r = t->mTarget->mRadius;
                dist = CreatureDistance(t->mActor, t->mTarget) - r - 3.0f;
                height = 4.0f + t->mTarget->GroundY();
                break;
            }
            }
            {
                Color c;
                *(u32*)&c = *(const u32*)&sOnTarget;
                fn_8003A8D0(t->mAimModel, c);
            }
            t->mFrom = t->mTarget->mPos;
        } else {
            switch (mode) {
            case 1: {
                Vec2 p = t->mActor->mPos;
                fn_800088D0(&p, &t->mActor->mFacing, t->mActor->mRadius);
                pos.x = p.x;
                pos.z = p.y;
                pos.y = 8.0f + t->mActor->GroundY();
                break;
            }
            case 2:
                aim.value = t->mActor->mFacing;
                dist = t->mActor->mRadius - 1.5f;
                height = 4.0f + t->mActor->GroundY();
                break;
            }
            {
                Color c;
                *(u32*)&c = *(const u32*)&sOffTarget;
                fn_8003A8D0(t->mAimModel, c);
            }
        }
        NodeVec cur = Root(t->mAimModel)->mPos;
        switch (mode) {
        case 1:
            if (!ease || NodeDistance(cur, pos) < lbl_3_data_1196C) {
                cur = *(NodeVec*)&pos;
            } else {
                cur.x += 0.5f * (pos.x - cur.x);
                cur.y += 0.5f * (pos.y - cur.y);
                cur.z += 0.5f * (pos.z - cur.z);
            }
            Root(t->mAimModel)->mPos = cur;
            SetRot(Root(t->mAimModel), 1.5707964f, 0.0f, 0.0f);
            break;
        case 2: {
            f32 d;
            if (ease && (d = AngleDistance(t->mCurAim, aim)) > lbl_3_data_11968) {
                t->mCurAim += 0.5f * d * Direction__5AngleCFRC5Angle(&t->mCurAim, &aim);
            } else {
                t->mCurAim.value = aim.value;
            }
            f32 off = __fabs(dist - t->mCurDist);
            if (ease && off > lbl_3_data_1196C) {
                t->mCurDist = 0.5f * (dist + t->mCurDist);
                cur.y = 0.5f * (height + cur.y);
            } else {
                cur.y = height;
                t->mCurDist = dist;
            }
            cur.x = t->mActor->mPos.x + t->mCurDist * SinF(t->mCurAim.value);
            cur.z = t->mActor->mPos.y + t->mCurDist * CosF(t->mCurAim.value);
            Root(t->mAimModel)->mPos = cur;
            SetRot(Root(t->mAimModel), 0.0f, t->mCurAim.value, 0.0f);
            break;
        }
        }
    }
    if (t->mActor->mType == 0x4011) {
        for (ObjectRange r = ObjectRange(&gCamera); r.mCur < r.mEnd; r.Next()) {
            CCreature* c = *r.mCur;
            if (c == t->mActor) {
                continue;
            }
            if ((c->mType & 0x80) || ((u8*)c->GetStatus())[0xB] == 0x10 || fn_3_22F28(c)) {
                ((Appearance*)c->mModel)->SetColor(0, &COLOR_WHITE);
            } else if (Contains(*list, c)) {
                ((Appearance*)c->mModel)->SetColor(0, &COLOR_WHITE);
            } else {
                Color word;
                *(u32*)&word = *(const u32*)&sDim;
                Color dim = word;
                ((Appearance*)c->mModel)->SetColor(0, &dim);
            }
        }
    }
}

// A technique's area flags.
static inline u16 AreaKind(int technique) {
    return gTechniqueClass[technique].mFlags & 0x3000;
}

// The ring of markers round the player, spinning (for area techniques).
extern "C" void fn_3_568D0(TechniqueTargeting* t) {
    f32 radius;
    f32 speed;
    u32 count;
    if (AreaKind(t->mTechnique) == 0x1000 && fn_3_574C4(t) != 2) {
        radius = 6.0f;
        count = 7;
        speed = -4.0f;
    } else if (AreaKind(t->mTechnique) == 0x2000) {
        radius = 2.0f + (t->mTechnique == 7 ? 20.0f : 18.0f);
        speed = -2.0f;
        count = 20;
    } else {
        return;
    }
    Root(t->mCursor)->mVisible = 0;
    for (u32 i = 0; i < 40; i++) {
        Root(t->mMarkers[i])->mVisible = 0;
    }
    Color color;
    *(u32*)&color = *(const u32*)&fn_3_56BF0(t); // a word copy, as the original
    t->mRingRadius = radius;
    for (u32 i = 0; i < 40; i++) {
        ModelSkeleton* m = t->mMarkers[i];
        TFHSubstNodeTransform* root = Root(m);
        if (i >= count) {
            root->mVisible = 0;
            continue;
        }
        f32 angle = NormalizeAngle(t->mSpin + 6.2831855f * i / (f32)(int)count);
        Vec2 p = t->mActor->mPos;
        fn_800088D0(&p, &angle, t->mRingRadius);
        Vec3 w;
        fn_80008E84(&w, &p);
        if (!gCamera.GetField()->HasGround(&w)) {
            root->mVisible = 0;
            continue;
        }
        w.y += 1.5f;
        NodeVec at = *(NodeVec*)&w;
        root->mPos = at;
        root->mVisible = 1;
        fn_8003A8D0(m, color);
    }
    t->mSpin = t->mSpin + 6.2831855f * speed / 360.0f;
    f32 spin = t->mSpin;
    while (spin < 0.0f) {
        spin += 6.2831855f;
    }
    while (spin > 6.2831855f) {
        spin -= 6.2831855f;
    }
    t->mBlink = (t->mBlink + 1) % 60;
}

// A colour key of the markers' blink.
struct ColorKey {
    f32 mTime;
    u32 mColor;
};

#define WHITE (*(const u32*)&COLOR_WHITE)

// The markers' colour now (yellow for the local player, cyan otherwise).
extern "C" Color fn_3_56BF0(TechniqueTargeting* t) {
    static ColorKey sMine[4] = {
        {0.0f, WHITE}, {30.0f, 0xFFFF40FF}, {60.0f, WHITE}, {-1.0f, WHITE}};
    static ColorKey sOther[4] = {
        {0.0f, WHITE}, {30.0f, 0x40FFFFFF}, {60.0f, WHITE}, {-1.0f, WHITE}};
    const ColorKey* keys = t->mActor->mType == 0x4011 ? sMine : sOther;
    extern Color fn_80007F40(const ColorKey* keys, f32 time);
    return fn_80007F40(keys, t->mBlink);
}

extern "C" {
s8 fn_80022728(s8 x, s8 y); // the stick's direction, 0-7 (-1: none) (main.dol)
void fn_800087E0(f32* angle, const Vec2* from, const Vec2* to);
f32 fn_8000874C(const Vec2* a, const Vec2* b);
}
f32 GetDirAngle(s8 dir);

// The square root of a positive value (the caller checks).
static inline f32 SqrtF(f32 x) {
    double guess = __frsqrte((double)x);
    guess = 0.5 * guess * (3.0 - guess * guess * x);
    guess = 0.5 * guess * (3.0 - guess * guess * x);
    guess = 0.5 * guess * (3.0 - guess * guess * x);
    volatile f32 y = (f32)(x * guess);
    return y;
}

// An angle turned by an offset (the original adds even a zero one).
static inline f32 Turn(f32 a, f32 by) {
    return NormalizeAngle(a + by);
}

// Steps the target the way the pad is pushed: the nearest along that way
// (sideways counts three times), by ID when two stand together.
extern "C" void fn_3_56CD8(TechniqueTargeting* t, TargetList* list, PlayerPad* pad) {
    if (CountTargets(*list) == 0) {
        t->mTarget = 0;
        return;
    }
    if ((int)CountTargets(*list) == 1) {
        t->mTarget = TargetIter(*list).Get();
        return;
    }
    TargetList ahead;
    TargetFilter::Clear(ahead.mItems);
    bool stepped = 0;
    bool forward = 1;
    Angle way;
    TargetIter it;
    if (t->mTarget) {
        if (!(PadGetStatus(pad)->mRepeat & 0x0F000000)) {
            return;
        }
        s8 dir;
        if (fn_80022DE0(pad)) {
            dir = fn_80022728(lbl_8030A138[pad->mPort].mStickX, ((s8*)&lbl_8030A138[pad->mPort])[3]);
        } else {
            dir = -1;
        }
        if (dir == -1) {
            return;
        }
        way.value = Turn(GetDirAngle(dir), 0.0f);
        Angle down;
        down.value = GetDirAngle(6);
        forward = AngleDistance(way, down) <= 1.5707964f;
        stepped = 1;
        for (TargetIter it(*list); !it.IsDone(); it.Next()) {
            CCreature* c = TargetAt(it);
            CCreature* cur = t->mTarget;
            if (c == cur) {
                continue;
            }
            bool same = 0;
            if (c->mPos.x == cur->mPos.x && c->mPos.y == cur->mPos.y) {
                same = 1;
            }
            if (same) {
                bool after = forward ? c->mBeamNode > cur->mBeamNode : c->mBeamNode < cur->mBeamNode;
                if (after) {
                    TargetFilter::Add(ahead.mItems, c);
                }
            } else {
                Angle a;
                AngleBetween(&a.value, cur, c);
                if (AngleDistance(a, way) <= 1.5707964f) {
                    TargetFilter::Add(ahead.mItems, c);
                }
            }
        }
        t->mFrom = t->mTarget->mPos;
        it = TargetIter(ahead);
    } else {
        it = TargetIter(*list);
    }
    f32 sn;
    f32 cs;
    f32 best;
    f32 theta;
    best = -1.0f;
    theta = WrapRad(best * way.value);
    sn = sin(theta);
    cs = cos(theta);
    for (; !it.IsDone(); it.Next()) {
        CCreature* c = it.Get();
        f32 d = fn_8000874C(&c->mPos, &t->mFrom);
        if (stepped && d > 0.0f) {
            f32 dx = c->mPos.x - t->mFrom.x;
            f32 dz = c->mPos.y - t->mFrom.y;
            f32 angle;
            fn_800087E0(&angle, &t->mFrom, &c->mPos);
            AngleDistance(*(Angle*)&angle, way);
            f32 along = pow(dz * cs - dx * sn, 2.0);
            f32 across = dz * sn + dx * cs;
            across *= 3.0f;
            d = along + (f32)pow(across, 2.0);
            if (d > 0.0f) {
                d = SqrtF(d);
            }
        }
        if (best < 0.0f || best > d ||
            (best == d && (forward ? t->mTarget->mBeamNode > c->mBeamNode : t->mTarget->mBeamNode < c->mBeamNode))) {
            best = d;
            t->mTarget = c;
        }
    }
}

// The target nearest the aim (or the only one).
extern "C" void fn_3_572E8(TechniqueTargeting* t, TargetList* list) {
    if (CountTargets(*list) == 0) {
        t->mTarget = 0;
        return;
    }
    if ((int)CountTargets(*list) == 1) {
        t->mTarget = TargetIter(*list).Get();
        return;
    }
    if (t->mTarget && fn_3_55DAC(t, t->mTarget, &t->mAim)) {
        return;
    }
    f32 best = 6.2831855f;
    for (TargetIter it(*list); !it.IsDone(); it.Next()) {
        CCreature* c = TargetAt(it);
        if (c == t->mActor) {
            t->mTarget = c;
            return;
        }
        Angle a;
        AngleBetween(&a.value, t->mActor, c);
        f32 d = AngleDistance(t->mAim, a);
        if (d < best) {
            best = d;
            t->mTarget = c;
        }
    }
}

// How the technique picks: 0 itself, 1 a creature in turn, 2 by aiming.
extern "C" int fn_3_574C4(TechniqueTargeting* t) {
    u16 flags = gTechniqueClass[t->mTechnique].mFlags;
    u16 area = flags & 0x3000;
    u16 kind = flags & 0xFF0;
    switch (flags & 3) {
    case 0:
    case 2:
    case 3:
        return 0;
    case 1:
        if (kind == 0x400 || kind == 0x200) {
            return 2;
        }
        if (kind & 0x40) {
            return 1;
        }
        if (area == 0x1000) {
            return 2;
        }
        return 1;
    }
    return 1;
}

// The open target pickers (two at most).
struct ActiveTargetings {
    ActiveTargetings() {
        int i = 2;
        while (i-- != 0) {
            mItems[i] = 0;
        }
    }
    int Add(TechniqueTargeting* t) {
        for (int i = 0; i < 2; i++) {
            if (!mItems[i]) {
                mItems[i] = t;
                return i;
            }
        }
        return -1;
    }
    void Remove(TechniqueTargeting* t) {
        int i = 2;
        while (i-- != 0) {
            if (mItems[i] == t) {
                mItems[i] = 0;
                return;
            }
        }
    }
    TechniqueTargeting* mItems[2];
    int m8;
};
static ActiveTargetings sActive;

extern "C" void fn_3_57558(TechniqueTargeting* t) {
    if (sActive.Add(t) < 0) {
        while (true) {
        }
    }
}


extern "C" void fn_3_575A4(TechniqueTargeting* t) {
    sActive.Remove(t);
}
