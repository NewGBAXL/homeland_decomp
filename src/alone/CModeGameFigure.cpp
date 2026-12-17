// The figure shelf (alone, mode 13): the 15 figures stand on a shelf in a
// 3D scene. The cursor (a floating marker) moves between them with the
// stick, labels show the selected figure's name and comment, and picking
// an owned figure plays a short "taken" animation before returning to the
// game (lbl_804D6DD8 holds the figure picked, 0xFF for none).
//
// NONMATCHING: Take, UpdateMarker, Setup, DrawLabels, fn_2_8C35C.
// - Take and Setup copy a shelf position into a model instance with the
//   loads running ahead of the stores (lfs x; lfs y; stfs x; lfs z; ...),
//   as if the compiler knew the two don't alias. Plain member copies, a
//   pointer local (const or not), a reference, x/y/z locals, a Pos3 or Vec3
//   local and small copy inlines (by pointer, reference or value) all keep
//   each load after the previous store, or reorder the loads.
//   Take: a `t / 5.0f` inline used at both scale ramps gives 91.8 -> 97.9,
//   but it came from an identity-wrapper search and has no evidence.
// - UpdateMarker: the original reloads mCursor after reading the marker's
//   position, and range-checks it twice before the tint's mOwned.Get (one
//   compare, two branches). A file-local IsOwned inline with its own check
//   gives the double check (98.0 -> 98.8) but has no evidence, so it is
//   not used. A by-value TFHColor argument for fn_8003A8D0 is worse.
// - DrawLabels: the Rect constructor's float-to-int temporaries take y's
//   slot below x's in the original; reordering the constructor's stores,
//   b[] initialisation or the x/y locals doesn't move them.
// - fn_2_8C35C: only the angle and the cosine swap FPRs; declaration
//   order, casts and operand order don't change it.
// rsearch (1500 iterations each) found nothing for any of these.
#include "types.h"

static const u32 sGodUnk[8] = {0x6000, 0x6000, 0xC000, 0x4000, 0x10000, 0x4000, 0x14000, 0xC000};
// The label windows' style.
static const u32 sWindowStyle[2] = {0xEBEBEBE6, 0x10101010};
// The name and comment windows' centres.
static const f32 sBoxCenters[2][2] = {{320.0f, 80.0f}, {320.0f, 400.0f}};
static const char sHelpText[] = "\xBB\x42 Button\xB0: Quit & Return";
// The camera's target (8-aligned in the original's .rodata).
static const f32 sCamTarget[3] __attribute__((aligned(8))) = {0.0f, 3.5f, -10.0f};

#include "game/common.h"
#include "game/Mode.h"
#include "game/CModeGameInit.h"
#include "game/TaskManager.h"
#include "game/PackDiscLoader.h"
#include "game/BitArray.h"
#include "game/Angle.h"
#include "game/Effect.h"
#include "game/RelFrame.h"
#include "game/main/Pad.h"
#include "game/main/TFHSubstNode.h"

extern "C" {
double __frsqrte(double);
double sin(double);
double cos(double);
void fn_80038CFC(int file, int b, void* data, int heap, u8 must);
u8 fn_80006D30(int figure); // the figure is owned
void fn_80021EEC(int a, PlayerPad* pad);
void fn_80029A78(int sound, int volume, int pan, int a, int b, int c);
void fn_80030E50(int a, int b, int c); // start a fade
void fn_80031268(void);
void fn_80030964(int a);
void fn_8002FF78();
void fn_8002F36C();
void fn_8002F230();
void fn_8002FFD4();
void fn_8000B180(int a, const void* style, int b, const void* rect, f32 t); // a window
int fn_8002DF28(s16 x, s16 y, int color, const char* format, ...);
int fn_8002D72C(const char* text); // text width
void GXBegin(int prim, int fmt, u16 count);
void GXSetChanMatColor(int chan, Color color);
void PSMTXRotRad(f32 m[3][4], char axis, f32 rad);
void PSMTXConcat(const f32 a[3][4], const f32 b[3][4], f32 ab[3][4]);
void PSMTXTrans(f32 m[3][4], f32 x, f32 y, f32 z);
void PSMTXMultVec(const f32 m[3][4], const Vec3* src, Vec3* dst);
f32 PSVECMag(const Vec* v);
EffectModel* fn_80036FB8(u32 id, int a, int b, int heap); // create a model
void fn_80037130(EffectModel* model);
void fn_800370C8(EffectModel* model); // free a model
EffectModelGroup* fn_80037250(u32 id, int a, int b, int heap); // create a model group
void fn_800373BC(EffectModelGroup* group);
void fn_80037360(EffectModelGroup* group); // free a model group
void fn_8003238C(EffectModelGroup* group);
void fn_800322AC(EffectModelGroup* group, EffectModel* model); // animate the model
void fn_80036EAC(int heap);
void fn_8003A8D0(EffectModel* model, TFHColor* color); // tint (TFHModelSubstance.cpp)
void fn_80029D18(int sound);
extern s16 lbl_804D7CDC;
extern s16 lbl_804D7CE6;
extern Color lbl_804D5C8C;
extern int lbl_804605AC; // the system state
extern int lbl_804D6DAC; // the figure on display
extern u32 lbl_804D6DD8; // the figure picked
extern u8 lbl_8017C660[];
extern u8 lbl_8017C690[];
extern void* gTFHCamera;
}
void SetNextMode(Mode* mode);
extern Mode* gCurrentMode;
f32 GetDirAngle(s8 dir);
f32 NormalizeAngle(f32 angle);
extern "C" f32 fn_80008F34(const Vec3* from, const Vec3* to); // angle from one point to another
f32 GroundDistance(const Vec3* a, const Vec3* b);

