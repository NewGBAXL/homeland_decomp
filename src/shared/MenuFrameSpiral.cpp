// The spiral menu's window (client and alone): its items on a spiral
// that turns to the selection (stick directions pick the item that way),
// fading in and out, with the selection's help in a box. Placeholder
// names.
// NONMATCHING: Init (69%) and fn_3_7A18 (99.85%).
// - Init: the original loads layout's three fields with no ordering against
//   the stores to this (lwz 4 before stw 0x44, lwz 8 before stw 0x48), keeps
//   this in r29 and layout in r28, and reads b's two halves after mState=1
//   and after mTimer=0. Member copies, a SpiralLayout member assigned whole,
//   a by-value or by-reference inline setter and a SpiralLayout local all
//   keep the loads serialised (or add dead stack stores); scalar locals read
//   after mUser = user fix the saved registers (73-81%) only with an odd
//   statement order, so not kept.
// - fn_3_7A18: ad = __fabs(d) goes straight into ad's register (the original
//   has a temp), angle shares f29 with base (the original keeps it in f26),
//   and the int/float conversion temps use other stack slots. __fabsf,
//   fabs(), an Abs inline, a ternary base and moving angle's declaration
//   don't help.
#include "game/RelMenu.h"
#include "game/main/Pad.h"
#include "game/common.h"
#ifdef MODULE_ALONE
#include "alone/MenuFrameSpiral.h"
#endif
#ifdef MODULE_SERVER
#include "server/MenuFrameSpiral.h"
#endif

// The help box's window style (passed to the window drawer).
static const u32 sHelpStyle[2] = {0xEBEBEBE6, 0x10101010};

extern "C" {
double ceil(double x);
double floor(double x);
s8 fn_80022B54(s8 dir);                 // the stick's direction, repeating (main.dol)
s8 fn_80022A9C(s8 dir, PlayerPad* pad); // the d-pad's
void fn_8002FF78();
void fn_8002F108();
void fn_8002FFD4();
void fn_8002FC38();
void fn_8002FA24(int a, int b);
void fn_80030228(f32* uv, int a, const void* rect); // a texture rectangle's UVs
void fn_8000B180(int a, const void* style, int b, const void* rect, f32 t); // a window (Frame.cpp)
int fn_8002D72C(const char* text);
int fn_8002DF28(int x, int y, int color, const char* format, ...);
void GXSetVtxAttrFmt(int fmt, int attr, int cnt, int type, int frac);
void GXSetBlendMode(int type, int src, int dst, int op);
void GXSetChanMatColor(int chan, Color color);
void GXSetTevOp(int stage, int mode);
void PSMTXTrans(f32 m[3][4], f32 x, f32 y, f32 z);
void PSMTXRotRad(f32 m[3][4], char axis, f32 rad);
void PSMTXConcat(const f32 a[3][4], const f32 b[3][4], f32 out[3][4]);
void PSMTXMultVecArray(const f32 m[3][4], const Vec3* src, Vec3* dst, u32 count);
extern s16 lbl_804D7CDC;
extern s16 lbl_804D7CE6;
extern Color lbl_804D5C8C;
s16 lbl_3_data_4E68 = 4; // the frames a choice takes to close
}
f32 GetDirAngle(s8 dir);

// A spiral menu's entry, as the frame calls it.
class SpiralItem {
public:
    /* 0x0 */ int m0;

    virtual const char* GetLabel(void* user) = 0;
    virtual Color GetColor(void* user) = 0;
    virtual u8 IsEnabled(void* user) const = 0;
    virtual int Run(void* user, Menu* menu) = 0;
    virtual const char* GetHelp(void* user) = 0;
};

// MenuItemSpiral's default methods are this unit's (its vtable is not:
// they are declared here without it; see CMyPlayer_2.cpp for the class).
// A colour copied as one word (the original's Color copies so; see
// src/game/KtieEditor.cpp's KColorWord). Same layout as Color.
struct SpiralColor {
    u8 r, g, b, a;
    SpiralColor(const Color& c) { *(u32*)this = *(const u32*)&c; }
    SpiralColor(const SpiralColor& c) { *(u32*)this = *(const u32*)&c; }
};

