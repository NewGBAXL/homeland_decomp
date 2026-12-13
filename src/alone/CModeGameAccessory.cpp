// The accessory screen (alone, mode 14): the figure picked on the shelf
// (lbl_804D6DD8) turns in a 3D view while accessories are put on it. Four
// tabs (one per body part) each show a 5x3 grid of the owned accessories;
// picking one wears it on that part (picking it again or the clear spot
// takes it off), "remove all" asks first, and leaving saves the parts
// worn to lbl_8017C838. L and R turn the figure.
#include "types.h"

static const u32 sGodUnk[8] = {0x6000, 0x6000, 0xC000, 0x4000, 0x10000, 0x4000, 0x14000, 0xC000};
// The label window's style.
static const u32 sWindowStyle[2] = {0xEBEBEBE6, 0x10101010};

#include "game/common.h"
#include "game/Mode.h"
#include "game/CModeGameInit.h"
#include "game/TaskManager.h"
#include "game/PackDiscLoader.h"
#include "game/Angle.h"
#include "game/Effect.h"
#include "game/main/Menu.h"
#include "game/main/Pad.h"
#include "game/main/TFHSubstNode.h"

extern "C" {
double __frsqrte(double);
void fn_80030E50(int a, int b, int c); // start a fade
void fn_80031268(void);
void fn_80030964(int a);
void fn_8002FF78();
void fn_8002F36C();
void fn_8002F230();
void fn_8002FFD4();
void fn_8000B180(int a, const void* style, int b, const void* rect, f32 t); // a window
int fn_8002D72C(const char* text); // text width
void fn_8002F5A4(s16 x, s16 y, s16 z, u16 width, u16 height, const void* color); // a filled box
void fn_8003061C(int texture, f32 x, f32 y, f32 z);                            // a whole texture
void fn_8003052C(int texture, const void* uv, f32 x, f32 y, f32 z);             // a texture piece
void fn_8003040C(int texture, const void* uv, f32 x, f32 y, f32 z, f32 sx, f32 sy); // a scaled texture piece
void fn_8002EA54(int texture, void* data); // set up a loaded texture
void fn_8002EAC8(int texture);             // free a texture
void GXBegin(int prim, int fmt, u16 count);
void PSMTXRotRad(f32 m[3][4], char axis, f32 rad);
void PSMTXConcat(const f32 a[3][4], const f32 b[3][4], f32 ab[3][4]);
void PSMTXTrans(f32 m[3][4], f32 x, f32 y, f32 z);
void PSMTXMultVec(const f32 m[3][4], const Vec3* src, Vec3* dst);
u8 fn_80006C40(int accessory); // the accessory is owned
void fn_80021EEC(int a, PlayerPad* pad);
EffectModel* fn_80036FB8(u32 id, int a, int b, int heap); // create a model
void fn_80037130(EffectModel* model);
void fn_800370C8(EffectModel* model); // free a model
EffectModelGroup* fn_80037250(u32 id, int a, int b, int heap); // create a model group
void fn_800373BC(EffectModelGroup* group);
void fn_80037360(EffectModelGroup* group); // free a model group
void fn_800322AC(EffectModelGroup* group, EffectModel* model); // animate the model
void fn_80036EAC(int heap);
void fn_8003A570(EffectModel* model, EffectModel* parent, u32 flags); // attach to a skeleton
void fn_8003A934(EffectModel* model, int anim);
void* fn_80015A68(MenuStack* menus); // the menu open on top, if any
MenuStack* fn_80015538(int player);
void fn_800087E0(f32* angle, const Vec2* from, const Vec2* to);
f32 fn_8000874C(const Vec2* from, const Vec2* to); // distance
extern s16 lbl_804D7CDC;
extern s16 lbl_804D7CE6;
extern int lbl_804605AC; // the system state
extern int lbl_804D6DD8; // the figure picked on the shelf
extern int lbl_8017C838[4]; // the accessory worn on each part, 0xFF for none
extern void* gTFHCamera;
}
void SetNextMode(Mode* mode);
extern Mode* gCurrentMode;
f32 GetDirAngle(s8 dir);
void LoadDone(); // CModeGameFigure.cpp

