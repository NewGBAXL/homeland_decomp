// main.dol 0x800308CC-0x800317CC: full-screen overlays (fades). Four layers,
// each drawn in one of three passes (its group), show a plain color, a fade
// to or from black or white, a fade between two colors, an iris wipe through
// a texture, or the black "special" fade of layer 0. Names are guesses; the
// functions other code calls keep their fn_ names.

typedef f32 Mtx[3][4];

// A plain color (copied by words where aligned).
struct RGBA {
    u8 r, g, b, a;
};

// The layers' colors, copied member by member like Color (whose implicit
// copy members would defer every function using them to the end of the
// TU).
struct LayerColor {
    LayerColor() {}
    LayerColor(const LayerColor& o) : r(o.r), g(o.g), b(o.b), a(o.a) {}
    LayerColor& operator=(const LayerColor& o) {
        r = o.r;
        g = o.g;
        b = o.b;
        a = o.a;
        return *this;
    }

    u8 r, g, b, a;
};

#define AS_RGBA(c) (*(const RGBA*)&(c))
#define AS_LAYER(c) (*(const LayerColor*)&(c))

extern "C" {
double pow(double x, double y);

void PSMTXTrans(Mtx m, f32 x, f32 y, f32 z);
void PSMTXScale(Mtx m, f32 x, f32 y, f32 z);
void PSMTXConcat(const Mtx a, const Mtx b, Mtx ab);
void GXLoadTexMtxImm(const Mtx m, u32 id, u32 type);
void GXSetTexCoordGen2(u32 dst, u32 func, u32 src, u32 mtx, u8 normalize, u32 ptMtx);
void GXSetTevOp(int stage, int mode);
void GXSetZCompLoc(u8 beforeTex);
void GXSetAlphaCompare(int comp0, u8 ref0, int op, int comp1, u8 ref1);
void GXSetBlendMode(int type, int src, int dst, int op);

// Colour interpolation (color.cpp).
LayerColor fn_80007D08(LayerColor a, LayerColor b, f32 t);
// 2D drawing (draw_2d.cpp).
void fn_8002F108();
void fn_8002F36C();
void fn_8002F5A4(int a, int x0, int y0, int x1, int y1, const RGBA* color);
void fn_8002F934(int a, int x0, int y0, int x1, int y1, const RGBA* color, int texture);
void fn_8002FF78();

extern u8 lbl_804D75A0; // clear the EFB on copy (video.cpp)

void fn_800309F4(int i);
void fn_80030964(int i);
void fn_800309AC(int i);
void fn_80030C58(int i);
void fn_80030CA8(int i);
void fn_80030CE8(int i, int mode);
void fn_80030D6C(int i, LayerColor color);
void fn_80030E50(int i, s8 reverse, s16 duration);
void fn_80030F70(int i, s8 reverse, s16 duration);
void fn_80031268();

void fn_80030DA0(int i);
void fn_80030E80(int i);
void fn_80030FA0(int i);
void fn_800310FC(int i);
void fn_8003129C(int i);
void fn_80031440(int i);
void fn_800314A8(int i);
}

enum {
    LAYER_NONE,
    LAYER_BLACK,
    LAYER_WHITE,
    LAYER_COLOR,
    LAYER_FADE_BLACK, // to black (from black if reversed)
    LAYER_FADE_WHITE,
    LAYER_FADE_COLOR, // from mFrom to mTo
    LAYER_IRIS,
    LAYER_SPECIAL,
};

struct ScreenSize {
    ScreenSize& operator=(const ScreenSize& o) {
        mWidth = o.mWidth;
        mHeight = o.mHeight;
        return *this;
    }
    u16 mWidth;
    u16 mHeight;
};

// 0x2C bytes.
struct ScreenLayer {
    ScreenLayer() {}