class MenuItemSpiral {
public:
    SpiralColor GetColor(void* user); // (returns a Color)
    int IsEnabled(void* user) const;
    const char* GetHelp(void* user);
};

typedef int (*SpiralCallback)(void* user, Menu* menu);

// The spiral's items.
struct SpiralLayout {
    u32 mCount;
    SpiralItem** mItems;
    SpiralCallback mOnCancel;
};

class MenuFrameSpiral : public MenuFrame {
public:
    void Init(const void* center, void* user, void* layout, Menu* menu, int a, int b);
    virtual ~MenuFrameSpiral() {}
    virtual void Draw();
    virtual int Input(PlayerPad* pad);

    /* 0x44 */ u32 mCount;
    /* 0x48 */ SpiralItem** mItems;
    /* 0x4C */ SpiralCallback mOnCancel;
    /* 0x50 */ void* mUser;
    /* 0x54 */ int mState; // 0, 1 opening, 2 open, 3 closing, 4 closed
    /* 0x58 */ u32 mSel;
    /* 0x5C */ f32 mAngle;
    /* 0x60 */ int mChosen; // -1: cancelled
    /* 0x64 */ f32 mPos;    // eased toward mSel
    /* 0x68 */ s16 mHelpX;
    /* 0x6A */ s16 mHelpY;
    /* 0x6C */ s16 mTimer;
    /* 0x6E */ s16 mFadeIn[8];
    /* 0x7E */ s16 mFadeOut[8];
    /* 0x90 */ int mInState[8];
    /* 0xB0 */ int mOutState[8];
    /* 0xD0 */ s8 mDir;
};

extern "C" {
void fn_3_7A18(MenuFrameSpiral* f, u32 i);
int fn_3_8530(u32 from, u32 to);
}

static inline u32 Slot(int k) {
    return (12 - (k & 7)) & 7;
}

void MenuFrameSpiral::Init(const void* center, void* user, void* layout, Menu* menu, int a, int b) {
    MenuFrame::Init(*(const MenuPoint*)center, MenuPoint(0, 0), menu, 0, 0x19);
    const SpiralLayout* l = (const SpiralLayout*)layout;
    mPadMode = 1;
    mUser = user;
    mCount = l->mCount;
    mItems = l->mItems;
    mOnCancel = l->mOnCancel;
    s16 hx = ((const s16*)b)[0];
    s16 hy = ((const s16*)b)[1];
    mState = 1;
    mTimer = 0;
    mSel = a;
    mAngle = 0.7853982f * (u32)((12 - (mSel & 7)) & 7);
    mDir = -1;
    mPos = (u32)mSel;
    mHelpX = hx;
    mHelpY = hy;
    for (int i = 0; i < 8; i++) {
        mInState[i] = 0;
        mOutState[i] = 0;
    }
    if (mSel >= mCount) {
        while (true) {
        }
    }
}

