// main.dol 0x800111BC-0x80012F64: MenuFrameRing, the window of a ring menu
// (MenuRing, MenuRing.cpp): up to eight items around a ring, one per
// direction pair of the stick, with the selection grown and turned to the
// top, a caption and the selected item's help box. Item buttons choose
// their item directly. Names are placeholders.
// NONMATCHING: Input (98.0%) and fn_800124D8 (99.4%).
// - Types in Menu.h: the original tests mLocked, mCancelable and mPaused as
//   s8 (extsb.), MenuItemRing::IsEnabled's result as a byte (clrlwi.), and
//   passes fn_8002DF28 int coordinates (no extsh). With those Input is 98.7%
//   and fn_800124D8 99.8%.
// - Input: the rest is which registers this and the result of the choice
//   get. Making the mCallback call in an inline of its own gives 100% with
//   the types above (99.35% without); kept out, as it only wraps the call.
// - fn_800124D8: register choices in the two rectangles and the label's
//   position. Naming both left edges before the rectangles (+0.13), the
//   turn (+0.02) and an f32 label width (+0.02) helps but is not kept; the
//   last five instructions (the inner rectangle's offset and width swap f1
//   and f3) resisted every statement order and naming tried.
#include "game/common.h"
#include "game/main/Menu.h"
#include "game/main/Pad.h"
#include "game/Angle.h"

// An unused colour (the same dark red as COLOR_DARK_RED), built by the __sinit.
static Color sUnusedRed(0xC8, 0x40, 0x40, 0xFF);

// Unreferenced (no reader found).
static u8 sUnused[0x24];

#define HANG() while (true) {}

extern "C" {
char* strcpy(char* dst, const char* src);
void* memcpy(void* dst, const void* src, u32 size);
long labs(long x);
double cos(double x);
double sin(double x);
void fn_8002FF78(); // 2D drawing (draw_2d.cpp)
void fn_8002F108();
void fn_8002FC38();
void fn_8002FFD4();
void GXSetVtxAttrFmt(int vtxfmt, int attr, int cnt, int type, u8 frac);
void GXSetBlendMode(int type, int src, int dst, int op);
void GXSetChanMatColor(u32 chan, TextColor color);
void GXSetTevOp(int stage, int mode);
extern TextColor lbl_804D5C8C; // the text color
s8 fn_80022A9C(s8 dir); // the stick's direction (with repeat), -1 if none
int fn_8002D72C(const char* text); // a text's width
extern s16 lbl_804D7CDC;  // the text size
extern s16 lbl_804D7CE6;  // the text spacing
void fn_800123F4(MenuFrameRing* frame, u8 paused);
void fn_800124D8(MenuFrameRing* frame, u32 index);
u32 fn_80012DEC(u32 a, u32 b);
}
// A pixel rectangle in a texture (draw_2d.cpp).
struct PixRect {
    PixRect(int ax0, int ay0, int ax1, int ay1) {
        x0 = ax0;
        y0 = ay0;
        x1 = ax1;
        y1 = ay1;
    }
    int x0, y0, x1, y1;
};
struct TexRect {
    f32 u0, v0, u1, v1;
};
struct RingVec {
    f32 x, y, z;
};
typedef f32 RingMtx[3][4];

extern "C" {
TexRect fn_80030228(int texture, const PixRect* rect);
void fn_8002FA24(int n, int texture);
void fn_8000B180(int a, const TextColor& color, int style, const int* rect, f32 scale); // a box
void fn_80030388(const TexRect* pos, int texture, const PixRect* rect, f32 z); // a sprite
void fn_8003040C(int texture, const PixRect* rect, f32 x, f32 y, f32 z, f32 sx, f32 sy);
void GXSetTevColorIn(int stage, int a, int b, int c, int d);
void GXSetTevAlphaIn(int stage, int a, int b, int c, int d);
double pow(double x, double y);
double acos(double x);
void PSMTXTrans(RingMtx m, f32 x, f32 y, f32 z);
void PSMTXRotRad(RingMtx m, char axis, f32 rad);
void PSMTXConcat(const RingMtx a, const RingMtx b, RingMtx ab);
void PSMTXMultVecArray(const RingMtx m, const RingVec* src, RingVec* dst, u32 count);
}

typedef union {
    u8 u8;
    u16 u16;
    u32 u32;
    s8 s8;
    s16 s16;
    s32 s32;
    f32 f32;
} PPCWGPipe;
volatile PPCWGPipe GXWGFifo : 0xCC008000;

f32 GetDirAngle(s8 dir);
f32 NormalizeAngle(f32 angle);