    /* 0x00 */ int mType;
    /* 0x04 */ int mGroup; // the pass it is drawn in
    /* 0x08 */ int mTexture;
    /* 0x0C */ int mMode; // 1: additive
    /* 0x10 */ LayerColor mColor;
    /* 0x14 */ LayerColor mFrom;
    /* 0x18 */ LayerColor mTo;
    /* 0x1C */ ScreenSize mSize;
    /* 0x20 */ f32 mScale;
    /* 0x24 */ s16 mDuration;
    /* 0x26 */ s16 mFrame;
    /* 0x28 */ s8 mReverse;
};

typedef void (*LayerFunc)(int i);

static const int sIrisTextures[] = {6, 7, 8, 9};
static LayerFunc sDrawFuncs[] = {
    fn_80030DA0, fn_80030DA0, fn_80030DA0, fn_80030DA0, fn_80030DA0,
    fn_80030DA0, fn_80030DA0, fn_800314A8, fn_8003129C,
};
static LayerFunc sUpdateFuncs[] = {
    0, 0, 0, 0, fn_80030E80, fn_80030FA0, fn_800310FC, fn_80031440, 0,
};

// The REL code reads these by their addresses' names.
ScreenLayer lbl_804605AC[4];
s8 lbl_804D7D60; // layer 0's special fade was drawn this frame

extern "C" void fn_800308CC() {
    for (u32 i = 0; i < 4; i++) {
        lbl_804605AC[i].mGroup = 0;
        fn_800309F4(i);
    }
    lbl_804D7D60 = 0;
}

extern "C" void fn_80030934() {
}

extern "C" void fn_80030938() {
    fn_800309F4(1);
    fn_800309F4(3);
}

extern "C" void fn_80030964(int i) {
    lbl_804605AC[i].mType = LAYER_BLACK;
    lbl_804605AC[i].mMode = 0;
    lbl_804605AC[i].mColor = AS_LAYER(COLOR_BLACK);
}

extern "C" void fn_800309AC(int i) {
    lbl_804605AC[i].mType = LAYER_WHITE;
    lbl_804605AC[i].mMode = 0;
    lbl_804605AC[i].mColor = AS_LAYER(COLOR_WHITE);
}

extern "C" void fn_800309F4(int i) {
    lbl_804605AC[i].mType = LAYER_NONE;
    lbl_804605AC[i].mMode = 0;
    lbl_804605AC[i].mColor = AS_LAYER(COLOR_CLEAR);
}

// Fades the layer out (back from its color).
extern "C" void fn_80030A38(int i, s16 duration) {
    int type = lbl_804605AC[i].mType;
    if (type == LAYER_BLACK || type == LAYER_FADE_BLACK) {
        fn_80030E50(i, 1, duration);
    } else if (type == LAYER_WHITE || type == LAYER_FADE_WHITE) {
        fn_80030F70(i, 1, duration);
    } else {
        fn_80030E50(i, 1, duration);
    }
}

extern "C" void fn_80030AB0() {
    for (int i = 3; i >= 0; i--) {
        LayerFunc f = sUpdateFuncs[lbl_804605AC[i].mType];
        if (f) {
            f(i);
        }
    }
}

extern "C" void fn_80030B20() {
    for (int i = 3; i >= 0; i--) {
        if (lbl_804605AC[i].mGroup == 1) {
            fn_80030C58(i);
        }
    }
}

extern "C" void fn_80030B80() {
    for (int i = 3; i >= 0; i--) {
        if (lbl_804605AC[i].mGroup == 2) {
            fn_80030C58(i);
        }
    }
}

extern "C" void fn_80030BE0() {
    for (int i = 3; i >= 0; i--) {
        if (lbl_804605AC[i].mGroup == 0 && (!lbl_804D7D60 || lbl_804605AC[i].mType == LAYER_SPECIAL)) {
            fn_80030C58(i);
        }
    }
}

extern "C" void fn_80030C58(int i) {
    int type = lbl_804605AC[i].mType;
    if (!(type < 9)) {
        while (true) {}
    }
    sDrawFuncs[type](i);
}

extern "C" void fn_80030CA8(int i) {
    fn_8002FF78();
    fn_8002F36C();
    fn_8002F5A4(0, 0, 0, 640, 480, &AS_RGBA(COLOR_BLACK));
}

