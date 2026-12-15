// Screen effects (server unk_0A6020; the god view's icons): ten slots,
// each playing a sequence of sprite frames at a screen offset from a
// projected point, in one of three blend modes, on one of two layers.
// StartEffect fills the slots for one of eleven effects. The frame tables
// copy their sprites from main.dol's (draw_2d.cpp) at startup. Names are
// placeholders.
#include "types.h"

#include "game/common.h"

#define HANG() while (true) {}

// The host units' unreferenced file statics (as in SerLoaderLinear).
static u32 sRed = 0xA40025FF;
static u32 sYellow = 0xFFD63FFF;
static u32 sGreen = 0x67CC67FF;
static u8 sUnkC = 1;
static f64 sUnk10 = 3.0;
static f64 sUnk18 = 0.5;

struct GXColor {
    u8 r, g, b, a;
};

struct TexRect {
    f32 u0, v0, u1, v1;
};

// A sprite of the 2D texture (main.dol draw_2d.cpp).
struct TexSprite {
    TexRect rect;
    s16 w, h;
};

extern const TexSprite lbl_800F4C38, lbl_800F4C4C, lbl_800F4C60, lbl_800F4C74, lbl_800F4C88, lbl_800F4C9C,
    lbl_800F4CB0, lbl_800F4CC4, lbl_800F4CD8, lbl_800F4CEC, lbl_800F4D00, lbl_800F4D14, lbl_800F4D28,
    lbl_800F4D3C, lbl_800F4D50, lbl_800F4D64, lbl_800F4D78, lbl_800F4D8C;

// A frame: the sprite's offset from the effect's point and its alpha.
struct EffectFrame {
    s32 dx;
    s32 dy;
    TexSprite sprite;
    u8 alpha;
};

struct ScreenPos {
    s16 x, y;
};

// An effect slot (its ctor is ZoneSound115D38's ServerCell1C).
struct ServerCell1C {
    ServerCell1C();

    /* 0x00 */ const EffectFrame* mFrames;
    /* 0x04 */ ScreenPos mPos;
    /* 0x08 */ int mFrame; // 0: idle
    /* 0x0C */ u16 mCount;
    /* 0x0E */ GXColor mColor;
    /* 0x12 */ u8 m12;
    /* 0x14 */ int mBlend;
    /* 0x18 */ int mLayer;
};

extern "C" {
void GXSetBlendMode(int type, int src, int dst, int op);
void GXSetTevOrder(int stage, int coord, int map, int color);
void GXSetNumTevStages(int n);
void GXSetTevColorIn(int stage, int a, int b, int c, int d);
void GXSetTevAlphaIn(int stage, int a, int b, int c, int d);
void GXSetTevColorOp(int stage, int op, int bias, int scale, int clamp, int reg);
void GXSetTevAlphaOp(int stage, int op, int bias, int scale, int clamp, int reg);
void GXSetAlphaCompare(int comp0, int ref0, int op, int comp1, int ref1);
void GXSetTevColor(int reg, GXColor color);
void GXSetChanMatColor(int chan, GXColor color);
void fn_8002F108(void);
void fn_8002FF78(void);
void fn_8002F9C4(int n, int texture);
void fn_8002FC38(void);
void fn_8002FC3C(const TexRect* uv, s16 x0, s16 y0, s16 x1, s16 y1, s16 z);
void fn_4_A5CDC(const Vec2* world, ScreenPos* out); // the point on the screen
}