// The window's hide flag (Frame::mFlags).
static const u8 sHidden = 2;
// The items next to a direction (the search for a filled slot).
static const int sNeighbours[2] = {1, 7};
// The help and caption boxes' color.
static const TextColor sBoxColor = {0xEB, 0xEB, 0xEB, 0xE6};

void MenuFrameRing::Init(const MenuPoint& center, void* user, const MenuLayout* layout, Menu* menu,
                         int dir, u8 flag, const MenuPoint& offset, const char* caption) {
    MenuPoint size;
    size.x = 0;
    size.y = 0;
    MenuFrame::Init(center, size, menu, 0, 0x14);
    mPadMode = 1;
    mUser = user;
    memcpy(mItems, layout->mItems, sizeof(mItems));
    mCallback = (int (*)(void*, Menu*))layout->mCallback;
    mRadius = layout->mRadius;
    mLocked = 0;
    mCancelable = flag;
    mState = 0;
    mTimer = 0;
    mSel = dir;
    mAngle = GetDirAngle(mSel * 2);
    mStickDir = -1;
    mPaused = 0;
    mAlpha = 1.0f;
    mHelpX = -1;
    mHelpY = -1;
    mCaptionPos = offset;
    if (strlen(caption) >= 0x7F) {
        HANG();
    }
    strcpy(mText, caption);
    for (int i = 0; i < 8; i++) {
        mScale[i] = 1.0f;
    }
    if (!ItemShown(mSel)) {
        HANG();
    }
}

static inline f32 MinOf(f32 a, f32 b) {
    return a < b ? a : b;
}

static inline f32 MaxOf(f32 a, f32 b) {
    return a > b ? a : b;
}

// Chooses item i if one of its own buttons is held.
static inline void CheckItemButton(MenuFrameRing* f, PlayerPad* pad, u32 i) {
    if (f->ItemShown(i)) {
        if (PadButtonsHeld(pad, f->mItems[i]->m0)) {
            f->mSel = i;
            if (f->mItems[i]->IsEnabled(f->mUser)) {
                fn_80029D18(0x10);
                f->mChoice = f->mSel;
                f->mState = 2;
                f->mState = 3;
                f->mTimer = 0;
                fn_800123F4(f, 0);
            } else {
                fn_80029D18(0x12);
            }
        }
    }
}

int MenuFrameRing::Input(PlayerPad* pad) {
    s8 dir = fn_80022A9C(mStickDir);
    mStickDir = dir;
    switch (mState) {
    case 0:
        if (++mTimer >= 4) {
            mState = 1;
        }
        break;
    case 1:
        for (u32 i = 0; i < 8; i++) {
            CheckItemButton(this, pad, i);
        }
        if (!mPaused) {
            if (PadConfirmHeld(pad)) {
                if (ItemShown(mSel) && mItems[mSel]->IsEnabled(mUser)) {
                    fn_80029D18(0x10);
                    mChoice = mSel;
                    mState = 2;
                    mState = 3;
                    mTimer = 0;
                } else {
                    fn_80029D18(0x12);
                }
            } else if (PadCancelHeld(pad)) {
                if (mLocked) {
                    fn_800123F4(this, 1);
                    mFlags |= sHidden;
                } else if (mCancelable) {
                    fn_80029D18(3);
                    mChoice = -1;
                    mState = 3;
                    mTimer = 0;
                } else {
                    fn_80029D18(0x12);
                }
            } else {
                if (dir != -1 && dir % 2 != 0) {
                    HANG();
                }
                if (dir != -1) {
                    u32 sel = dir / 2;
                    if (!ItemShown(sel)) {
                        u32 best = -1;
                        for (u32 k = 0; k < 2; k++) {
                            u32 j = (sel + sNeighbours[k]) & 7;
                            if (ItemShown(j) &&
                                (best == -1 || fn_80012DEC(j, mSel) < fn_80012DEC(best, mSel))) {
                                best = j;
                            }
                        }
                        if (best != -1) {
                            sel = best;
                        }
                    }
                    if (ItemShown(sel) && mSel != sel) {
                        fn_80029D18(4);
                        mSel = sel;
                    }
                }
                for (u32 i = 0; i < 8; i++) {
                    if (mItems[i]) {
                        mItems[i]->Update(mUser, mMenu);
                    }
                }
            }
        } else if (PadConfirmHeld(pad) || PadCancelHeld(pad)) {
            fn_800123F4(this, 0);
            mFlags &= ~2;
        }
        break;
    case 2:
        if (++mTimer >= 8) {
            mState = 3;
            mTimer = 0;
        }
        break;
    case 3:
        if (++mTimer >= 4) {
            mState = 4;
            mAngle = GetDirAngle(mSel * 2);
            int result = 0;
            switch (mChoice) {
            case -1:
            case -2:
                if (mCallback) {
                    // The choice is the third argument (r5; see MenuRingYesNo.cpp's
                    // Close), which Menu.h's type lacks.
                    result = ((int (*)(void*, Menu*, int))mCallback)(mUser, mMenu, mChoice);
                } else {
                    result = 1;
                }
                break;
            default:
                if (ItemShown(mChoice)) {
                    result = mItems[mChoice]->Run(mUser, mMenu);
                }
                break;
            }
            if (result) {
                return result;
            }
        }
        break;
    case 4:
        mState = 0;
        mTimer = 0;
        break;
    }
    Angle cur;
    cur.value = NormalizeAngle(mAngle);
    f32 target = 0.7853982f * mSel;
    Angle to;
    to.value = NormalizeAngle(target);
    f32 d = cur.Distance(to);
    if (d > 0.17453294f) {
        Angle to2;
        to2.value = NormalizeAngle(target);
        mAngle += 0.5f * d * cur.Direction(to2);
    } else {
        mAngle = target;
    }
    bool open = mState == 1;
    for (u32 i = 0; i < 8; i++) {
        f32& scale = mScale[i];
        if (open && i == mSel) {
            scale += 0.05f;
            if (scale > 1.2f) {
                scale = 1.2f;
            }
        } else {
            scale -= 0.05f;
            if (scale < 1.0f) {
                scale = 1.0f;
            }
        }
    }
    mAlpha += mPaused ? -0.2f : 0.2f;
    mAlpha = MaxOf(MinOf(mAlpha, 1.0f), 0.15f);
    return 0;
}