// A creature model's kind info (AppearanceCCreature.cpp); 0x78 is the
// head's height.
struct FigureKindInfo {
    u8 unk0[0x78];
    f32 mHeadY;
};
extern "C" const FigureKindInfo* fn_2_26F4C(int model);

// The figure names, comments and prices (main.dol strings, unk_002BC8.cpp).
extern const char* const lbl_2_rodata_420C[];
// Comment texts (unk_0748D0.cpp).
extern const char* const lbl_2_rodata_3AA28[1];
extern const char* const lbl_2_rodata_3AA2C[1];
extern const char* const lbl_2_rodata_3AA30[1];
extern const char* const lbl_2_rodata_3AA34[1];
extern const char* const lbl_2_rodata_3AA38[1];
extern const char* const lbl_2_rodata_3AA3C[1];
extern const char* const lbl_2_rodata_3AA40[1];
extern const char* const lbl_2_rodata_3AA44[1];
extern const char* const lbl_2_rodata_3AA48[1];
extern const char* const lbl_2_rodata_3AA4C[1];
extern const char* const lbl_2_rodata_3AA50[1];
extern const char* const lbl_2_rodata_3AA54[1];
extern const char* const lbl_2_rodata_3AA58[1];
extern const char* const lbl_2_rodata_3AA5C[1];
extern const char* const lbl_2_rodata_3AA60[1];
extern const char* const lbl_2_rodata_3AA64[1]; // (no figure)
extern const char* const lbl_2_rodata_3AA68[1]; // (on display)
extern const char* const lbl_2_rodata_3AA6C[1]; // (figure 14 taken)

// A light node of a scene model.
struct SceneLight {
    /* 0x00 */ u8 unk0[0xC];
    /* 0x0C */ Color mColor;
    /* 0x10 */ u8 mKind;
};

// The camera node of a scene model.
struct SceneCamera {
    /* 0x00 */ u8 unk0[0x18];
    /* 0x18 */ f32 mDistance;
    /* 0x1C */ f32 mFov;
    /* 0x20 */ EffectScale mTarget;
    /* 0x2C */ u8 mAimed;
};

struct Pos3 {
    f32 x, y, z;
};

struct Pos2 {
    f32 x, y;
};

struct Rect {
    Rect() {}
    Rect(f32 x, f32 y, f32 w, f32 h) {
        f32 b[4];
        b[0] = x;
        b[1] = y;
        b[2] = w;
        b[3] = h;
        mX0 = b[0];
        mY0 = b[1];
        mX1 = mX0 + (int)b[2];
        mY1 = mY0 + (int)b[3];
    }
    int mX0;
    int mY0;
    int mX1;
    int mY1;
};

// A place on the shelf.
struct FigureSpot {
    /* 0x00 */ u32 mModel;
    /* 0x04 */ u32 mAnim;
    /* 0x08 */ Pos3 mPos;   // the figure
    /* 0x14 */ Pos3 mEmpty; // where the marker goes when it is not owned
    /* 0x20 */ f32 mAngle;
    /* 0x24 */ f32 mScale;
    /* 0x28 */ Pos2 mLabel; // the name label
    /* 0x30 */ const char* mComment;
};

class CModeGameFigure : public Mode {
public:
    CModeGameFigure();
    virtual ~CModeGameFigure() {}
    virtual void Enter();
    virtual void Exit();
    virtual void Update();
    virtual void Draw();

    void DrawLabels();
    void Step();
    void Setup();
    void Teardown();
    void Input();
    void StartTake();
    void Take();
    void UpdateMarker(u8 smooth);