static EffectFrame sFramesA[30] = {
    {-24, -112, lbl_800F4C38, 0xFF},
    {-24, -112, lbl_800F4C38, 0xFF},
    {-16, -112, lbl_800F4C4C, 0xFF},
    {-16, -112, lbl_800F4C4C, 0xFF},
    {-24, -112, lbl_800F4C38, 0xFF},
    {-24, -112, lbl_800F4C38, 0xFF},
    {-16, -112, lbl_800F4C4C, 0xFF},
    {-16, -112, lbl_800F4C4C, 0xFF},
    {-24, -112, lbl_800F4C38, 0xFF},
    {-24, -112, lbl_800F4C38, 0xFF},
    {-24, -112, lbl_800F4C38, 0xFF},
    {-24, -112, lbl_800F4C38, 0xFF},
    {-24, -112, lbl_800F4C38, 0xFF},
    {-24, -112, lbl_800F4C38, 0xFF},
    {-24, -112, lbl_800F4C38, 0xFF},
    {-24, -112, lbl_800F4C38, 0xFF},
    {-24, -112, lbl_800F4C38, 0xFF},
    {-24, -112, lbl_800F4C38, 0xFF},
    {-24, -112, lbl_800F4C38, 0xEA},
    {-24, -112, lbl_800F4C38, 0xD5},
    {-24, -112, lbl_800F4C38, 0xBF},
    {-24, -112, lbl_800F4C38, 0xAA},
    {-24, -112, lbl_800F4C38, 0x95},
    {-24, -112, lbl_800F4C38, 0x80},
    {-24, -112, lbl_800F4C38, 0x6A},
    {-24, -112, lbl_800F4C38, 0x55},
    {-24, -112, lbl_800F4C38, 0x40},
    {-24, -112, lbl_800F4C38, 0x2B},
    {-24, -112, lbl_800F4C38, 0x15},
    {-24, -112, lbl_800F4C38, 0x00},
};

static EffectFrame sFramesB[30] = {
    {-32, -18, lbl_800F4C60, 0x00},
    {-32, -18, lbl_800F4C60, 0x00},
    {-32, -18, lbl_800F4C60, 0xFF},
    {-32, -18, lbl_800F4C60, 0xFF},
    {-32, -18, lbl_800F4C74, 0xFF},
    {-32, -18, lbl_800F4C74, 0xFF},
    {-32, -18, lbl_800F4C60, 0xFF},
    {-32, -18, lbl_800F4C60, 0xFF},
    {-32, -18, lbl_800F4C74, 0xFF},
    {-32, -18, lbl_800F4C74, 0xFF},
    {-32, -18, lbl_800F4C60, 0xFF},
    {-32, -18, lbl_800F4C60, 0xFF},
    {-32, -18, lbl_800F4C74, 0xFF},
    {-32, -18, lbl_800F4C74, 0xFF},
    {-32, -18, lbl_800F4C60, 0xFF},
    {-32, -18, lbl_800F4C60, 0xFF},
    {-32, -18, lbl_800F4C74, 0xFF},
    {-32, -18, lbl_800F4C74, 0xFF},
    {-32, -18, lbl_800F4C60, 0xEA},
    {-32, -18, lbl_800F4C60, 0xD5},
    {-32, -18, lbl_800F4C74, 0xBF},
    {-32, -18, lbl_800F4C74, 0xAA},
    {-32, -18, lbl_800F4C60, 0x95},
    {-32, -18, lbl_800F4C60, 0x80},
    {-32, -18, lbl_800F4C74, 0x6A},
    {-32, -18, lbl_800F4C74, 0x55},
    {-32, -18, lbl_800F4C60, 0x40},
    {-32, -18, lbl_800F4C60, 0x2B},
    {-32, -18, lbl_800F4C74, 0x15},
    {-32, -18, lbl_800F4C74, 0x00},
};

static EffectFrame sFramesC[35] = {
    {0, 0, lbl_800F4C88, 0xFF},
    {0, -1, lbl_800F4C88, 0xFF},
    {0, -2, lbl_800F4C9C, 0xFF},
    {0, -3, lbl_800F4C9C, 0xFF},
    {0, -4, lbl_800F4CB0, 0xFF},
    {0, -5, lbl_800F4CB0, 0xFF},
    {0, -6, lbl_800F4CC4, 0xFF},
    {0, -7, lbl_800F4CC4, 0xFF},
    {0, -8, lbl_800F4C88, 0xFF},
    {0, -9, lbl_800F4C88, 0xFF},
    {0, -10, lbl_800F4C9C, 0xFF},
    {0, -11, lbl_800F4C9C, 0xFF},
    {0, -12, lbl_800F4CB0, 0xFF},
    {0, -13, lbl_800F4CB0, 0xFF},
    {0, -14, lbl_800F4CC4, 0xFF},
    {0, -15, lbl_800F4CC4, 0xFF},
    {0, -16, lbl_800F4C88, 0xFF},
    {0, -17, lbl_800F4C88, 0xFF},
    {0, -18, lbl_800F4C9C, 0xFF},
    {0, -19, lbl_800F4C9C, 0xFF},
    {0, -20, lbl_800F4CB0, 0xFF},
    {0, -21, lbl_800F4CB0, 0xFF},
    {0, -22, lbl_800F4CC4, 0xFF},
    {0, -23, lbl_800F4CC4, 0xFF},
    {0, -24, lbl_800F4C88, 0xFF},
    {0, -25, lbl_800F4C88, 0xFF},
    {0, -26, lbl_800F4C9C, 0xE6},
    {0, -27, lbl_800F4C9C, 0xCC},
    {0, -28, lbl_800F4CB0, 0xB3},
    {0, -29, lbl_800F4CB0, 0x99},
    {0, -30, lbl_800F4CC4, 0x80},
    {0, -31, lbl_800F4CC4, 0x66},
    {0, -32, lbl_800F4C88, 0x4D},
    {0, -32, lbl_800F4C88, 0x33},
    {0, -32, lbl_800F4C88, 0x1A},
};