struct PlayerMotionInfo {
    /* 0x0 */ u32 mModel;
    /* 0x4 */ u8 mAnim;
};
struct PlayerMotionPose {
    /* 0x00 */ f32 mValues[7];
};
const PlayerMotionInfo* GetPlayerMotion(int i);
const PlayerMotionPose* GetPlayerMotionPose(int i, int kind);

// An accessory's shop data (16 bytes).
struct AccessoryInfo {
    /* 0x0 */ const char* mName;
    /* 0x4 */ const char* mDesc;
    /* 0x8 */ u8 _8[4];
    /* 0xC */ int mPrice;
};
extern "C" const AccessoryInfo lbl_2_rodata_3AE8[60];

static inline const AccessoryInfo& Accessory(u32 id) {
    if (id >= 60) {
        while (true) {
        }
    }
    return lbl_2_rodata_3AE8[id];
}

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

struct RGBA {
    u8 r, g, b, a;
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

struct ScreenRect {
    ScreenRect(int x0, int y0, int x1, int y1) : mX0(x0), mY0(y0), mX1(x1), mY1(y1) {}
    int mX0;
    int mY0;
    int mX1;
    int mY1;
};

// A piece of the screen texture and where it goes.
struct Sprite {
    /* 0x0 */ s16 x, y; // on the screen
    /* 0x4 */ s16 u, v; // in the texture
    /* 0x8 */ s16 w, h;
};

struct FigureModel {
    u32 mModel;
    u32 mAnim;
    f32 mScale;
};

class CModeGameAccessory : public Mode {
public:
    CModeGameAccessory();
    virtual ~CModeGameAccessory() {}
    virtual void Enter();
    virtual void Exit();
    virtual void Update();
    virtual void Draw();

    void DrawScreen();
    void Step();
    void Setup();
    void Teardown();
    void Input();
    void Leave();
    void UpdateView(u8 a);
    void LoadFigure();
    static int OnClear(void* user, int choice);