extern "C" void fn_80030CE8(int i, int mode) {
    lbl_804605AC[i].mType = LAYER_COLOR;
    lbl_804605AC[i].mMode = mode;
    lbl_804605AC[i].mColor = AS_LAYER(COLOR_BLACK);
}

// The layer's color (a copy on the stack; the original returns its address).
extern "C" LayerColor* fn_80030D2C(int i) {
    LayerColor color = lbl_804605AC[i].mColor;
    return &color;
}

extern "C" void fn_80030D6C(int i, LayerColor color) {
    lbl_804605AC[i].mColor = color;
}

extern "C" void fn_80030DA0(int i) {
    if (lbl_804605AC[i].mMode != 0 || lbl_804605AC[i].mColor.a != 0) {
        fn_8002FF78();
        fn_8002F36C();
        switch (lbl_804605AC[i].mMode) {
        case 1:
            GXSetBlendMode(1, 1, 1, 0);
            break;
        case 0:
        default:
            break;
        }
        fn_8002F5A4(0, 0, 0, 640, 480, (RGBA*)&lbl_804605AC[i].mColor);
    }
}

extern "C" void fn_80030E50(int i, s8 reverse, s16 duration) {
    lbl_804605AC[i].mType = LAYER_FADE_BLACK;
    lbl_804605AC[i].mReverse = reverse;
    lbl_804605AC[i].mDuration = duration;
    lbl_804605AC[i].mFrame = 0;
    lbl_804605AC[i].mMode = 0;
}

extern "C" void fn_80030E80(int i) {
    ScreenLayer* layer = &lbl_804605AC[i];
    if (layer->mFrame >= layer->mDuration) {
        if (layer->mReverse) {
            fn_800309F4(i);
        } else {
            fn_80030964(i);
        }
    } else {
        f32 t = (f32)layer->mFrame / (f32)layer->mDuration;
        if (layer->mReverse) {
            t = 1.0f - t;
        }
        layer->mColor = AS_LAYER(COLOR_BLACK);
        layer->mColor.a = 255.0f * t;
    }
    layer->mFrame++;
}

extern "C" void fn_80030F70(int i, s8 reverse, s16 duration) {
    lbl_804605AC[i].mType = LAYER_FADE_WHITE;
    lbl_804605AC[i].mReverse = reverse;
    lbl_804605AC[i].mDuration = duration;
    lbl_804605AC[i].mFrame = 0;
    lbl_804605AC[i].mMode = 0;
}

extern "C" void fn_80030FA0(int i) {
    ScreenLayer* layer = &lbl_804605AC[i];
    if (layer->mFrame >= layer->mDuration) {
        if (layer->mReverse) {
            fn_800309F4(i);
        } else {
            fn_800309AC(i);
        }
    } else {
        f32 t = (f32)layer->mFrame / (f32)layer->mDuration;
        if (layer->mReverse) {
            t = 1.0f - t;
        }
        layer->mColor = AS_LAYER(COLOR_WHITE);
        layer->mColor.a = 255.0f * t;
    }
    layer->mFrame++;
}

extern "C" void fn_80031090(int i, LayerColor to, s16 duration) {
    lbl_804605AC[i].mType = LAYER_FADE_COLOR;
    lbl_804605AC[i].mDuration = duration;
    lbl_804605AC[i].mFrame = 0;
    lbl_804605AC[i].mFrom = lbl_804605AC[i].mColor;
    lbl_804605AC[i].mTo = to;
    lbl_804605AC[i].mMode = 0;
}

extern "C" void fn_800310FC(int i) {
    ScreenLayer* layer = &lbl_804605AC[i];
    if (layer->mFrame >= layer->mDuration) {
        fn_80030CE8(i, layer->mMode);
        fn_80030D6C(i, lbl_804605AC[i].mTo);
    } else {
        layer->mColor = fn_80007D08(layer->mFrom, layer->mTo, (f32)layer->mFrame / (f32)layer->mDuration);
    }
    layer->mFrame++;
}