static EffectFrame sFramesD[30] = {
    {-12, -20, lbl_800F4D00, 0xFF},
    {-12, -21, lbl_800F4D00, 0xFF},
    {-12, -12, lbl_800F4D00, 0xFF},
    {-12, -13, lbl_800F4D00, 0xFF},
    {-12, -14, lbl_800F4D00, 0xFF},
    {-12, -15, lbl_800F4D00, 0xFF},
    {-12, -16, lbl_800F4D00, 0xFF},
    {-12, -17, lbl_800F4D00, 0xFF},
    {-12, -18, lbl_800F4D00, 0xFF},
    {-12, -19, lbl_800F4D00, 0xFF},
    {-12, -20, lbl_800F4D00, 0xFF},
    {-12, -21, lbl_800F4D00, 0xFF},
    {-12, -22, lbl_800F4D00, 0xFF},
    {-12, -23, lbl_800F4D00, 0xFF},
    {-12, -24, lbl_800F4D00, 0xFF},
    {-12, -25, lbl_800F4D00, 0xFF},
    {-12, -26, lbl_800F4D00, 0xFF},
    {-12, -27, lbl_800F4D00, 0xFF},
    {-12, -28, lbl_800F4D00, 0xFF},
    {-12, -29, lbl_800F4D00, 0xFF},
    {-14, -32, lbl_800F4D14, 0xE6},
    {-14, -33, lbl_800F4D14, 0xCC},
    {-14, -34, lbl_800F4D14, 0xB3},
    {-14, -35, lbl_800F4D14, 0x99},
    {-14, -36, lbl_800F4D14, 0x80},
    {-14, -37, lbl_800F4D14, 0x66},
    {-14, -38, lbl_800F4D14, 0x4D},
    {-14, -39, lbl_800F4D14, 0x33},
    {-14, -40, lbl_800F4D14, 0x1A},
    {-14, -41, lbl_800F4D14, 0x00},
};

static EffectFrame sFramesE[30] = {
    {-12, -20, lbl_800F4D28, 0xFF},
    {-12, -21, lbl_800F4D28, 0xFF},
    {-12, -12, lbl_800F4D28, 0xFF},
    {-12, -13, lbl_800F4D28, 0xFF},
    {-12, -14, lbl_800F4D28, 0xFF},
    {-12, -15, lbl_800F4D28, 0xFF},
    {-12, -16, lbl_800F4D28, 0xFF},
    {-12, -17, lbl_800F4D28, 0xFF},
    {-12, -18, lbl_800F4D28, 0xFF},
    {-12, -19, lbl_800F4D28, 0xFF},
    {-12, -20, lbl_800F4D28, 0xFF},
    {-12, -21, lbl_800F4D28, 0xFF},
    {-12, -22, lbl_800F4D28, 0xFF},
    {-12, -23, lbl_800F4D28, 0xFF},
    {-12, -24, lbl_800F4D28, 0xFF},
    {-12, -25, lbl_800F4D28, 0xFF},
    {-12, -26, lbl_800F4D28, 0xFF},
    {-12, -27, lbl_800F4D28, 0xFF},
    {-12, -28, lbl_800F4D28, 0xFF},
    {-12, -29, lbl_800F4D28, 0xFF},
    {-14, -32, lbl_800F4D3C, 0xE6},
    {-14, -33, lbl_800F4D3C, 0xCC},
    {-14, -34, lbl_800F4D3C, 0xB3},
    {-14, -35, lbl_800F4D3C, 0x99},
    {-14, -36, lbl_800F4D3C, 0x80},
    {-14, -37, lbl_800F4D3C, 0x66},
    {-14, -38, lbl_800F4D3C, 0x4D},
    {-14, -39, lbl_800F4D3C, 0x33},
    {-14, -40, lbl_800F4D3C, 0x1A},
    {-14, -41, lbl_800F4D3C, 0x00},
};