// Draws the items (the selection last, on top), the pointer at the top of
// the ring, the selection's help and the caption.
void MenuFrameRing::Draw() {
    if (mState == 4) {
        return;
    }
    static PixRect sPointer(0x38, 0x98, 0x60, 0xB8);
    fn_8002FF78();
    static const u8 sOrder[8] = {1, 3, 5, 7, 0, 2, 4, 6};
    for (u32 i = 0; i < 8; i++) {
        if (sOrder[i] != mSel) {
            fn_800124D8(this, sOrder[i]);
        }
    }
    fn_800124D8(this, mSel);
    RingVec quad[4] = {
        {20.0f, 0.0f, 0.0f},
        {-20.0f, 0.0f, 0.0f},
        {-20.0f, -32.0f, 0.0f},
        {20.0f, -32.0f, 0.0f},
    };
    TextColor color = *(const TextColor*)&COLOR_WHITE;
    switch (mState) {
    case 0:
        color.a = 255.0f * (mAlpha * (mTimer / 4.0f));
        break;
    case 3:
        color.a = 255.0f * (mAlpha * (1.0f - mTimer / 4.0f));
        break;
    default:
        color.a = 255.0f * mAlpha;
        break;
    }
    f32 c = cos(mAngle);
    f32 sn = sin(mAngle);
    RingMtx m;
    RingMtx r;
    PSMTXTrans(m, mX + 58.0f * sn, mY + 34.0f * c, 0.0f);
    PSMTXRotRad(r, 'z', -mAngle);
    PSMTXConcat(m, r, m);
    PSMTXMultVecArray(m, quad, quad, 4);
    fn_8002F108();
    GXSetVtxAttrFmt(0, 9, 0, 4, 0);
    GXSetBlendMode(1, 4, 5, 0);
    GXSetChanMatColor(4, color);
    GXSetTevOp(0, 0);
    TexRect uv = fn_80030228(3, &sPointer);
    fn_8002FA24(1, 3);
    GXWGFifo.f32 = quad[0].x;
    GXWGFifo.f32 = quad[0].y;
    GXWGFifo.f32 = uv.u0;
    GXWGFifo.f32 = uv.v0;
    GXWGFifo.f32 = quad[1].x;
    GXWGFifo.f32 = quad[1].y;
    GXWGFifo.f32 = uv.u1;
    GXWGFifo.f32 = uv.v0;
    GXWGFifo.f32 = quad[2].x;
    GXWGFifo.f32 = quad[2].y;
    GXWGFifo.f32 = uv.u1;
    GXWGFifo.f32 = uv.v1;
    GXWGFifo.f32 = quad[3].x;
    GXWGFifo.f32 = quad[3].y;
    GXWGFifo.f32 = uv.u0;
    GXWGFifo.f32 = uv.v1;
    fn_8002FC38();
    TextColor box = sBoxColor;
    TextColor text = lbl_804D5C8C;
    box.r = box.r * mAlpha;
    box.g = box.g * mAlpha;
    box.b = box.b * mAlpha;
    box.a = box.a * mAlpha;
    text.a = text.a * mAlpha;
    const char* help = mItems[mSel]->GetHelp(mUser);
    if (mHelpX >= 0 && mHelpY >= 0 && help) {
        f32 t = 1.0f;
        switch (mState) {
        case 0:
            t = (mTimer + 1) / 4.0f;
            break;
        case 3:
            t = (4 - mTimer) / 4.0f;
            break;
        }
        lbl_804D7CDC = 0x140;
        lbl_804D7CE6 = 2;
        f32 w = fn_8002D72C(help) + 16;
        f32 h = 36.0f;
        int rect[4];
        int x;
        int y;
        y = mHelpY;
        x = mHelpX;
        rect[0] = x;
        rect[1] = y;
        rect[2] = x + (int)w;
        rect[3] = y + (int)h;
        fn_8002F108();
        fn_8000B180(0, box, 0, rect, t);
        if (t == 1.0f) {
            fn_8002FFD4();
            GXSetChanMatColor(4, text);
            lbl_804D7CDC = 0x140;
            lbl_804D7CE6 = 2;
            fn_8002DF28(rect[0] + 8, rect[1] + 8, 0, help);
        }
    }
    u32 len = strlen(mText);
    if (len) {
        f32 t = 1.0f;
        switch (mState) {
        case 0:
            t = (mTimer + 1) / 4.0f;
            break;
        case 3:
            t = (4 - mTimer) / 4.0f;
            break;
        }
        lbl_804D7CDC = 0x140;
        lbl_804D7CE6 = 2;
        f32 w = fn_8002D72C(mText) + 16;
        f32 h = 36.0f;
        for (u32 i = 0; i < len; i++) {
            if (mText[i] == '\n') {
                h += 23.0f;
            }
        }
        int rect[4];
        int x;
        int y;
        y = mCaptionPos.y;
        x = mCaptionPos.x;
        rect[0] = x;
        rect[1] = y;
        rect[2] = x + (int)w;
        rect[3] = y + (int)h;
        fn_8002F108();
        fn_8000B180(0, box, 0, rect, t);
        if (t == 1.0f) {
            fn_8002FFD4();
            GXSetChanMatColor(4, text);
            lbl_804D7CDC = 0x140;
            lbl_804D7CE6 = 2;
            fn_8002DF28(rect[0] + 8, rect[1] + 8, 0, mText);
        }
    }
}