    // 0 loading, 1 fading in, 2 choosing, 3 taking, 4 leaving
    /* 0x410 */ int mState;
    /* 0x414 */ PackDiscLoader mLoader;
    /* 0x420 */ PlayerPad mPad;
    /* 0x428 */ int mCursor;
    /* 0x42C */ BitArray<15> mOwned;
    /* 0x430 */ EffectModel* mShelf;
    /* 0x434 */ EffectModel* mCamera;
    /* 0x438 */ EffectModel* mMarker;
    /* 0x43C */ EffectModelGroup* mMarkerAnim;
    /* 0x440 */ EffectModel* mLights[4];
    /* 0x450 */ EffectModel* mFigures[15];
    /* 0x48C */ EffectModelGroup* mAnims[15];
    /* 0x4C8 */ EffectModel* mTaken;
    /* 0x4CC */ EffectModel* mGone[3]; // the figures already out
    /* 0x4D8 */ FrameText* mHelp;
    /* 0x4DC */ Pos3 mCamTarget;
    /* 0x4E8 */ f32 mCamDistance;
    /* 0x4EC */ f32 mCamFov;
    /* 0x4F0 */ f32 mCamPitch;
    /* 0x4F4 */ f32 mCamYaw;
    /* 0x4F8 */ f32 mLabelFade;
    /* 0x4FC */ int mLabelFigure;
    /* 0x500 */ s16 mLabelDelay;
    /* 0x502 */ s16 mTakeTime;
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

// The system state is a fade or reset (main.dol's checks, inlined).
static inline bool Fading45(int s) {
    bool r = true;
    if (!((u32)(s - 4) <= 1)) {
        r = false;
    }
    return r;
}
static inline bool Fading6(int s) {
    bool r = true;
    if (!Fading45(s) && s != 6) {
        r = false;
    }
    return r;
}
static inline bool Fading7(int s) {
    bool r = true;
    if (!Fading6(s) && s != 7) {
        r = false;
    }
    return r;
}
static inline bool Fading() {
    int s = lbl_804605AC;
    bool r = true;
    if (!Fading7(s) && s != 8) {
        r = false;
    }
    return r;
}

static inline void CheckFigure(u8 i) {
    if (i >= 15) {
        while (true) {
        }
    }
}

static inline const char* FigureName(int i) {
    CheckFigure(i);
    return lbl_2_rodata_420C[i * 3];
}

static inline int FigureModel(int i) {
    CheckFigure(i);
    return i == 14 ? 499 : i + 1;
}

// Also the accessory screen's first pack step (CModeGameAccessory.cpp).
// The pack's load callback: it hands on file, b and data as its caller
// passed them (it is called with them though it declares none).
void LoadDone() {
    int file;
    int b;
    void* data;
    fn_80038CFC(file, b, data, 5, 1);
}

struct PackLoad {
    void (*mDone)();
    u32 mCount;
};
static PackLoad sPackLoads[1] = {{LoadDone, 4}};
static PackInfo sPack = {0x8EE, 1, (PackInfo::Param*)sPackLoads};

static FigureSpot sFigures[15] = {
    {0xA18, 0xA19, {-0.031f, 7.722f, -3.613f}, {0.0f, 7.3f, -3.8f}, 0.0f, 0.88f, {320.0f, 255.0f}, lbl_2_rodata_3AA28[0]},
    {0xA09, 0xA0A, {-14.11f, 9.16f, -10.746f}, {-14.0f, 9.75f, -10.5f}, 0.0f, 0.71f, {80.0f, 180.0f}, lbl_2_rodata_3AA2C[0]},
    {0xA0C, 0xA0D, {0.02f, 5.617f, 3.368f}, {0.0f, 5.85f, 3.35f}, 0.0f, 0.99f, {320.0f, 335.0f}, lbl_2_rodata_3AA30[0]},
    {0xA21, 0xA22, {7.023f, 7.234f, -3.5f}, {7.0f, 7.3f, -3.8f}, 0.0f, 0.86f, {440.0f, 255.0f}, lbl_2_rodata_3AA34[0]},
    {0xA0F, 0xA10, {-14.068f, 5.56f, 2.987f}, {-14.0f, 5.85f, 3.35f}, 0.0f, 0.87f, {80.0f, 335.0f}, lbl_2_rodata_3AA38[0]},
    {0xA06, 0xA07, {7.024f, 6.465f, 3.5f}, {7.0f, 5.85f, 3.35f}, 0.0f, 0.9f, {440.0f, 335.0f}, lbl_2_rodata_3AA3C[0]},
    {0xA1B, 0xA1C, {14.179f, 6.8f, -4.234f}, {14.0f, 7.3f, -3.8f}, 0.0f, 0.85f, {560.0f, 255.0f}, lbl_2_rodata_3AA40[0]},
    {0xA00, 0xA01, {14.023f, 5.461f, 3.498f}, {14.0f, 5.85f, 3.35f}, 0.0f, 0.9f, {560.0f, 335.0f}, lbl_2_rodata_3AA44[0]},
    {0xA12, 0xA13, {7.023f, 9.54f, -10.504f}, {7.0f, 9.75f, -10.5f}, 0.0f, 0.8f, {440.0f, 180.0f}, lbl_2_rodata_3AA48[0]},
    {0xA15, 0xA16, {-13.977f, 7.695f, -4.19f}, {-14.0f, 7.3f, -3.8f}, 0.0f, 0.94f, {80.0f, 255.0f}, lbl_2_rodata_3AA4C[0]},
    {0x9FD, 0x9FE, {-6.973f, 9.546f, -10.5f}, {-7.0f, 9.75f, -10.5f}, 0.0f, 0.67f, {200.0f, 180.0f}, lbl_2_rodata_3AA50[0]},
    {0xA1E, 0xA1F, {14.021f, 9.746f, -10.5f}, {14.0f, 9.75f, -10.5f}, 0.0f, 0.75f, {560.0f, 180.0f}, lbl_2_rodata_3AA54[0]},
    {0xA03, 0xA04, {-6.977f, 7.226f, -3.505f}, {-7.0f, 7.3f, -3.8f}, 0.0f, 0.88f, {200.0f, 255.0f}, lbl_2_rodata_3AA58[0]},
    {0x9F6, 0x9F7, {-6.979f, 6.174f, 3.5f}, {-7.0f, 5.85f, 3.35f}, 0.0f, 0.95f, {200.0f, 335.0f}, lbl_2_rodata_3AA5C[0]},
    {0x9F9, 0x9FA, {0.022f, 10.817f, -10.5f}, {0.0f, 9.75f, -10.5f}, 0.0f, 0.69f, {320.0f, 180.0f}, lbl_2_rodata_3AA60[0]},
};

CModeGameFigure::CModeGameFigure() : Mode(13), mLoader(NULL) {
    mOwned.Clear();
}

void CModeGameFigure::Enter() {
    mState = 0;
    mCursor = 0;
    mPad.mPort = 0;
    *(int*)&mPad.unk1[3] = 0;
    mLabelFade = 0.0f;
    mLabelFigure = 0xFF;
    mLabelDelay = 0;
    mOwned.Clear();
    for (u32 i = 0; i < 15; i++) {
        mOwned.Set(i, fn_80006D30(i));
    }
    if (lbl_804D6DAC != 0xFF) {
        mOwned.Set(lbl_804D6DAC, 0);
    }
    if ((int)lbl_8017C660[0x2E] != 0xFF) {
        mOwned.Set(lbl_8017C660[0x2E], 0);
    }
    if (((s8*)lbl_8017C690)[0x81]) {
        mOwned.Set(14, 0);
    }
    mLoader.mPack = &sPack;
    mLoader.Start();
    gTaskProcessManager.MarkAllEntries();
    gTaskProcessManager.SetupGameTasks();
    gTaskDrawManager.MarkAllEntries();
    gTaskDrawManager.SetupGameTasks();
    gTaskDrawManager.SetState(2, 1);
    gTaskDrawManager.SetState(10, 1);
    gTaskDrawManager.SetState(0, 1);
    gTaskProcessManager.SetState(12, 1);
    gTaskProcessManager.SetState(14, 1);
    gTaskDrawManager.SetState(4, 1);
    gTaskProcessManager.SetState(18, 1);
}

void CModeGameFigure::Exit() {
    fn_80031268();
    fn_80030964(0);
}

void CModeGameFigure::Update() {
    Step();
    TaskManager* tasks = &gTaskProcessManager;
    tasks->Execute();
}

void CModeGameFigure::Draw() {
    TaskManager* tasks = &gTaskDrawManager;
    tasks->Execute();
}

static inline f32 SqrtD(double x) {
    volatile f32 y;
    double guess = __frsqrte(x);
    guess = 0.5 * guess * (3.0 - guess * guess * x);
    guess = 0.5 * guess * (3.0 - guess * guess * x);
    guess = 0.5 * guess * (3.0 - guess * guess * x);
    y = (f32)(x * guess);
    return y;
}

#define GX_FIFO_S16 (*(volatile s16*)0xCC008000)
#define GX_FIFO_U32 (*(volatile u32*)0xCC008000)

// The backdrop: a disc of light behind the shelf (a draw task).
extern "C" void fn_2_8C35C() {
    fn_8002FF78();
    fn_8002F36C();
    f32 r = 10.0f + SqrtD(320.0 * 320.0 + 240.0 * 240.0);
    GXBegin(0xA0, 0, 38);
    GX_FIFO_S16 = 320;
    GX_FIFO_S16 = 240;
    GX_FIFO_S16 = 900;
    GX_FIFO_U32 = 0xFFFFC8FF;
    for (u32 i = 0; i <= 36; i++) {
        f32 c = cos(0.17453294f * i);
        f32 s = sin(0.17453294f * i);
        s16 x = 320.0f + r * c;
        s16 y = 240.0f + r * s;
        GX_FIFO_S16 = x;
        GX_FIFO_S16 = y;
        GX_FIFO_S16 = 900;
        GX_FIFO_U32 = 0xDD9D80FF;
    }
}

// The labels (a draw task).
extern "C" void fn_2_8C534() {
    Mode* m = gCurrentMode;
    m = m->mId == 13 ? m : NULL;
    if (!m) {
        while (true) {
        }
    }
    ((CModeGameFigure*)m)->DrawLabels();
}

void CModeGameFigure::DrawLabels() {
    f32 shown = 0.0f;
    if (mCursor != 0xFF && fn_80006D30(mCursor)) {
        shown = 1.0f;
    }
    if (shown > 0.0f) {
        Pos2* label = &sFigures[mCursor].mLabel;
        fn_8002FF78();
        fn_8002F230();
        const char* name = FigureName(mCursor);
        lbl_804D7CDC = 320;
        lbl_804D7CE6 = 2;
        f32 w = fn_8002D72C(name) + 16;
        f32 y = label->y - 18.0f;
        f32 x = label->x - 0.5f * w;
        Rect box(x, y, w, 36.0f);
        fn_8000B180(0, sWindowStyle, 0, &box, shown);
        if (1.0f == shown) {
            fn_8002FFD4();
            GXSetChanMatColor(4, lbl_804D5C8C);
            lbl_804D7CDC = 320;
            lbl_804D7CE6 = 2;
            fn_8002DF28(box.mX0 + 8, box.mY0 + 8, 0, name);
        }
    }
    fn_8002FF78();
    fn_8002F230();
    const f32* center = sBoxCenters[1];
    f32 by = center[1] - 38.0f;
    f32 bx = center[0] - 268.0f;
    Rect box(bx, by, 536.0f, 76.0f);
    fn_8000B180(0, sWindowStyle, 0, &box, 1.0f);
    const char* text = lbl_2_rodata_3AA64[0];
    if (mCursor != 0xFF && fn_80006D30(mCursor)) {
        int i = mCursor;
        text = sFigures[i].mComment;
        if (i == 14) {
            if (((s8*)lbl_8017C690)[0x81]) {
                text = lbl_2_rodata_3AA6C[0];
            }
        } else if (i == lbl_804D6DAC || i == lbl_8017C660[0x2E]) {
            text = lbl_2_rodata_3AA68[0];
        }
    }
    fn_8002FFD4();
    GXSetChanMatColor(4, lbl_804D5C8C);
    lbl_804D7CDC = 320;
    lbl_804D7CE6 = 2;
    fn_8002DF28(box.mX0 + 8, box.mY0 + 8, 0, text);
}

void CModeGameFigure::Step() {
    switch (mState) {
    case 0:
        if (!mLoader.IsDone()) {
            mLoader.Update();
        } else if (!Fading()) {
            Setup();
            mState = 1;
            fn_80030E50(0, 1, 30);
        }
        break;
    case 1:
        UpdateMarker(1);
        if (!Fading()) {
            mState = 2;
        }
        break;
    case 2:
        Input();
        UpdateMarker(1);
        break;
    case 3:
        Take();
        UpdateMarker(1);
        break;
    case 4:
        UpdateMarker(1);
        if (!Fading()) {
            Teardown();
            SetNextMode(new CModeGameInit(1));
        }
        break;
    }
}

void CModeGameFigure::Setup() {
    mShelf = fn_80036FB8(0x9FC, 0, 0, 5);
    if (!mShelf) {
        while (true) {
        }
    }
    fn_80037130(mShelf);
    EffectModelInstance* inst = mShelf->Instance();
    inst->mPos.x = 0.0f;
    inst->mPos.y = 0.0f;
    inst->mPos.z = 0.0f;
    for (u32 i = 0; i < 15; i++) {
        FigureSpot* spot = &sFigures[i];
        mFigures[i] = fn_80036FB8(spot->mModel, 0, 0, 5);
        if (!mFigures[i]) {
            while (true) {
            }
        }
        fn_80037130(mFigures[i]);
        mAnims[i] = fn_80037250(spot->mAnim, 0, 0, 5);
        if (!mAnims[i]) {
            while (true) {
            }
        }
        fn_800373BC(mAnims[i]);
        inst = mFigures[i]->Instance();
        inst->mPos.x = spot->mPos.x;
        inst->mPos.y = spot->mPos.y;
        inst->mPos.z = spot->mPos.z;
        inst->mRot.x = 0.0f;
        inst->mRot.y = spot->mAngle;
        inst->mRot.z = 0.0f;
        inst->mRot.x = WrapAngle(inst->mRot.x);
        inst->mRot.y = WrapAngle(inst->mRot.y);
        inst->mRot.z = WrapAngle(inst->mRot.z);
        f32 s = spot->mScale;
        inst->mScale.x = s;
        inst->mScale.y = s;
        inst->mScale.z = s;
        inst->mShown = mOwned.Get(i);
        fn_800322AC(mAnims[i], mFigures[i]);
        mAnims[i]->mAnim->mLoop = true;
    }
    mTaken = NULL;
    const int shown = lbl_804D6DAC;
    if (shown != 0xFF && fn_80006D30(shown)) {
        mGone[0] = fn_80036FB8(0x975, 0, 0, 5);
        if (!mGone[0]) {
            while (true) {
            }
        }
        fn_80037130(mGone[0]);
        inst = mGone[0]->Instance();
        f32 x = sFigures[shown].mPos.x;
        f32 y = sFigures[shown].mPos.y;
        inst->mPos.x = x;
        f32 z = sFigures[shown].mPos.z;
        inst->mPos.y = y;
        inst->mPos.z = z;
    } else {
        mGone[0] = NULL;
    }
    int out = lbl_8017C660[0x2E];
    if (out != 0xFF && fn_80006D30(out)) {
        mGone[1] = fn_80036FB8(0x975, 0, 0, 5);
        if (!mGone[1]) {
            while (true) {
            }
        }
        fn_80037130(mGone[1]);
        inst = mGone[1]->Instance();
        f32 x = sFigures[out].mPos.x;
        f32 y = sFigures[out].mPos.y;
        inst->mPos.x = x;
        f32 z = sFigures[out].mPos.z;
        inst->mPos.y = y;
        inst->mPos.z = z;
    } else {
        mGone[1] = NULL;
    }
    if (((s8*)lbl_8017C690)[0x81] && fn_80006D30(14)) {
        mGone[2] = fn_80036FB8(0x975, 0, 0, 5);
        if (!mGone[2]) {
            while (true) {
            }
        }
        fn_80037130(mGone[2]);
        inst = mGone[2]->Instance();
        f32 x = sFigures[14].mPos.x;
        f32 y = sFigures[14].mPos.y;
        inst->mPos.x = x;
        f32 z = sFigures[14].mPos.z;
        inst->mPos.y = y;
        inst->mPos.z = z;
    } else {
        mGone[2] = NULL;
    }
    mMarker = fn_80036FB8(0xF1, 0, 0, 5);
    mMarkerAnim = fn_80037250(0xF2, 0, 0, 5);
    if (!mMarker) {
        while (true) {
        }
    }
    if (!mMarkerAnim) {
        while (true) {
        }
    }
    fn_80037130(mMarker);
    fn_800373BC(mMarkerAnim);
    mMarker->mFlag15 = 1;
    inst = mMarker->Instance();
    inst->mScale.x = 3.0f;
    inst->mScale.y = 3.0f;
    inst->mScale.z = 3.0f;
    fn_800322AC(mMarkerAnim, mMarker);
    mMarkerAnim->mAnim->mLoop = true;
    UpdateMarker(0);

    mCamTarget = *(const Pos3*)sCamTarget;
    mCamDistance = 180.0f;
    mCamFov = 10.0f;
    mCamPitch = -30.0f;
    mCamYaw = 0.0f;
    mCamera = fn_80036FB8(0x70000007, 0, 0, 5);
    if (!mCamera) {
        while (true) {
        }
    }
    fn_80037130(mCamera);
    SceneCamera* cam = (SceneCamera*)mCamera->Part(4);
    gTFHCamera = cam;
    Pos3 eye = {0.0f, 0.0f, 0.0f};
    eye.z = mCamDistance;
    f32 m[3][4];
    f32 t[3][4];
    f32 r[3][4];
    PSMTXRotRad(m, 'x', 0.017453292f * mCamPitch);
    PSMTXRotRad(r, 'y', 0.017453292f * mCamYaw);
    PSMTXConcat(r, m, r);
    PSMTXTrans(m, mCamTarget.x, mCamTarget.y, mCamTarget.z);
    PSMTXConcat(m, r, t);
    PSMTXMultVec(t, (Vec3*)&eye, (Vec3*)&eye);
    inst = mCamera->Instance();
    inst->mPos.x = eye.x;
    inst->mPos.y = eye.y;
    inst->mPos.z = eye.z;
    cam->mTarget.x = mCamTarget.x;
    cam->mTarget.y = mCamTarget.y;
    cam->mTarget.z = mCamTarget.z;
    cam->mAimed = 1;
    cam->mDistance = mCamDistance;
    cam->mFov = 6.2831855f * mCamFov / 360.0f;

    Pos3 light = {-10000.0f, 10000.0f, 10000.0f};
    mLights[0] = fn_80036FB8(0x70000005, 0, 0, 5);
    if (!mLights[0]) {
        while (true) {
        }
    }
    fn_80037130(mLights[0]);
    inst = mLights[0]->Instance();
    inst->mPos.x = light.x;
    inst->mPos.y = light.y;
    inst->mPos.z = light.z;
    mLights[1] = fn_80036FB8(0x70000006, 0, 0, 5);
    if (!mLights[1]) {
        while (true) {
        }
    }
    fn_80037130(mLights[1]);
    ((SceneLight*)mLights[0]->Part(2))->mKind = 1;
    ((SceneLight*)mLights[1]->Part(1))->mKind = 1;
    ((SceneLight*)mLights[0]->Part(2))->mColor = COLOR_WHITE;
    ((SceneLight*)mLights[1]->Part(1))->mColor = COLOR_WHITE;
    mLights[2] = fn_80036FB8(0x70000005, 0, 0, 5);
    if (!mLights[2]) {
        while (true) {
        }
    }
    fn_80037130(mLights[2]);
    inst = mLights[2]->Instance();
    inst->mPos.x = light.x;
    inst->mPos.y = light.y;
    inst->mPos.z = light.z;
    mLights[3] = fn_80036FB8(0x70000006, 0, 0, 5);
    if (!mLights[3]) {
        while (true) {
        }
    }
    fn_80037130(mLights[3]);
    ((SceneLight*)mLights[2]->Part(2))->mKind = 2;
    ((SceneLight*)mLights[3]->Part(1))->mKind = 2;
    ((SceneLight*)mLights[2]->Part(2))->mColor = COLOR_WHITE;
    ((SceneLight*)mLights[3]->Part(1))->mColor = COLOR_WHITE;

    mHelp = new FrameText(0x18, 0x28, sHelpText);
    if (!mHelp) {
        while (true) {
        }
    }
}

// The help frame's flag bits: close, hidden.
static const u8 sFrameClose = 0x40;
static const u8 sFrameHidden = 0x20;

void CModeGameFigure::Teardown() {
    if (mHelp) {
        mHelp->mFlags |= sFrameClose;
        mHelp = NULL;
    }
    if (mShelf) {
        fn_800370C8(mShelf);
        mShelf = NULL;
    }
    for (u32 i = 0; i < 15; i++) {
        if (mFigures[i]) {
            fn_800370C8(mFigures[i]);
            mFigures[i] = NULL;
        }
        if (mAnims[i]) {
            fn_80037360(mAnims[i]);
            mAnims[i] = NULL;
        }
    }
    if (mTaken) {
        fn_800370C8(mTaken);
        mTaken = NULL;
    }
    if (mGone[0]) {
        fn_800370C8(mGone[0]);
        mGone[0] = NULL;
    }
    if (mGone[1]) {
        fn_800370C8(mGone[1]);
        mGone[1] = NULL;
    }
    if (mGone[2]) {
        fn_800370C8(mGone[2]);
        mGone[2] = NULL;
    }
    if (mCamera) {
        fn_800370C8(mCamera);
        mCamera = NULL;
    }
    if (mMarker) {
        fn_800370C8(mMarker);
        mMarker = NULL;
    }
    if (mMarkerAnim) {
        fn_80037360(mMarkerAnim);
        mMarkerAnim = NULL;
    }
    if (mLights[0]) {
        fn_800370C8(mLights[0]);
        mLights[0] = NULL;
    }
    if (mLights[1]) {
        fn_800370C8(mLights[1]);
        mLights[1] = NULL;
    }
    if (mLights[2]) {
        fn_800370C8(mLights[2]);
        mLights[2] = NULL;
    }
    if (mLights[3]) {
        fn_800370C8(mLights[3]);
        mLights[3] = NULL;
    }
    fn_80036EAC(5);
}

static inline u8 PadRepeat(PlayerPad* pad, int bit) {
    return fn_80022DE0(pad) ? (lbl_8030A138[pad->mPort].mRepeat >> bit) & 1 : 0;
}

void CModeGameFigure::Input() {
    fn_80021EEC(0, &mPad);
    if (PadConfirmHeld(&mPad)) {
        if (mOwned.Get(mCursor)) {
            fn_80029D18(0x10);
            lbl_804D6DD8 = mCursor;
            StartTake();
        } else {
            fn_80029D18(0x12);
        }
        return;
    }
    if (PadCancelHeld(&mPad)) {
        fn_80029D18(3);
        lbl_804D6DD8 = 0xFF;
        mState = 4;
        fn_80030E50(0, 0, 30);
        return;
    }
    int dir = -1;
    if (PadRepeat(&mPad, 27)) {
        dir = 8;
    } else if (PadRepeat(&mPad, 26)) {
        dir = 0;
    } else if (PadRepeat(&mPad, 24)) {
        dir = 12;
    } else if (PadRepeat(&mPad, 25)) {
        dir = 4;
    }
    if (dir != -1) {
        int best = mCursor;
        f32 bestDist = -1.0f;
        Pos3* p = &sFigures[best].mPos;
        Pos3 from;
        from.x = p->x;
        from.y = p->y;
        from.z = p->z;
        for (u32 i = 0; i < 15; i++) {
            if (i != mCursor) {
                Pos3 to;
                to.x = sFigures[i].mPos.x;
                to.y = sFigures[i].mPos.y;
                to.z = sFigures[i].mPos.z;
                Angle a;
                Angle want;
                want.value = GetDirAngle(dir);
                a.value = NormalizeAngle(fn_80008F34((Vec3*)&from, (Vec3*)&to));
                if (!(a.Distance(want) > 0.5235988f)) {
                    f32 d = GroundDistance((Vec3*)&from, (Vec3*)&to);
                    if (bestDist < 0.0f || bestDist > d) {
                        best = i;
                        bestDist = d;
                    }
                }
            }
        }
        if (mCursor != best) {
            fn_80029D18(4);
            mCursor = best;
            mLabelDelay = 10;
        }
    }
    if (mCursor == 1 || mCursor == 10) {
        mHelp->mFlags |= sFrameHidden;
    } else {
        mHelp->mFlags &= ~0x20;
    }
}

void CModeGameFigure::StartTake() {
    mState = 3;
    mTakeTime = 0;
}

void CModeGameFigure::Take() {
    if (mTakeTime < 40) {
        if (mTakeTime == 0) {
            EffectModelGroup* sparkle = fn_80037250(0x5CE, 0, 0, 5);
            if (sparkle) {
                fn_8003238C(sparkle);
                ((u8*)sparkle)[0x61] = 1;
                fn_800373BC(sparkle);
                EffectModelInstance* inst = sparkle->Part(0)->Instance();
                Pos3* p = &sFigures[mCursor].mPos;
                inst->mPos.x = p->x;
                inst->mPos.y = p->y;
                inst->mPos.z = p->z;
                inst->mScale.x = 1.0f;
                inst->mScale.y = 1.0f;
                inst->mScale.z = 1.0f;
            }
            fn_80029A78(0xAB, 100, 64, 0, 0, 0);
            mTaken = fn_80036FB8(0x975, 0, 0, 5);
            if (!mTaken) {
                while (true) {
                }
            }
            fn_80037130(mTaken);
            EffectModelInstance* inst = mTaken->Instance();
            Pos3* p = &sFigures[mCursor].mPos;
            inst->mPos.x = p->x;
            inst->mPos.y = p->y;
            inst->mPos.z = p->z;
            inst->mShown = 0;
            mMarker->Instance()->mShown = 0;
        }
        if (mTakeTime >= 5) {
            if (mTakeTime < 10) {
                f32 s = sFigures[mCursor].mScale * (1.0f - (mTakeTime - 5) / 5.0f);
                EffectModelInstance* inst = mFigures[mCursor]->Instance();
                inst->mScale.x = s;
                inst->mScale.y = s;
                inst->mScale.z = s;
            } else if (mTakeTime == 10) {
                mFigures[mCursor]->Instance()->mShown = 0;
            } else if (mTakeTime <= 15) {
                EffectModelInstance* inst = mTaken->Instance();
                inst->mShown = 1;
                f32 s = (mTakeTime - 10) / 5.0f;
                inst->mScale.x = s;
                inst->mScale.y = s;
                inst->mScale.z = s;
            }
        }
        mTakeTime++;
    } else {
        mState = 4;
        fn_80030E50(0, 0, 30);
    }
}

void CModeGameFigure::UpdateMarker(u8 smooth) {
    int model = FigureModel(mCursor);
    EffectScale pos = mMarker->Instance()->mPos;
    f32 x, y, z, h;
    if (mOwned.Get(mCursor)) {
        Pos3* p = &sFigures[mCursor].mPos;
        x = p->x;
        y = p->y;
        z = p->z;
        h = sFigures[mCursor].mScale * fn_2_26F4C(model)->mHeadY;
    } else {
        h = 5.0f;
        Pos3* p = &sFigures[mCursor].mEmpty;
        x = p->x;
        y = p->y;
        z = p->z;
    }
    y = y + (3.0f + h);
    Vec d;
    if (!smooth || (d.x = pos.x - x, d.y = pos.y - y, d.z = pos.z - z, PSVECMag(&d) < 0.2f)) {
        pos.x = x;
        pos.y = y;
        pos.z = z;
    } else {
        pos.x += 0.5f * (x - pos.x);
        pos.y += 0.5f * (y - pos.y);
        pos.z += 0.5f * (z - pos.z);
    }
    mMarker->Instance()->mPos = pos;
    EffectModelInstance* inst = mMarker->Instance();
    inst->mRot.x = 1.5707964f;
    inst->mRot.y = 0.0f;
    inst->mRot.z = 0.0f;
    inst->mRot.x = WrapAngle(inst->mRot.x);
    inst->mRot.y = WrapAngle(inst->mRot.y);
    inst->mRot.z = WrapAngle(inst->mRot.z);
    TFHColor c = *(const TFHColor*)&COLOR_WHITE;
    if (!mOwned.Get(mCursor)) {
        *(Color*)&c = Color(0x80, 0x80, 0x80, 0xFF);
    }
    fn_8003A8D0(mMarker, &c);
    if (mLabelFigure != 0xFF) {
        if (mLabelDelay == 0) {
            mLabelFade += 0.2f;
            if (mLabelFade > 1.0f) {
                mLabelFade = 1.0f;
            }
        } else {
            mLabelFade -= 0.2f;
            if (mLabelFade <= 0.0f) {
                mLabelFade = 0.0f;
                mLabelFigure = 0xFF;
            }
        }
    } else if (mLabelDelay == 0 && mCursor != 0xFF && fn_80006D30(mCursor)) {
        mLabelFade = 0.0f;
        mLabelFigure = mCursor;
    }
    mLabelDelay--;
    if (mLabelDelay < 0) {
        mLabelDelay = 0;
    }
}