static EffectFrame sFramesF[30] = {
    {-12, -20, lbl_800F4D50, 0xFF},
    {-12, -21, lbl_800F4D50, 0xFF},
    {-12, -12, lbl_800F4D50, 0xFF},
    {-12, -13, lbl_800F4D50, 0xFF},
    {-12, -14, lbl_800F4D50, 0xFF},
    {-12, -15, lbl_800F4D50, 0xFF},
    {-12, -16, lbl_800F4D50, 0xFF},
    {-12, -17, lbl_800F4D50, 0xFF},
    {-12, -18, lbl_800F4D50, 0xFF},
    {-12, -19, lbl_800F4D50, 0xFF},
    {-12, -20, lbl_800F4D50, 0xFF},
    {-12, -21, lbl_800F4D50, 0xFF},
    {-12, -22, lbl_800F4D50, 0xFF},
    {-12, -23, lbl_800F4D50, 0xFF},
    {-12, -24, lbl_800F4D50, 0xFF},
    {-12, -25, lbl_800F4D50, 0xFF},
    {-12, -26, lbl_800F4D50, 0xFF},
    {-12, -27, lbl_800F4D50, 0xFF},
    {-12, -28, lbl_800F4D50, 0xFF},
    {-12, -29, lbl_800F4D50, 0xFF},
    {-14, -32, lbl_800F4D64, 0xE6},
    {-14, -33, lbl_800F4D64, 0xCC},
    {-14, -34, lbl_800F4D64, 0xB3},
    {-14, -35, lbl_800F4D64, 0x99},
    {-14, -36, lbl_800F4D64, 0x80},
    {-14, -37, lbl_800F4D64, 0x66},
    {-14, -38, lbl_800F4D64, 0x4D},
    {-14, -39, lbl_800F4D64, 0x33},
    {-14, -40, lbl_800F4D64, 0x1A},
    {-14, -41, lbl_800F4D64, 0x00},
};

static EffectFrame sFramesG[30] = {
    {-12, -20, lbl_800F4D78, 0xFF},
    {-12, -21, lbl_800F4D78, 0xFF},
    {-12, -12, lbl_800F4D78, 0xFF},
    {-12, -13, lbl_800F4D78, 0xFF},
    {-12, -14, lbl_800F4D78, 0xFF},
    {-12, -15, lbl_800F4D78, 0xFF},
    {-12, -16, lbl_800F4D78, 0xFF},
    {-12, -17, lbl_800F4D78, 0xFF},
    {-12, -18, lbl_800F4D78, 0xFF},
    {-12, -19, lbl_800F4D78, 0xFF},
    {-12, -20, lbl_800F4D78, 0xFF},
    {-12, -21, lbl_800F4D78, 0xFF},
    {-12, -22, lbl_800F4D78, 0xFF},
    {-12, -23, lbl_800F4D78, 0xFF},
    {-12, -24, lbl_800F4D78, 0xFF},
    {-12, -25, lbl_800F4D78, 0xFF},
    {-12, -26, lbl_800F4D78, 0xFF},
    {-12, -27, lbl_800F4D78, 0xFF},
    {-12, -28, lbl_800F4D78, 0xFF},
    {-12, -29, lbl_800F4D78, 0xFF},
    {-14, -32, lbl_800F4D8C, 0xE6},
    {-14, -33, lbl_800F4D8C, 0xCC},
    {-14, -34, lbl_800F4D8C, 0xB3},
    {-14, -35, lbl_800F4D8C, 0x99},
    {-14, -36, lbl_800F4D8C, 0x80},
    {-14, -37, lbl_800F4D8C, 0x66},
    {-14, -38, lbl_800F4D8C, 0x4D},
    {-14, -39, lbl_800F4D8C, 0x33},
    {-14, -40, lbl_800F4D8C, 0x1A},
    {-14, -41, lbl_800F4D8C, 0x00},
};