    // 0 loading, 1 fading in, 2 choosing, 3 leaving
    /* 0x410 */ int mState;
    /* 0x414 */ PackDiscLoader mLoader;
    /* 0x420 */ PlayerPad mPad;
    /* 0x428 */ EffectModel* mCamera;
    /* 0x42C */ EffectModel* mLights[4];
    /* 0x43C */ EffectModel* mFigure;
    /* 0x440 */ EffectModelGroup* mFigureAnim;
    /* 0x444 */ EffectModel* mParts[4]; // the accessories worn
    /* 0x454 */ MenuStack* mMenus;
    /* 0x458 */ Pos3 mCamTarget;
    /* 0x464 */ f32 mCamDistance;
    /* 0x468 */ f32 mCamFov;
    /* 0x46C */ f32 mCamPitch;
    /* 0x470 */ f32 mCamYaw;
    // 0-3 the tabs, 4-18 the grid, 19 clear, 20 remove all, 21 done
    /* 0x474 */ int mCursor;
    /* 0x478 */ int mPage; // the body part
    /* 0x47C */ f32 mBlink;
    /* 0x480 */ f32 mTurn; // a turn asked for with L/R
    /* 0x484 */ u32 mLabelSlot;
    /* 0x488 */ f32 mLabelFade;
    /* 0x48C */ int mLabelItem;
    /* 0x490 */ s16 mLabelDelay;
    /* 0x494 */ f32 mSlotScale[15];
    /* 0x4D0 */ f32 mTabFade[4];
    /* 0x4E0 */ int mWorn[4];
    /* 0x4F0 */ int mShown[4]; // what mParts shows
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

static inline bool Fading() {
    int s = lbl_804605AC;
    bool r8 = true;
    bool r7 = true;
    bool r6 = true;
    bool r4 = true;
    if (!(u8)((u32)(s - 4) <= 1)) {
        r4 = false;
    }
    if (!r4 && s != 6) {
        r6 = false;
    }
    if (!r6 && s != 7) {
        r7 = false;
    }
    if (!r7 && s != 8) {
        r8 = false;
    }
    return r8;
}

static inline int FigureKind(int i) {
    if ((u8)i >= 15) {
        while (true) {
        }
    }
    return i == 14 ? 499 : i + 1;
}

static inline int& WornPart(int i) {
    if (i >= 4) {
        while (true) {
        }
    }
    return lbl_8017C838[i];
}

static inline void SetWornPart(int i, int item) {
    if (i >= 4) {
        while (true) {
        }
    }
    lbl_8017C838[i] = item;
}

static const int sTextures[3] = {0x10, 0x12, 0x11};
static const FigureModel sFigureModels[14] = {
    {0xA18, 0xA1A, 0.88f},
    {0xA09, 0xA0B, 0.71f},
    {0xA0C, 0xA0E, 0.99f},
    {0xA21, 0xA23, 0.86f},
    {0xA0F, 0xA11, 0.87f},
    {0xA06, 0xA08, 0.9f},
    {0xA1B, 0xA1D, 0.85f},
    {0xA00, 0xA02, 0.9f},
    {0xA12, 0xA14, 0.8f},
    {0xA15, 0xA17, 0.94f},
    {0x9FD, 0x9FF, 0.67f},
    {0xA1E, 0xA20, 0.75f},
    {0xA03, 0xA05, 0.88f},
    {0x9F6, 0x9F8, 0.95f},
};
static const Pos3 sCamTarget = {0.0f, 6.5f, 0.0f};
static const Sprite sCursorSpots[22] = {
    {136, 32, 0, 176, 88, 40},
    {136, 74, 0, 176, 88, 40},
    {136, 116, 0, 176, 88, 40},
    {136, 158, 0, 176, 88, 40},
    {229, 33, 104, 0, 56, 56},
    {280, 33, 104, 0, 56, 56},
    {331, 33, 104, 0, 56, 56},
    {382, 33, 104, 0, 56, 56},
    {433, 33, 104, 0, 56, 56},
    {229, 84, 104, 0, 56, 56},
    {280, 84, 104, 0, 56, 56},
    {331, 84, 104, 0, 56, 56},
    {382, 84, 104, 0, 56, 56},
    {433, 84, 104, 0, 56, 56},
    {229, 135, 104, 0, 56, 56},
    {280, 135, 104, 0, 56, 56},
    {331, 135, 104, 0, 56, 56},
    {382, 135, 104, 0, 56, 56},
    {433, 135, 104, 0, 56, 56},
    {494, 41, 0, 56, 96, 40},
    {491, 94, 0, 96, 136, 40},
    {505, 145, 0, 136, 96, 40},
};

static void LoadTexture(int file, u32 i, void* data);

struct PackLoad {
    void* mFn;
    u32 mCount;
};
static PackLoad sPackLoads[2] = {{(void*)LoadDone, 4}, {(void*)LoadTexture, 5}};
static PackInfo sPack = {0x8EC, 2, (PackInfo::Param*)sPackLoads};
// A menu point built in place.
struct AtPoint : MenuPoint {
    AtPoint(u16 px, u16 py) {
        x = px;
        y = py;
    }
};


CModeGameAccessory::CModeGameAccessory() : Mode(14), mLoader(NULL) {}

void CModeGameAccessory::Enter() {
    mMenus = fn_80015538(0);
    mState = 0;
    *(int*)&mPad = 0;
    mLoader.mPack = &sPack;
    *(int*)&mPad.unk1[3] = 0;
    mLoader.Start();
    gTaskProcessManager.MarkAllEntries();
    gTaskProcessManager.SetupGameTasks();
    gTaskDrawManager.MarkAllEntries();
    gTaskDrawManager.SetupGameTasks();
    gTaskDrawManager.SetState(3, 1);
    gTaskDrawManager.SetState(11, 1);
    gTaskDrawManager.SetState(0, 1);
    gTaskProcessManager.SetState(12, 1);
    gTaskProcessManager.SetState(14, 1);
    gTaskDrawManager.SetState(4, 1);
    gTaskProcessManager.SetState(18, 1);
    mCursor = 0;
    mPage = 0;
    mBlink = 1.0f;
    mTurn = 0.0f;
    for (u32 i = 0; i < 4; i++) {
        mWorn[i] = WornPart(i);
        mTabFade[i] = 0.0f;
    }
    mTabFade[mPage] = 1.0f;
    for (int i = 0; i < 15; i++) {
        mSlotScale[i] = 1.0f;
    }
    mLabelFade = 0.0f;
    mLabelItem = 0xFF;
    mLabelSlot = 0;
    mLabelDelay = 0;
}

void CModeGameAccessory::Exit() {
    fn_80031268();
    fn_80030964(0);
}

void CModeGameAccessory::Update() {
    Step();
    TaskManager* tasks = &gTaskProcessManager;
    tasks->Execute();
}

void CModeGameAccessory::Draw() {
    TaskManager* tasks = &gTaskDrawManager;
    tasks->Execute();
}

#define GX_FIFO_S16 (*(volatile s16*)0xCC008000)
#define GX_FIFO_U32 (*(volatile u32*)0xCC008000)

// The backdrop: a full-screen blue fade (a draw task).
extern "C" void fn_2_8E6BC() {
    fn_8002FF78();
    fn_8002F36C();
    static ScreenRect sScreen(0, 0, 640, 480);
    GXBegin(0x80, 0, 4);
    GX_FIFO_S16 = 0;
    GX_FIFO_S16 = 0;
    GX_FIFO_S16 = 900;
    GX_FIFO_U32 = 0x4696FFFF;
    GX_FIFO_S16 = 640;
    GX_FIFO_S16 = 0;
    GX_FIFO_S16 = 900;
    GX_FIFO_U32 = 0x4696FFFF;
    GX_FIFO_S16 = 640;
    GX_FIFO_S16 = 480;
    GX_FIFO_S16 = 900;
    GX_FIFO_U32 = 0xB4FFFFFF;
    GX_FIFO_S16 = 0;
    GX_FIFO_S16 = 480;
    GX_FIFO_S16 = 900;
    GX_FIFO_U32 = 0xB4FFFFFF;
}

// The screen (a draw task).
extern "C" void fn_2_8E794() {
    Mode* m = gCurrentMode;
    m = m->mId == 14 ? m : NULL;
    if (!m) {
        while (true) {
        }
    }
    ((CModeGameAccessory*)m)->DrawScreen();
}

static const RGBA sWornColor = {0xFF, 0xBE, 0xD2, 0xFF};
static const Sprite sTabOn[4] = {
    {131, 29, 160, 0, 96, 56},
    {131, 62, 160, 56, 96, 64},
    {131, 104, 160, 120, 96, 64},
    {131, 145, 160, 184, 96, 56},
};
static const Sprite sTabs[4] = {
    {28, 80, 0, 0, 104, 56},
    {28, 104, 0, 0, 104, 56},
    {28, 128, 0, 0, 104, 56},
    {28, 151, 0, 0, 104, 56},
};

struct UV {
    int u0, v0, u1, v1;
};

static inline void SetUV(UV* uv, const Sprite* s) {
    int v = s->v;
    int u = s->u;
    uv->u0 = u;
    uv->v0 = v;
    uv->u1 = u + s->w;
    uv->v1 = v + s->h;
}

static inline void DrawSprite(UV* uv, const Sprite* s) {
    SetUV(uv, s);
    fn_8003052C(0x11, uv, s->x, s->y, 900.0f);
}

void CModeGameAccessory::DrawScreen() {
    fn_8002FF78();
    fn_8002F36C();
    fn_8002F5A4(231, 35, 900, 256, 154, &COLOR_WHITE);
    int worn = mWorn[mPage];
    if (worn != 0xFF) {
        u32 slot = worn - mPage * 15;
        fn_8002F5A4(231.0f + 51.0f * (slot % 5), 35.0f + 51.0f * (slot / 5), 900, 52, 52, &sWornColor);
    }
    fn_8002F230();
    fn_8003061C(0x10, 0.0f, 0.0f, 900.0f);
    UV uv;
    DrawSprite(&uv, &sTabOn[mPage]);
    for (int i = 3; i >= 0; i--) {
        RGBA c = {0xFF, 0xFF, 0xFF, 0x00};
        c.a = 255.0f * mTabFade[i];
        GXSetChanMatColor(4, *(TextColor*)&c);
        DrawSprite(&uv, &sTabs[i]);
        GXSetChanMatColor(4, *(const TextColor*)&COLOR_WHITE);
    }
    const Sprite* spot = &sCursorSpots[mCursor];
    RGBA c = {0xFF, 0xFF, 0xFF, 0x00};
    f32 blink = __fabs(mBlink);
    SetUV(&uv, spot);
    c.a = 255.0f * blink;
    GXSetChanMatColor(4, *(TextColor*)&c);
    fn_8003052C(0x11, &uv, spot->x, spot->y, 900.0f);
    GXSetChanMatColor(4, *(const TextColor*)&COLOR_WHITE);
    mBlink -= 0.03;
    if (mBlink <= -1.0f) {
        mBlink = 1.0f;
    }
    for (u32 i = 0; i < 15; i++) {
        u32 item = i + mPage * 15;
        if (fn_80006C40(item)) {
            f32 s = mSlotScale[i];
            f32 off = 24.0f * (1.0f - s);
            uv.u0 = (item % 10) * 48;
            uv.v0 = (item / 10) * 48;
            uv.u1 = (item % 10) * 48 + 48;
            uv.v1 = (item / 10) * 48 + 48;
            fn_8003040C(0x12, (ScreenRect*)&uv, 233.0f + off + 51.0f * (i % 5), 37.0f + off + 51.0f * (i / 5), 900.0f, s, s);
        }
    }
    if (mLabelFade > 0.0f) {
        if (mLabelItem == 0xFF) {
            while (true) {
            }
        }
        u32 slot = mLabelSlot;
        Pos3 p = {0.0f, 0.0f, 0.0f};
        f32 y = 61.0f + 51.0f * (slot / 5);
        p.y = y;
        p.x = 257.0f + 51.0f * (mLabelSlot % 5);
        if (slot < 10) {
            p.y = y + 50.0f;
        } else {
            p.y = y - 50.0f;
        }
        const char* name = Accessory(mLabelItem).mName;
        lbl_804D7CDC = 320;
        lbl_804D7CE6 = 2;
        f32 w = fn_8002D72C(name) + 16;
        Rect box(p.x - 0.5f * w, p.y - 18.0f, w, 36.0f);
        fn_8000B180(0, sWindowStyle, 0, &box, mLabelFade);
        if (1.0f == mLabelFade) {
            fn_8002FFD4();
            GXSetChanMatColor(4, lbl_804D5C8C);
            lbl_804D7CDC = 320;
            lbl_804D7CE6 = 2;
            fn_8002DF28(box.mX0 + 8, box.mY0 + 8, 0, name);
        }
    }
}

static void LoadTexture(int file, u32 i, void* data) {
    if (i >= 3) {
        while (true) {
        }
    }
    fn_8002EA54(sTextures[i], data);
}

void CModeGameAccessory::Step() {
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
        UpdateView(1);
        if (!Fading()) {
            mState = 2;
        }
        break;
    case 2:
        Input();
        UpdateView(1);
        break;
    case 3:
        UpdateView(1);
        if (!Fading()) {
            Teardown();
            SetNextMode(new CModeGameInit(1));
        }
        break;
    }
}

void CModeGameAccessory::Setup() {
    mCamTarget = sCamTarget;
    mCamDistance = 80.0f;
    mCamFov = 10.0f;
    mCamPitch = -40.0f;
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
    EffectModelInstance* inst = mCamera->Instance();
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
    mFigure = NULL;
    mFigureAnim = NULL;
    for (int i = 0; i < 4; i++) {
        mParts[i] = NULL;
    }
    LoadFigure();
}

void CModeGameAccessory::Teardown() {
    if (mCamera) {
        fn_800370C8(mCamera);
        mCamera = NULL;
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
    for (u32 i = 0; i < 4; i++) {
        if (mParts[i]) {
            fn_800370C8(mParts[i]);
            mParts[i] = NULL;
        }
    }
    if (mFigure) {
        fn_800370C8(mFigure);
        mFigure = NULL;
    }
    if (mFigureAnim) {
        fn_80037360(mFigureAnim);
        mFigureAnim = NULL;
    }
    fn_80036EAC(5);
    for (u32 i = 0; i < 3; i++) {
        fn_8002EAC8(sTextures[i]);
    }
}

static inline Vec2 SpotCenter(const Sprite* s) {
    Vec2 c;
    c.x = s->x + s->w / 2;
    c.y = s->y + s->h / 2;
    return c;
}

// The question before taking off every accessory.
static const char sClearText[] = "\x83\x41\x83\x4e\x83\x5a\x83\x54\x83\x8a\x81\x5b\x82\xf0\x82\xba\x82\xf1\x82\xd4\x82\xcd\x82\xb8\x82\xb5\x82\xdc\x82\xb7\x82\xa9\x81\x48";
static const char* sClearQuestion[1] = {sClearText};

void CModeGameAccessory::Input() {
    if (fn_80015A68(mMenus)) {
        return;
    }
    fn_80021EEC(0, &mPad);
    if (PadConfirmHeld(&mPad)) {
        int cursor = mCursor;
        if (cursor >= 4 && cursor <= 18) {
            int item = cursor + mPage * 15 - 4;
            if (fn_80006C40(item)) {
                if (mWorn[mPage] != item) {
                    fn_80029D18(0x10);
                    mWorn[mPage] = item;
                }
            } else if (mWorn[mPage] != 0xFF) {
                fn_80029D18(3);
                mWorn[mPage] = 0xFF;
            }
        } else if (cursor == 19) {
            if (mWorn[mPage] != 0xFF) {
                fn_80029D18(3);
                mWorn[mPage] = 0xFF;
            }
        } else if (cursor == 20) {
            fn_80029D18(0x10);
            new MenuYesNo(AtPoint(200, 100), this, mMenus, OnClear, 1, sClearQuestion, 1, 0);
        } else if (cursor == 21) {
            Leave();
        }
        return;
    }
    if (fn_80022DE0(&mPad) ? (lbl_8030A138[mPad.mPort].mButtons >> 12) & 1 : 0) {
        mCursor = 21;
        Leave();
    }
    int dir = -1;
    if (fn_80022DE0(&mPad) ? (lbl_8030A138[mPad.mPort].mRepeat >> 27) & 1 : 0) {
        dir = 8;
    } else if (fn_80022DE0(&mPad) ? (lbl_8030A138[mPad.mPort].mRepeat >> 26) & 1 : 0) {
        dir = 0;
    } else if (fn_80022DE0(&mPad) ? (lbl_8030A138[mPad.mPort].mRepeat >> 24) & 1 : 0) {
        dir = 12;
    } else if (fn_80022DE0(&mPad) ? (lbl_8030A138[mPad.mPort].mRepeat >> 25) & 1 : 0) {
        dir = 4;
    }
    if (dir != -1) {
        int best = mCursor;
        f32 bestDist = -1.0f;
        Vec2 from = SpotCenter(&sCursorSpots[best]);
        for (u32 i = 0; i < 22; i++) {
            if (i != mCursor) {
                Vec2 to = SpotCenter(&sCursorSpots[i]);
                Angle want;
                want.value = GetDirAngle(dir);
                f32 angle;
                fn_800087E0(&angle, &from, &to);
                Angle a;
                a.value = angle;
                if (!(a.Distance(want) > 0.5235988f)) {
                    f32 d = fn_8000874C(&from, &to);
                    if (bestDist < 0.0f || bestDist > d) {
                        best = i;
                        bestDist = d;
                    }
                }
            }
        }
        if (mCursor != best) {
            fn_80029D18(4);
            mBlink = 1.0f;
            mLabelDelay = 15;
            if (best >= 0 && best <= 3) {
                if (mCursor < 0 || mCursor > 3) {
                    best = mPage;
                }
                mPage = best;
            }
            mCursor = best;
        }
    }
    if (mFigure) {
        if (fn_80022DE0(&mPad) ? (lbl_8030A138[mPad.mPort].mPressed >> 20) & 1 : 0) {
            mTurn = -0.20943952f;
        }
        if (fn_80022DE0(&mPad) ? (lbl_8030A138[mPad.mPort].mPressed >> 21) & 1 : 0) {
            mTurn = 0.20943952f;
        }
    }
}

void CModeGameAccessory::Leave() {
    fn_80029D18(0x10);
    mState = 3;
    fn_80030E50(0, 0, 30);
    for (int i = 0; i < 4; i++) {
        SetWornPart(i, mWorn[i]);
    }
}

int CModeGameAccessory::OnClear(void* user, int choice) {
    CModeGameAccessory* self = (CModeGameAccessory*)user;
    if (choice == 1) {
        for (int i = 0; i < 4; i++) {
            self->mWorn[i] = 0xFF;
        }
    }
    return 3;
}

void CModeGameAccessory::UpdateView(u8 a) {
    int slot = -1;
    if (mCursor >= 4 && mCursor <= 18) {
        slot = mCursor - 4;
    }
    for (int i = 0; i < 15; i++) {
        f32 target = i == slot ? 1.3f : 1.0f;
        if (mSlotScale[i] < target) {
            mSlotScale[i] += 0.1f;
            if (mSlotScale[i] > target) {
                mSlotScale[i] = target;
            }
        } else if (mSlotScale[i] > target) {
            mSlotScale[i] -= 0.1f;
            if (mSlotScale[i] < target) {
                mSlotScale[i] = target;
            }
        }
    }
    int item = 0xFF;
    if (slot >= 0) {
        item = slot + mPage * 15;
    }
    if (mLabelItem != 0xFF) {
        if (mLabelDelay == 0) {
            mLabelFade += 0.2f;
            if (mLabelFade > 1.0f) {
                mLabelFade = 1.0f;
            }
        } else {
            mLabelFade -= 0.2f;
            if (mLabelFade <= 0.0f) {
                mLabelFade = 0.0f;
                mLabelItem = 0xFF;
            }
        }
    } else if (mLabelDelay == 0 && item != 0xFF && fn_80006C40(item)) {
        mLabelFade = 0.0f;
        mLabelItem = item;
        mLabelSlot = slot;
    }
    mLabelDelay--;
    if (mLabelDelay < 0) {
        mLabelDelay = 0;
    }
    for (u32 i = 0; i < 4; i++) {
        f32 target = 0.0f;
        if (i == mPage) {
            target = 1.0f;
        }
        if (mTabFade[i] < target) {
            mTabFade[i] += 0.4f;
            if (mTabFade[i] > target) {
                mTabFade[i] = target;
            }
        } else {
            mTabFade[i] -= 0.4f;
            if (mTabFade[i] < target) {
                mTabFade[i] = target;
            }
        }
    }
    if (mFigure) {
        for (u32 i = 0; i < 4; i++) {
            if (mShown[i] != mWorn[i]) {
                mShown[i] = mWorn[i];
                if (mParts[i]) {
                    fn_800370C8(mParts[i]);
                    mParts[i] = NULL;
                }
                if (mShown[i] != 0xFF) {
                    const PlayerMotionInfo* info = GetPlayerMotion(mShown[i]);
                    mParts[i] = fn_80036FB8(info->mModel, 0, 0, 5);
                    if (!mParts[i]) {
                        while (true) {
                        }
                    }
                    fn_80037130(mParts[i]);
                    fn_8003A570(mParts[i], mFigure, 0x80000003);
                    const PlayerMotionPose* pose = GetPlayerMotionPose(mShown[i], FigureKind(lbl_804D6DD8));
                    EffectModel* model = mParts[i];
                    EffectModelInstance* node = model->Instance()->Child(0);
                    fn_8003A934(model, info->mAnim);
                    node->mPos.x = pose->mValues[0];
                    node->mPos.y = pose->mValues[1];
                    node->mPos.z = pose->mValues[2];
                    node->mRot.x = pose->mValues[3];
                    node->mRot.y = pose->mValues[4];
                    node->mRot.z = pose->mValues[5];
                    node->mRot.x = WrapAngle(node->mRot.x);
                    node->mRot.y = WrapAngle(node->mRot.y);
                    node->mRot.z = WrapAngle(node->mRot.z);
                    f32 s = pose->mValues[6];
                    node->mScale.x = s;
                    node->mScale.y = s;
                    node->mScale.z = s;
                }
            }
        }
        f32 turn = 0.034906585f;
        if (0.0f != mTurn) {
            turn = mTurn;
            mTurn = 0.0f;
        }
        EffectScale rot = mFigure->Instance()->mRot;
        rot.y += turn;
        EffectModelInstance* inst = mFigure->Instance();
        inst->mRot = rot;
        inst->mRot.x = WrapAngle(inst->mRot.x);
        inst->mRot.y = WrapAngle(inst->mRot.y);
        inst->mRot.z = WrapAngle(inst->mRot.z);
    }
}

static inline bool HasParts(int i) {
    if ((u8)i >= 15) {
        while (true) {
        }
    }
    return i >= 0 && i <= 13;
}

void CModeGameAccessory::LoadFigure() {
    for (u32 i = 0; i < 4; i++) {
        if (mParts[i]) {
            fn_800370C8(mParts[i]);
            mParts[i] = NULL;
        }
        mShown[i] = 0xFF;
    }
    if (mFigure) {
        fn_800370C8(mFigure);
        mFigure = NULL;
    }
    if (mFigureAnim) {
        fn_80037360(mFigureAnim);
        mFigureAnim = NULL;
    }
    if (HasParts(lbl_804D6DD8)) {
        const FigureModel* spec = &sFigureModels[lbl_804D6DD8];
        mFigure = fn_80036FB8(spec->mModel, 0, 0, 5);
        if (!mFigure) {
            while (true) {
            }
        }
        fn_80037130(mFigure);
        mFigureAnim = fn_80037250(spec->mAnim, 0, 0, 5);
        if (!mFigureAnim) {
            while (true) {
            }
        }
        fn_800373BC(mFigureAnim);
        EffectModelInstance* inst = mFigure->Instance();
        inst->mPos.x = 0.0f;
        inst->mPos.y = 0.0f;
        inst->mPos.z = 0.0f;
        inst->mRot.x = 0.0f;
        inst->mRot.y = 0.0f;
        inst->mRot.z = 0.0f;
        inst->mRot.x = WrapAngle(inst->mRot.x);
        inst->mRot.y = WrapAngle(inst->mRot.y);
        inst->mRot.z = WrapAngle(inst->mRot.z);
        f32 s = spec->mScale;
        inst->mScale.x = s;
        inst->mScale.y = s;
        inst->mScale.z = s;
        fn_800322AC(mFigureAnim, mFigure);
        mFigureAnim->mAnim->mLoop = true;
    }
}