int MenuFrameSpiral::Input(PlayerPad* pad) {
    s8 dir = fn_80022B54(mDir);
    if (dir == -1) {
        dir = fn_80022A9C(mDir, pad);
    }
    mDir = dir;
    switch (mState) {
    case 0:
        if (++mTimer >= 6) {
            mState = 2;
        }
        break;
    case 1:
        if (++mTimer >= 4) {
            mState = 2;
        }
        break;
    case 2:
        if (PadConfirmHeld(pad)) {
            if (mItems[mSel]->IsEnabled(mUser)) {
                fn_80029D18(0x10);
                mChosen = mSel;
                mState = 3;
                lbl_3_data_4E68 = 0;
                mTimer = 0;
            } else {
                fn_80029D18(0x12);
            }
        } else if (PadCancelHeld(pad)) {
            fn_80029D18(3);
            mChosen = -1;
            mState = 3;
            lbl_3_data_4E68 = 0;
            mTimer = 0;
        }
        if (mState == 2) {
            if (dir != -1 && dir % 2 != 0) {
                while (true) {
                }
            }
            if (dir != -1) {
                u32 step = fn_3_8530(mSel, (12 - dir / 2) & 7);
                u32 sel = mSel;
                int to = sel + step;
                if (step != 4 && to >= -1 && to <= (int)mCount) {
                    int last = mCount - 1;
                    int c = to < last ? to : last;
                    u32 clamped = c > 0 ? c : 0;
                    if (sel != clamped) {
                        fn_80029D18(4);
                        mSel = clamped;
                    }
                }
            }
            break;
        }
        if (lbl_3_data_4E68 > 0) {
            break;
        }
    case 3:
        if (++mTimer >= lbl_3_data_4E68) {
            mState = 4;
            mAngle = GetDirAngle((mSel & 7) << 1);
            int r;
            if (mChosen != -1) {
                r = mItems[mChosen]->Run(mUser, mMenu);
            } else if (mOnCancel) {
                r = mOnCancel(mUser, mMenu);
            } else {
                r = 1;
            }
            if (r) {
                return r;
            }
        }
        break;
    case 4:
        mState = 1;
        mTimer = 0;
        break;
    }
    f32 old = mPos;
    f32 d = (f32)mSel - mPos;
    if ((f32)__fabs(d) > 0.22222222f) {
        mPos = mPos + 0.5f * d;
    } else {
        mPos = (f32)mSel;
    }
    for (int i = 0; i < 8; i++) {
        switch (mInState[i]) {
        case 1:
            if (--mFadeIn[i] <= 0) {
                mInState[i] = 0;
            }
            break;
        case 2:
            if (++mFadeIn[i] >= 4) {
                mInState[i] = 0;
            }
            break;
        }
        switch (mOutState[i]) {
        case 1:
            if (--mFadeOut[i] <= 0) {
                mOutState[i] = 0;
            }
            break;
        case 2:
            if (++mFadeOut[i] >= 4) {
                mOutState[i] = 0;
            }
            break;
        }
    }
    if (d > 0.0f) {
        f32 from = ceil(5.0f + old);
        f32 to = ceil(5.0f + mPos);
        int kfrom = from;
        int kto = to;
        for (int k = kfrom; k < kto; k++) {
            u32 s = Slot(k);
            mOutState[s] = 1;
            mFadeOut[s] = 3;
        }
        from = ceil(old - 3.0f);
        to = ceil(mPos - 3.0f);
        kfrom = from;
        kto = to;
        for (int k = kfrom; k < kto; k++) {
            u32 s = Slot(k);
            mInState[s] = 2;
            mFadeIn[s] = 1;
        }
        f32 lo = floor(old);
        int hi = (f32)floor(mPos);
        for (int k = 1.0f + lo; k <= hi; k++) {
            u32 s = Slot(k);
            mInState[s] = 0;
            mOutState[s] = 0;
        }
    } else if (d < 0.0f) {
        f32 from = floor(mPos - 3.0f);
        f32 to = floor(old - 3.0f);
        int kfrom = from;
        int kto = to;
        for (int k = kfrom; k < kto; k++) {
            u32 s = Slot(k);
            mInState[s] = 1;
            mFadeIn[s] = 3;
        }
        from = floor(5.0f + mPos);
        to = floor(5.0f + old);
        kfrom = from;
        kto = to;
        for (int k = kfrom; k < kto; k++) {
            u32 s = Slot(k);
            mOutState[s] = 2;
            mFadeOut[s] = 1;
        }
        f32 lo = ceil(mPos);
        f32 hi = ceil(old);
        int klo = lo;
        int khi = hi - 1.0f;
        for (int k = klo; k <= khi; k++) {
            u32 s = Slot(k);
            mInState[s] = 0;
            mOutState[s] = 0;
        }
    }
    f32 angle = 3.1415927f - 0.7853982f * mPos;
    while (angle < 0.0f) {
        angle += 6.2831855f;
    }
    while (angle > 6.2831855f) {
        angle -= 6.2831855f;
    }
    mAngle = angle;
    return 0;
}

int MenuItemSpiral::IsEnabled(void* user) const {
    return 1;
}

// A texture rectangle (built at first use).
struct SpiralRect {
    SpiralRect(int x0, int y0, int x1, int y1) : mX0(x0), mY0(y0), mX1(x1), mY1(y1) {}
    int mX0;
    int mY0;
    int mX1;
    int mY1;
};

struct HelpRect {
    int mX0;
    int mY0;
    int mX1;
    int mY1;
};

// The odd and the even slots (unreferenced; kept as in the original).
static const u8 sOddSlots[4] = {1, 3, 5, 7};
static const u8 sEvenSlots[4] = {0, 2, 4, 6};