static EffectFrame sFramesH[20] = {
    {-27, -50, lbl_800F4CEC, 0xFF},
    {-27, -50, lbl_800F4CEC, 0xFF},
    {-24, -44, lbl_800F4CD8, 0xFF},
    {-24, -44, lbl_800F4CD8, 0xFF},
    {-24, -44, lbl_800F4CD8, 0xFF},
    {-24, -44, lbl_800F4CD8, 0xFF},
    {-24, -44, lbl_800F4CD8, 0xFF},
    {-24, -44, lbl_800F4CD8, 0xFF},
    {-24, -44, lbl_800F4CD8, 0xFF},
    {-24, -44, lbl_800F4CD8, 0xFF},
    {-24, -44, lbl_800F4CD8, 0xFF},
    {-24, -44, lbl_800F4CD8, 0xFF},
    {-24, -44, lbl_800F4CD8, 0xFF},
    {-24, -44, lbl_800F4CD8, 0xFF},
    {-24, -44, lbl_800F4CD8, 0xFF},
    {-24, -44, lbl_800F4CD8, 0xFF},
    {-24, -44, lbl_800F4CD8, 0xFF},
    {-24, -44, lbl_800F4CD8, 0xFF},
    {-24, -44, lbl_800F4CD8, 0xAA},
    {-24, -44, lbl_800F4CD8, 0x55},
};

static ServerCell1C sSlots[10];
static Vec3 sOrigin; // the effects' point

void EffectStop(u32 slot);

void EffectStopAll() {
    for (int i = 0; i < 10; i++) {
        EffectStop(i);
    }
}

void EffectTick() {
    for (int i = 0; i < 10; i++) {
        if (sSlots[i].mFrames != 0) {
            sSlots[i].mFrame++;
        }
    }
}

// Draws the slots of a layer.
void EffectDraw(int layer) {
    GXColor color = {0, 0, 0, 0};
    fn_8002F108();
    fn_8002FF78();
    GXSetBlendMode(0, 4, 5, 0);
    for (int i = 0; i < 10; i++) {
        ServerCell1C* s = &sSlots[i];
        if (layer != s->mLayer) {
            continue;
        }
        int frame = s->mFrame;
        if (frame <= 0) {
            continue;
        }
        color = s->mColor;
        u8 invert;
        switch (s->mBlend) {
        case 0:
            GXSetTevOrder(0, 0, 0, 4);
            GXSetNumTevStages(1);
            GXSetTevColorIn(0, 0xF, 8, 3, 0xF);
            GXSetTevAlphaIn(0, 7, 1, 4, 7);
            GXSetTevColorOp(0, 0, 0, 0, 1, 0);
            GXSetTevAlphaOp(0, 0, 0, 0, 1, 0);
            GXSetAlphaCompare(7, 0, 0, 7, 0);
            invert = 0;
            break;
        case 1:
            GXSetTevOrder(0, 0, 0, 4);
            GXSetNumTevStages(1);
            GXSetTevColorIn(0, 8, 0xF, 3, 9);
            GXSetTevAlphaIn(0, 4, 7, 1, 4);
            GXSetTevColorOp(0, 1, 0, 0, 1, 0);
            GXSetTevAlphaOp(0, 1, 0, 0, 1, 0);
            GXSetAlphaCompare(7, 0, 0, 7, 0);
            invert = 0;
            break;
        case 2:
            GXSetTevOrder(0, 0, 0, 4);
            GXSetNumTevStages(1);
            GXSetTevColorIn(0, 8, 2, 3, 9);
            GXSetTevAlphaIn(0, 4, 7, 1, 4);
            GXSetTevColorOp(0, 1, 0, 0, 1, 0);
            GXSetTevAlphaOp(0, 1, 0, 0, 1, 0);
            GXSetAlphaCompare(7, 0, 0, 7, 0);
            invert = 0;
            break;
        }
        const EffectFrame* f = &s->mFrames[frame - 1];
        Vec2 world;
        world.x = sOrigin.x;
        world.y = sOrigin.y;
        ScreenPos p;
        fn_4_A5CDC(&world, &p);
        p.x += s->mPos.x;
        p.y += s->mPos.y;
        color.a = invert ? 0xFF - f->alpha : f->alpha;
        GXSetTevColor(1, color);
        GXSetChanMatColor(2, color);
        fn_8002F9C4(1, 0xF);
        int y = p.y + f->dy;
        int x = p.x + f->dx;
        fn_8002FC3C(&f->sprite.rect, x, y, f->sprite.w + x, f->sprite.h + y, 900);
        fn_8002FC38();
        if (frame >= s->mCount) {
            EffectStop(i);
        }
    }
}