int MenuFrameRing::Close() {
    mChoice = -2;
    mState = 3;
    mTimer = 0;
    return 0;
}

extern "C" void fn_800123F4(MenuFrameRing* frame, u8 paused) {
    frame->mPaused = paused;
}

void MenuFrameRing::SetCenter(const MenuPoint& center) {
    mX = mRight = center.x;
    mY = mBottom = center.y;
}

// Puts the caption centred above the ring.
extern "C" void fn_80012418(MenuFrameRing* frame) {
    lbl_804D7CDC = 0x140;
    lbl_804D7CE6 = 2;
    frame->mCaptionPos.x = frame->mX - fn_8002D72C(frame->mText) / 2 - 8;
    frame->mCaptionPos.y = (int)((f32)frame->mY - 44.0f - 16.0f - 20.0f - 16.0f);
}

// Moves the caption.
extern "C" void fn_800124BC(MenuFrameRing* frame, int dx, int dy) {
    frame->mCaptionPos.x += dx;
    frame->mCaptionPos.y += dy;
}

// A colour copied as one word, as the original's Color is.
struct RingColor : TextColor {
    RingColor(const Color& c) : TextColor(*(const TextColor*)&c) {}
};

// Draws item index: a pill in the item's color with a smaller white one
// on it and the label, swinging out from the centre while the ring opens.
extern "C" void fn_800124D8(MenuFrameRing* frame, u32 index) {
    static PixRect sLeft(0x60, 0x98, 0x70, 0xB8);
    static PixRect sMiddle(0x70, 0x98, 0x78, 0xB8);
    static PixRect sRight(0x78, 0x98, 0x88, 0xB8);
    static PixRect sShadowLeft(0x88, 0x98, 0x98, 0xB8);
    static PixRect sShadowMiddle(0x98, 0x98, 0xA0, 0xB8);
    static PixRect sShadowRight(0xA0, 0x98, 0xB0, 0xB8);
    static RingColor sColors[8] = {
        Color(0x57, 0xFF, 0xC4, 0xFF), Color(0xFF, 0xB3, 0x85, 0xFF), Color(0x00, 0x7A, 0xFF, 0xFF),
        Color(0xB6, 0xFF, 0x85, 0xFF), Color(0xFF, 0xA3, 0xB6, 0xFF), Color(0x80, 0xFF, 0xFF, 0xFF),
        Color(0xFF, 0xFF, 0x80, 0xFF), Color(0xFF, 0x7A, 0xC6, 0xFF),
    };
    if (!frame->ItemShown(index)) {
        return;
    }
    f32 angle = 0.7853982f * index;
    u8 enabled = frame->mItems[index]->IsEnabled(frame->mUser);
    TextColor color = sColors[index];
    TextColor white = *(const TextColor*)&COLOR_WHITE;
    const Color& textColor = enabled ? COLOR_BLACK : Color(0x87, 0x87, 0x87, 0xFF);
    TextColor text = *(const TextColor*)&textColor;
    color.a = color.a * frame->mAlpha;
    white.a = white.a * frame->mAlpha;
    text.a = text.a * frame->mAlpha;
    f32 out = 1.0f;
    switch (frame->mState) {
    case 0: {
        f32 t = frame->mTimer;
        out = 1.0f - (f32)pow(0.5, t);
        u8 a = 255.0f * (frame->mTimer / 4.0f);
        text.a = a;
        color.a = a;
        white.a = a;
        break;
    }
    case 3: {
        f32 t = 4 - frame->mTimer;
        out = 1.0f - (f32)pow(0.5, t);
        u8 a = 255.0f * (1.0f - frame->mTimer / 4.0f);
        text.a = a;
        color.a = a;
        white.a = a;
        break;
    }
    }
    f32 dir = angle;
    if (index & 1) {
        f32 base;
        if (index > 6) {
            base = 6.2831855f;
        } else if (index > 2) {
            base = 3.1415927f;
        } else {
            base = 0.0f;
        }
        f32 bend = acos(0.6363636255264282);
        f32 sign = (index & 3) == 3 ? -1.0f : 1.0f;
        dir = sign * bend + base;
    }
    f32 scale = frame->mScale[index];
    f32 inner = 0.9f * scale;
    f32 s = sin(dir);
    f32 x = frame->mX + out * (110.0f * s);
    f32 c = cos(dir);
    f32 y = frame->mY + out * (44.0f * c);
    f32 half = 0.5f * scale;
    f32 innerHalf = 0.5f * inner;
    f32 radius = frame->mRadius;
    f32 left = x - radius * half;
    f32 top = y - 32.0f * half;
    f32 innerTop = y - 32.0f * innerHalf;
    f32 innerLeft = x - radius * innerHalf;
    TexRect body;
    body.u0 = left + 16.0f * scale;
    body.v0 = top;
    body.u1 = body.u0 + scale * (radius - 32.0f);
    body.v1 = top + 32.0f * scale;
    TexRect innerBody;
    innerBody.u0 = innerLeft + 16.0f * inner;
    innerBody.v0 = innerTop;
    innerBody.u1 = innerBody.u0 + inner * (radius - 32.0f);
    innerBody.v1 = innerTop + 32.0f * inner;
    fn_8002F108();
    GXSetBlendMode(1, 4, 5, 0);
    GXSetTevColorIn(0, 0xF, 0xF, 0xF, 0xA);
    GXSetTevAlphaIn(0, 7, 5, 4, 7);
    GXSetChanMatColor(4, color);
    fn_8003040C(3, &sLeft, left, top, 900.0f, scale, scale);
    fn_80030388(&body, 3, &sMiddle, 900.0f);
    fn_8003040C(3, &sRight, body.u1, top, 900.0f, scale, scale);
    GXSetChanMatColor(4, white);
    fn_8003040C(3, &sLeft, innerLeft, innerTop, 900.0f, inner, inner);
    fn_80030388(&innerBody, 3, &sMiddle, 900.0f);
    fn_8003040C(3, &sRight, innerBody.u1, innerTop, 900.0f, inner, inner);
    const char* label = frame->mItems[index]->GetLabel(frame->mUser);
    s16 size = scale * frame->mFontSize;
    fn_8002FFD4();
    lbl_804D7CDC = size * 16;
    lbl_804D7CE6 = 2;
    GXSetChanMatColor(4, text);
    int w = fn_8002D72C(label);
    fn_8002DF28((int)(x - w / 2.0f), (int)(y - 0.5f * size), 0, label);
}

// How many slots apart two items are around the ring.
extern "C" u32 fn_80012DEC(u32 a, u32 b) {
    u32 d = labs(a - b);
    if (d > 4) {
        d = 8 - d;
    }
    return d;
}

MenuFrameRing::~MenuFrameRing() {}