// The cursor's corners (plain data, copied whole).
struct SpiralQuad {
    f32 p[4][3];
};
static const SpiralQuad sCursor = {{{20.0f, 50.0f, 0.0f}, {-20.0f, 50.0f, 0.0f}, {-20.0f, 18.0f, 0.0f}, {20.0f, 18.0f, 0.0f}}};

// A texture rectangle's corners (copied whole).
struct SpiralUV {
    f32 v[4];
};

#define WGPIPE (*(volatile f32*)0xCC008000)

struct HelpBox : HelpRect {
    HelpBox(int x, int y, f32 w, f32 h) {
        f32 b[2];
        b[0] = w;
        b[1] = h;
        mX0 = x;
        mY0 = y;
        mX1 = mX0 + (int)b[0];
        mY1 = mY0 + (int)b[1];
    }
};
static inline SpiralUV TexUV(SpiralRect* r) {
    SpiralUV t;
    fn_80030228(t.v, 3, r);
    return t;
}
void MenuFrameSpiral::Draw() {
    if (mState == 4) {
        return;
    }
    static SpiralRect sCursorRect(0x38, 0x98, 0x60, 0xB8);
    fn_8002FF78();
    for (int i = mCount - 1; i >= 0; i--) {
        fn_3_7A18(this, i);
    }
    SpiralQuad corners = sCursor;
    Color color;
    *(u32*)&color = *(const u32*)&COLOR_WHITE;
    switch (mState) {
    case 0:
        color.a = 255.0f * (mTimer / 6.0f);
        break;
    case 1:
        color.a = 255.0f * (mTimer / 4.0f);
        break;
    case 3:
        color.a = 255.0f * (1.0f - mTimer / (f32)lbl_3_data_4E68);
        break;
    }
    f32 m[3][4];
    PSMTXTrans(m, mX, mY, 0.0f);
    f32 r[3][4];
    PSMTXRotRad(r, 'z', -mAngle);
    PSMTXConcat(m, r, m);
    PSMTXMultVecArray(m, (Vec3*)corners.p, (Vec3*)corners.p, 4);
    fn_8002F108();
    GXSetVtxAttrFmt(0, 9, 0, 4, 0);
    GXSetBlendMode(1, 4, 5, 0);
    GXSetChanMatColor(4, color);
    GXSetTevOp(0, 0);
    SpiralUV uvs = TexUV(&sCursorRect);
    fn_8002FA24(1, 3);
    WGPIPE = corners.p[0][0];
    WGPIPE = corners.p[0][1];
    WGPIPE = uvs.v[0];
    WGPIPE = uvs.v[1];
    WGPIPE = corners.p[1][0];
    WGPIPE = corners.p[1][1];
    WGPIPE = uvs.v[2];
    WGPIPE = uvs.v[1];
    WGPIPE = corners.p[2][0];
    WGPIPE = corners.p[2][1];
    WGPIPE = uvs.v[2];
    WGPIPE = uvs.v[3];
    WGPIPE = corners.p[3][0];
    WGPIPE = corners.p[3][1];
    WGPIPE = uvs.v[0];
    WGPIPE = uvs.v[3];
    fn_8002FC38();
    const char* help = mItems[mSel]->GetHelp(mUser);
    if (mHelpX >= 0 && mHelpY >= 0 && help) {
        f32 shown = 1.0f;
        switch (mState) {
        case 0:
            shown = (mTimer + 1) / 6.0f;
            break;
        case 1:
            shown = (mTimer + 1) / 4.0f;
            break;
        case 3:
            if (lbl_3_data_4E68 > 0) {
                shown = (f32)(lbl_3_data_4E68 - mTimer) / (f32)lbl_3_data_4E68;
            }
            break;
        }
        lbl_804D7CDC = 0x140;
        lbl_804D7CE6 = 2;
        f32 w = fn_8002D72C(help) + 0x10;
        HelpBox box(mHelpX, mHelpY, w, 36.0f);
        fn_8002F108();
        fn_8000B180(0, sHelpStyle, 0, &box, shown);
        if (1.0f == shown) {
            fn_8002FFD4();
            GXSetChanMatColor(4, lbl_804D5C8C);
            lbl_804D7CDC = 0x140;
            lbl_804D7CE6 = 2;
            fn_8002DF28((s16)(box.mX0 + 8), (s16)(box.mY0 + 8), 0, help);
        }
    }
}