void EffectStart(u32 slot, ScreenPos pos, const EffectFrame* frames, s16 count, GXColor color, int layer, s16 frame,
                 int blend) {
    if (slot >= 10) {
        HANG();
    }
    ServerCell1C* s = &sSlots[slot];
    s->mFrames = frames;
    s->mFrame = frame;
    s->mCount = count;
    s->mColor = color;
    s->m12 = 0;
    s->mBlend = blend;
    s->mLayer = layer;
    s->mPos = pos;
}

void EffectStop(u32 slot) {
    if (slot >= 10) {
        HANG();
    }
    sSlots[slot].mFrames = 0;
    sSlots[slot].mFrame = 0;
}

// Starts one of the eleven effects at a point.
void StartEffect(int kind, const Vec2* at) {
    if (kind >= 11) {
        HANG();
    }
    sOrigin.y = at->y;
    sOrigin.x = at->x;
    ScreenPos p;
    GXColor c = {0, 0, 0, 0};
    const EffectFrame* frames;
    switch (kind) {
    case 0:
    case 1:
    case 2:
        p.x = 0;
        p.y = 0;
        EffectStart(0, p, sFramesA, 30, c, 0, 0, 0);
        EffectStart(1, p, sFramesB, 30, c, 0, 0, 0);
        break;
    case 5:
        p.x = -10;
        p.y = -8;
        EffectStart(0, p, sFramesC, 35, c, 0, 0, 1);
        p.x = 6;
        p.y = -8;
        EffectStart(1, p, sFramesC, 35, c, 0, 4, 1);
        p.x = -4;
        p.y = -6;
        EffectStart(2, p, sFramesC, 35, c, 0, 8, 1);
        p.x = 10;
        p.y = -8;
        EffectStart(3, p, sFramesC, 35, c, 0, 12, 1);
        p.x = -12;
        p.y = -6;
        EffectStart(4, p, sFramesC, 35, c, 0, 16, 1);
        break;
    case 3:
        c.r = 0x50;
        c.g = 0x20;
        c.b = 0x50;
        p.x = -10;
        p.y = 0;
        EffectStart(0, p, sFramesC, 35, c, 0, 0, 2);
        p.x = 6;
        p.y = 0;
        EffectStart(1, p, sFramesC, 35, c, 0, 4, 2);
        p.x = -4;
        p.y = 2;
        EffectStart(2, p, sFramesC, 35, c, 0, 8, 2);
        p.x = 10;
        p.y = 0;
        EffectStart(3, p, sFramesC, 35, c, 0, 12, 2);
        p.x = -12;
        p.y = 2;
        EffectStart(4, p, sFramesC, 35, c, 0, 16, 2);
        break;
    case 4:
        c.r = 0x20;
        c.g = 0x50;
        c.b = 0x50;
        p.x = -10;
        p.y = 0;
        EffectStart(0, p, sFramesC, 35, c, 0, 0, 2);
        p.x = 6;
        p.y = 0;
        EffectStart(1, p, sFramesC, 35, c, 0, 4, 2);
        p.x = -4;
        p.y = 2;
        EffectStart(2, p, sFramesC, 35, c, 0, 8, 2);
        p.x = 10;
        p.y = 0;
        EffectStart(3, p, sFramesC, 35, c, 0, 12, 2);
        p.x = -12;
        p.y = 2;
        EffectStart(4, p, sFramesC, 35, c, 0, 16, 2);
        break;
    case 6:
        frames = sFramesD;
        goto stars;
    case 7:
        frames = sFramesE;
        goto stars;
    case 8:
        frames = sFramesF;
        goto stars;
    case 9:
        frames = sFramesG;
    stars:
        p.x = 6;
        p.y = -4;
        EffectStart(0, p, frames, 30, c, 1, 0, 0);
        p.x = -7;
        p.y = -4;
        EffectStart(1, p, frames, 30, c, 1, 5, 0);
        p.x = 2;
        p.y = -4;
        EffectStart(2, p, frames, 30, c, 1, 10, 0);
        p.x = -3;
        p.y = -4;
        EffectStart(3, p, frames, 30, c, 1, 15, 0);
        break;
    case 10:
        p.x = 0;
        p.y = 0;
        EffectStart(0, p, sFramesH, 20, c, 0, 0, 0);
        break;
    }
}