// Starts the special fade (layer 0).
extern "C" void fn_80031240(s16 duration) {
    ScreenLayer* layer = &lbl_804605AC[0];
    layer->mType = LAYER_SPECIAL;
    layer->mReverse = 0;
    layer->mDuration = duration;
    layer->mFrame = 0;
    layer->mGroup = 0;
    lbl_804D75A0 = 0;
}

extern "C" void fn_80031268() {
    fn_80030964(0);
    lbl_804D75A0 = 1;
    lbl_804D7D60 = 0;
}

extern "C" void fn_8003129C(int i) {
    ScreenLayer* layer = &lbl_804605AC[i];
    if (i != 0) {
        while (true) {}
    }
    if (layer->mGroup != 0) {
        while (true) {}
    }
    RGBA color = AS_RGBA(COLOR_BLACK);
    f32 t = (f32)layer->mFrame / (f32)layer->mDuration;
    if (t >= 1.0f) {
        fn_80030CA8(i);
    } else if (!(t <= 0.0f)) {
        f32 step = 1.0f / (f32)layer->mDuration;
        color.a = 255.0f * (step / ((1.0f - t) + step));
        fn_8002FF78();
        fn_8002F36C();
        fn_8002F5A4(0, 0, 0, 640, 480, &color);
    }
    lbl_804D7D60 = 1;
    layer->mFrame++;
    if (layer->mFrame > layer->mDuration) {
        fn_80031268();
    }
}

// Starts an iris wipe through texture (of size size, at scale).
extern "C" void fn_800313DC(int i, s8 reverse, s16 duration, int texture, ScreenSize size, f32 scale) {
    if (size.mWidth > 640) {
        while (true) {}
    }
    if (size.mHeight > 480) {
        while (true) {}
    }
    lbl_804605AC[i].mType = LAYER_IRIS;
    lbl_804605AC[i].mReverse = reverse;
    lbl_804605AC[i].mDuration = duration;
    lbl_804605AC[i].mTexture = texture;
    lbl_804605AC[i].mScale = scale;
    lbl_804605AC[i].mSize = size;
    lbl_804605AC[i].mFrame = 0;
}

extern "C" void fn_80031440(int i) {
    ScreenLayer* layer = &lbl_804605AC[i];
    if (layer->mFrame >= layer->mDuration) {
        if (layer->mReverse) {
            fn_800309F4(i);
        } else {
            fn_80030964(i);
        }
    }
    layer->mFrame++;
}

extern "C" void fn_800314A8(int i) {
    ScreenLayer* layer = &lbl_804605AC[i];
    f32 t = (f32)layer->mFrame / (f32)layer->mDuration;
    if (layer->mReverse) {
        t = 1.0f - t;
    }
    if (t >= 1.0f) {
        fn_80030CA8(i);
        return;
    }
    if (t <= 0.0f) {
        return;
    }
    fn_8002FF78();
    fn_8002F108();
    f32 p = pow(1.0f - t, 2.0);
    f32 size = 0.5f * (layer->mScale * (960.0f * p));
    Mtx scale;
    Mtx m;
    PSMTXTrans(m, -(layer->mSize.mWidth - size) / 640.0f, -(layer->mSize.mHeight - size) / 480.0f, 0.0f);
    f32 k = 32.0f / size;
    PSMTXScale(scale, 10.0f * k, 7.5f * k, 1.0f);
    PSMTXConcat(scale, m, m);
    GXLoadTexMtxImm(m, 30, 1);
    GXSetTexCoordGen2(0, 1, 4, 30, 0, 125);
    GXSetTevOp(0, 0);
    GXSetZCompLoc(0);
    GXSetAlphaCompare(6, 0x80, 0, 7, 0);
    RGBA color = AS_RGBA(COLOR_BLACK);
    fn_8002F934(0, 0, 0, 640, 480, &color, sIrisTextures[layer->mTexture]);
    GXSetZCompLoc(1);
    GXSetAlphaCompare(7, 0, 0, 7, 0);
}