const char* MenuItemSpiral::GetHelp(void* user) {
    return 0;
}

extern "C" {
double pow(double x, double y);
double acos(double x);
double sin(double x);
double cos(double x);
void fn_8003040C(f32 x, f32 y, f32 z, f32 sx, f32 sy, int a, const void* rect); // a scaled texture piece
void fn_80030388(const void* box, int a, const void* rect, f32 z);             // a stretched one
void GXSetTevColorIn(int stage, int a, int b, int c, int d);
void GXSetTevAlphaIn(int stage, int a, int b, int c, int d);
}

// An item on the spiral: placed by its slot's angle, bigger near the
// selection, faded toward the ends; its plate (three pieces, then again
// highlighted for the selection) and its label.
static inline bool Between(u32 v, u32 lo, u32 hi) {
    return v >= lo && v <= hi;
}

static inline f32 MinOf(f32 a, f32 b) {
    return a < b ? a : b;
}

static inline f32 MaxOf(f32 a, f32 b) {
    return a > b ? a : b;
}

extern "C" void fn_3_7A18(MenuFrameSpiral* f, u32 i) {
    static SpiralRect sPlateL(0xB0, 0x90, 0xC0, 0xB8);
    static SpiralRect sPlateM(0xC0, 0x90, 0xC8, 0xB8);
    static SpiralRect sPlateR(0xC8, 0x90, 0xD8, 0xB8);
    static SpiralRect sLightL(0xD8, 0x90, 0xE8, 0xB8);
    static SpiralRect sLightM(0xE8, 0x90, 0xF0, 0xB8);
    static SpiralRect sLightR(0xF0, 0x90, 0x100, 0xB8);
    if (i >= f->mCount) {
        while (true) {
        }
    }
    u32 slot = Slot(i);
    f32 d = (f32)i - f->mPos;
    f32 ad = __fabs(d);
    f32 scale = 1.0f;
    f32 fade = scale;
    if (d >= 8.0f || d <= -8.0f) {
        return;
    }
    if (d > 0.0f) {
        if (i >= 7) {
            if (f->mOutState[slot] == 0) {
                if (d > 4.0f) {
                    return;
                }
            } else {
                f32 one = fade;
                f32 t = f->mFadeOut[slot];
                f32 p = pow(0.5, t);
                fade = one - f->mFadeOut[slot] / 4.0f;
                scale = p;
            }
        }
    } else if (d < 0.0f) {
        if ((int)i < (int)(f->mCount - 7)) {
            if (f->mInState[slot] == 0) {
                if (d < -3.0f) {
                    return;
                }
            } else {
                f32 one = scale;
                scale = one + 0.2f * (f->mFadeIn[slot] / 3.0f);
                fade = one - f->mFadeIn[slot] / 4.0f;
            }
        }
    }
    SpiralItem* item = f->mItems[i];
    SpiralColor text = item->IsEnabled(f->mUser) ? COLOR_BLACK : Color(0x87, 0x87, 0x87, 0xFF);
    SpiralColor plate = f->mItems[i]->GetColor(f->mUser);
    f32 reach = 1.0f;
    f32 alpha = fade;
    switch (f->mState) {
    case 0: {
        if (i > (u32)f->mTimer) {
            return;
        }
        d += MaxOf(4.0f - f->mTimer, 0.0f);
        ad = __fabs(d);
        break;
    }
    case 1:
        f32 t = f->mTimer;
        reach = reach - (f32)pow(0.5, t);
        alpha = fade * (f->mTimer / 4.0f);
        break;
    case 3:
        if (lbl_3_data_4E68 > 0) {
            f32 one = reach;
            reach = reach - (f32)pow(0.5, (f32)(lbl_3_data_4E68 - f->mTimer));
            alpha = fade * (one - (f32)f->mTimer / (f32)lbl_3_data_4E68);
        }
        break;
    }
    if (ad > 3.0f) {
        f32 e = MaxOf(MinOf((ad - 3.0f) / 2.0f, 0.5f), 0.0f);
        alpha = alpha * (1.0f - e);
    }
    u8 a = 255.0f * alpha;
    text.a = a;
    plate.a = a;
    f32 dd = MaxOf(MinOf(d, 4.0f), -3.0f);
    // 1 at the selection, down to 0.6 four ahead, up to 1.12 three behind
    // (the pool holds 0.6f - 1.0f and 1.12f - 1.0f, not -0.4f and 0.12f).
    f32 size = 1.0f + (dd >= 0.0f ? (0.6f - 1.0f) * (dd / 4.0f) : (1.12f - 1.0f) * (dd / -3.0f));
    size *= scale;
    f32 angle = 0.7853982f * slot;
    if (slot & 1) {
        f32 base;
        if (slot > 6) {
            base = 6.2831855f;
        } else if (slot > 2) {
            base = 3.1415927f;
        } else {
            base = 0.0f;
        }
        f32 bend = acos(0.53333336f);
        f32 sign = (slot & 3) == 3 ? -1.0f : 1.0f;
        angle = sign * bend + base;
    }
    f32 s = sin(angle);
    f32 x = f->mX + reach * (160.0f * s);
    f32 c = cos(angle);
    f32 y = f->mY + reach * (60.0f * c);
    f32 wx;
    f32 sx = 116.0f * (size - 1.0f);
    if (Between(slot, 1, 3)) {
        wx = 1.0f;
    } else if (Between(slot, 5, 7)) {
        wx = -1.0f;
    } else {
        wx = 0.0f;
    }
    x += sx * wx;
    f32 wy;
    f32 sy = 20.0f * (size - 1.0f);
    bool u = slot <= 1 || slot >= 7;
    if (u) {
        wy = 1.0f;
    } else if (Between(slot, 3, 5)) {
        wy = -1.0f;
    } else {
        wy = 0.0f;
    }
    y += sy * wy;
    f32 left = x - 116.0f * size;
    f32 top = y - 20.0f * size;
    f32 box[4];
    box[1] = top;
    box[0] = left + 16.0f * size;
    box[2] = box[0] + 200.0f * size;
    box[3] = top + 40.0f * size;
    int font = size * f->mFontSize;
    lbl_804D7CDC = (s16)font << 4;
    lbl_804D7CE6 = 2;
    fn_8002F108();
    GXSetBlendMode(1, 4, 5, 0);
    GXSetChanMatColor(4, *(Color*)&plate);
    GXSetTevOp(0, 0);
    fn_8003040C(left, top, 900.0f, size, size, 3, &sPlateL);
    fn_80030388(box, 3, &sPlateM, 900.0f);
    f32 right = left + 216.0f * size;
    fn_8003040C(right, top, 900.0f, size, size, 3, &sPlateR);
    bool lit = false;
    switch (f->mState) {
    case 0:
    case 1:
    case 2:
        lit = i == f->mSel;
        break;
    case 3:
        lit = i == f->mChosen;
        break;
    }
    Color light;
    *(u32*)&light = *(const u32*)&COLOR_WHITE;
    if (lit) {
        light = COLOR_RED;
    }
    light.a = plate.a;
    GXSetChanMatColor(4, light);
    GXSetTevColorIn(0, 0xF, 0xF, 0xF, 0xA);
    GXSetTevAlphaIn(0, 7, 5, 4, 7);
    fn_8003040C(left, top, 900.0f, size, size, 3, &sLightL);
    fn_80030388(box, 3, &sLightM, 900.0f);
    fn_8003040C(right, top, 900.0f, size, size, 3, &sLightR);
    const char* label = f->mItems[i]->GetLabel(f->mUser);
    fn_8002FFD4();
    GXSetChanMatColor(4, *(Color*)&text);
    int w = fn_8002D72C(label);
    fn_8002DF28((int)(x - w / 2.0f), (int)(y - 0.5f * (s16)font), 0, label);
}

SpiralColor MenuItemSpiral::GetColor(void* user) {
    return COLOR_WHITE;
}

// The shortest way round from one slot to another (-3..4).
extern "C" int fn_3_8530(u32 from, u32 to) {
    int d = (to & 7) - (from & 7);
    int adj = d <= -4 ? 8 : (d > 4 ? -8 : 0);
    d += adj;
    return d;
}
