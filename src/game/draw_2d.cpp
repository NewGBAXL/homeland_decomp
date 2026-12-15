// main.dol 0x8002EFF4-0x800308CC: 2D drawing on the GX FIFO. Sets up an
// orthographic screen projection (origin at the screen's centre, looked at
// from z = -100 with y down), switches between the vertex formats the menus
// use (textured, coloured, both), streams quads, lines and texture-mapped
// rectangles, and keeps the EFB clear colour. Its .rodata holds texture
// coordinate tables the menus and the RELs read by address. Names are
// guesses; the functions other code calls keep their fn_ names.

typedef f32 Mtx[3][4];
typedef f32 Mtx44[4][4];

struct GXColor {
    u8 r, g, b, a;
};

struct VecS {
    f32 x, y, z;
};

// A texture-coordinate rectangle.
struct TexRect {
    f32 u0, v0, u1, v1;
};

// A texture-coordinate rectangle and its size in pixels.
struct TexSprite {
    TexRect rect;
    u16 w, h;
};

// A pixel rectangle in a texture.
struct PixRect {
    int x0, y0, x1, y1;
};

struct GXTexObj;

struct GXRenderModeObj {
    /* 0x00 */ u32 viTVmode;
    /* 0x04 */ u16 fbWidth;
    /* 0x06 */ u16 efbHeight;
    /* 0x08 */ u16 xfbHeight;
    /* 0x0A */ u16 viXOrigin;
    /* 0x0C */ u16 viYOrigin;
    /* 0x0E */ u16 viWidth;
    /* 0x10 */ u16 viHeight;
    /* 0x14 */ u32 xFBmode;
    /* 0x18 */ u8 field_rendering;
    /* 0x19 */ u8 aa;
    /* 0x1A */ u8 sample_pattern[12][2];
    /* 0x32 */ u8 vfilter[7];
};

extern "C" {
long labs(long n);

void C_MTXOrtho(Mtx44 m, f32 t, f32 b, f32 l, f32 r, f32 n, f32 f);
void C_MTXLookAt(Mtx m, const VecS* camPos, const VecS* camUp, const VecS* target);

void GXClearVtxDesc(void);
void GXSetVtxDesc(int attr, int type);
void GXSetVtxAttrFmt(int vtxfmt, int attr, int cnt, int type, u8 frac);
void GXSetNumTexGens(u8 n);
void GXSetTexCoordGen2(int dst, int func, int src, u32 mtx, u8 normalize, u32 ptMtx);
void GXSetNumChans(u8 n);
void GXSetChanCtrl(int chan, u8 enable, int amb, int mat, u32 lights, int diff, int attn);
void GXSetChanMatColor(int chan, GXColor color);
void GXSetNumTevStages(u8 n);
void GXSetTevOrder(int stage, int coord, int map, int color);
void GXSetTevOp(int stage, int mode);
void GXSetBlendMode(int type, int src, int dst, int op);
void GXSetZMode(u8 compare, int func, u8 update);
void GXSetZCompLoc(u8 beforeTex);
void GXSetAlphaCompare(int comp0, u8 ref0, int op, int comp1, u8 ref1);
void GXSetCullMode(int mode);
void GXSetColorUpdate(u8 enable);
void GXSetAlphaUpdate(u8 enable);
void GXSetProjection(Mtx44 m, int type);
void GXLoadPosMtxImm(Mtx m, u32 id);
void GXSetCurrentMtx(u32 id);
void GXSetCopyClear(GXColor color, u32 z);
void GXBegin(int type, int vtxfmt, u16 nverts);
u16 GXGetTexObjWidth(const GXTexObj* obj);
u16 GXGetTexObjHeight(const GXTexObj* obj);

extern GXRenderModeObj lbl_801ACACC; // the render mode (video.cpp)

// Textures (textures_2d.cpp, Font.cpp).
void fn_8002E174(int a, int width, int height);
void fn_8002EC24(int texture);
GXTexObj* fn_8002ED08(int texture);
extern const TexRect lbl_800F4508; // the whole texture (Font.cpp)
}

typedef union {
    u8 u8;
    u16 u16;
    u32 u32;
    u64 u64;
    s8 s8;
    s16 s16;
    s32 s32;
    s64 s64;
    f32 f32;
    f64 f64;
} PPCWGPipe;

volatile PPCWGPipe GXWGFifo : 0xCC008000;

#define GX_FIFO_U16 GXWGFifo.u16
#define GX_FIFO_S16 GXWGFifo.s16
#define GX_FIFO_U32 GXWGFifo.u32
#define GX_FIFO_F32 GXWGFifo.f32

static inline void Pos3s16(s16 x, s16 y, s16 z) {
    GX_FIFO_S16 = x;
    GX_FIFO_S16 = y;
    GX_FIFO_S16 = z;
}

static inline void Pos3f32(f32 x, f32 y, f32 z) {
    GX_FIFO_F32 = x;
    GX_FIFO_F32 = y;
    GX_FIFO_F32 = z;
}

static inline void Color1u32(u32 c) {
    GX_FIFO_U32 = c;
}

static inline void TexCoord2f32(f32 s, f32 t) {
    GX_FIFO_F32 = s;
    GX_FIFO_F32 = t;
}

static inline void VertexT(s16 x, s16 y, s16 z, f32 s, f32 t) {
    Pos3s16(x, y, z);
    TexCoord2f32(s, t);
}

static inline void VertexTI(int x, int y, int z, f32 s, f32 t) {
    Pos3s16(x, y, z);
    TexCoord2f32(s, t);
}

static inline f32 Crop(f32 u0, f32 du, int w, int tw) {
    return u0 + w * du / tw;
}

static inline void VertexC(s16 x, s16 y, s16 z, u32 c) {
    Pos3s16(x, y, z);
    Color1u32(c);
}

static inline void VertexCI(int x, int y, int z, u32 c) {
    Pos3s16(x, y, z);
    Color1u32(c);
}


// Unused here; the REL code reads them by address.
extern const GXColor lbl_804D9948 = {0xF0, 0xEB, 0x0F, 0xFF};
extern const GXColor lbl_804D994C = {0xE1, 0x69, 0x00, 0xFF};

extern const TexRect lbl_800F4BE8 = {0.0f, 0.71875f, 0.34375f, 0.8125f};
extern const TexRect lbl_800F4BF8 = {0.0f, 0.0f, 1.0f, 0.5625f};
extern const TexRect lbl_800F4C08 = {0.0f, 0.5625f, 1.0f, 1.0f};
extern const TexRect lbl_800F4C18 = {1.0f, 1.0f, 0.0f, 0.5625f};
extern const TexRect lbl_800F4C28 = {1.0f, 0.5625f, 0.0f, 0.0f};
extern const TexSprite lbl_800F4C38 = {{0.25f, 0.0f, 0.43350f, 0.375f}, 0x30, 0x60};
extern const TexSprite lbl_800F4C4C = {{0.875f, 0.0f, 0.99600f, 0.375f}, 0x20, 0x60};
extern const TexSprite lbl_800F4C60 = {{0.25f, 0.375f, 0.5f, 0.5f}, 0x40, 0x20};
extern const TexSprite lbl_800F4C74 = {{0.5f, 0.375f, 0.25f, 0.5f}, 0x40, 0x20};
extern const TexSprite lbl_800F4C88 = {{0.4375f, 0.0f, 0.5f, 0.0625f}, 0x10, 0x10};
extern const TexSprite lbl_800F4C9C = {{0.4375f, 0.0625f, 0.5f, 0.125f}, 0x10, 0x10};
extern const TexSprite lbl_800F4CB0 = {{0.4375f, 0.125f, 0.5f, 0.1875f}, 0x10, 0x10};
extern const TexSprite lbl_800F4CC4 = {{0.4375f, 0.1875f, 0.5f, 0.25f}, 0x10, 0x10};
extern const TexSprite lbl_800F4CD8 = {{0.5f, 0.34375f, 0.6875f, 0.5f}, 0x30, 0x28};
extern const TexSprite lbl_800F4CEC = {{0.5f, 0.34375f, 0.6875f, 0.5f}, 0x37, 0x2E};
extern const TexSprite lbl_800F4D00 = {{0.6875f, 0.1875f, 0.78125f, 0.28125f}, 0x18, 0x18};
extern const TexSprite lbl_800F4D14 = {{0.6875f, 0.1875f, 0.78125f, 0.28125f}, 0x1C, 0x1C};
extern const TexSprite lbl_800F4D28 = {{0.6875f, 0.28125f, 0.78125f, 0.375f}, 0x18, 0x18};
extern const TexSprite lbl_800F4D3C = {{0.6875f, 0.28125f, 0.78125f, 0.375f}, 0x1C, 0x1C};
extern const TexSprite lbl_800F4D50 = {{0.78125f, 0.1875f, 0.875f, 0.28125f}, 0x18, 0x18};
extern const TexSprite lbl_800F4D64 = {{0.78125f, 0.1875f, 0.875f, 0.28125f}, 0x1C, 0x1C};
extern const TexSprite lbl_800F4D78 = {{0.78125f, 0.28125f, 0.875f, 0.375f}, 0x18, 0x18};
extern const TexSprite lbl_800F4D8C = {{0.78125f, 0.28125f, 0.875f, 0.375f}, 0x1C, 0x1C};
extern const TexRect lbl_800F4DA0 = {0.6875f, 0.375f, 0.78125f, 0.46875f};
extern const TexRect lbl_800F4DB0 = {0.5625f, 0.90625f, 0.6875f, 1.0f};

static VecS sCamPos = {320.0f, 240.0f, -100.0f};
static VecS sCamUp = {0.0f, -1.0f, 0.0f};
static VecS sCamTarget = {320.0f, 240.0f, 0.0f};

Mtx44 lbl_8046052C; // the screen projection
Mtx lbl_8046056C;   // the screen view

int lbl_804D7D30;     // the current vertex setup (0: none)
GXColor lbl_804D7D34; // the EFB clear colour
s8 lbl_804D7D38;      // the clear colour changed: fill the screen with it once

extern "C" void fn_8002EFF4(void) {
    C_MTXOrtho(lbl_8046052C, lbl_801ACACC.efbHeight / 2, -lbl_801ACACC.efbHeight / 2,
               -lbl_801ACACC.fbWidth / 2, lbl_801ACACC.fbWidth / 2, 10.0f, 1000.0f);
    C_MTXLookAt(lbl_8046056C, &sCamPos, &sCamUp, &sCamTarget);
    lbl_804D7D34.r = COLOR_BLACK.r;
    lbl_804D7D34.g = COLOR_BLACK.g;
    lbl_804D7D34.b = COLOR_BLACK.b;
    lbl_804D7D34.a = COLOR_BLACK.a;
    lbl_804D7D38 = 0;
    lbl_804D7D30 = 0;
}

// Textured quads tinted by the material colour.
extern "C" void fn_8002F108(void) {
    lbl_804D7D30 = 1;
    GXClearVtxDesc();
    GXSetVtxDesc(9, 1);
    GXSetVtxDesc(13, 1);
    GXSetVtxAttrFmt(0, 9, 1, 3, 0);
    GXSetVtxAttrFmt(0, 13, 1, 4, 0);
    GXSetVtxAttrFmt(1, 9, 1, 4, 0);
    GXSetVtxAttrFmt(1, 13, 1, 4, 0);
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(0, 1, 4, 60, 0, 125);
    GXSetNumChans(1);
    GXSetChanCtrl(4, 0, 0, 0, 0, 0, 2);
    GXSetNumTevStages(1);
    GXSetTevOrder(0, 0, 0, 4);
    GXSetTevOp(0, 1);
    GXSetBlendMode(1, 1, 5, 0);
}

// Textured quads modulated by the white material colour.
extern "C" void fn_8002F230(void) {
    lbl_804D7D30 = 2;
    GXClearVtxDesc();
    GXSetVtxDesc(9, 1);
    GXSetVtxDesc(13, 1);
    GXSetVtxAttrFmt(0, 9, 1, 3, 0);
    GXSetVtxAttrFmt(0, 13, 1, 4, 0);
    GXSetVtxAttrFmt(1, 9, 1, 4, 0);
    GXSetVtxAttrFmt(1, 13, 1, 4, 0);
    GXSetNumChans(1);
    GXSetChanCtrl(4, 0, 0, 0, 0, 0, 2);
    GXSetChanMatColor(4, *(const GXColor*)&COLOR_WHITE);
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(0, 1, 4, 60, 0, 125);
    GXSetNumTevStages(1);
    GXSetTevOrder(0, 0, 0, 4);
    GXSetTevOp(0, 0);
    GXSetBlendMode(1, 4, 5, 0);
}

// Vertex-coloured quads (3D positions).
extern "C" void fn_8002F36C(void) {
    lbl_804D7D30 = 3;
    GXSetZMode(1, 7, 0);
    GXClearVtxDesc();
    GXSetVtxDesc(9, 1);
    GXSetVtxDesc(11, 1);
    GXSetVtxAttrFmt(0, 9, 1, 3, 0);
    GXSetVtxAttrFmt(0, 11, 1, 5, 0);
    GXSetVtxAttrFmt(1, 9, 1, 4, 0);
    GXSetVtxAttrFmt(1, 11, 1, 5, 0);
    GXSetNumChans(1);
    GXSetChanCtrl(4, 0, 0, 1, 0, 0, 2);
    GXSetNumTexGens(0);
    GXSetNumTevStages(1);
    GXSetTevOrder(0, 0xFF, 0xFF, 4);
    GXSetTevOp(0, 4);
    GXSetBlendMode(1, 4, 5, 0);
}

// Vertex-coloured quads (2D positions), without the depth test.
extern "C" void fn_8002F488(void) {
    lbl_804D7D30 = 3;
    GXSetZMode(0, 7, 0);
    GXClearVtxDesc();
    GXSetVtxDesc(9, 1);
    GXSetVtxDesc(11, 1);
    GXSetVtxAttrFmt(0, 9, 0, 3, 0);
    GXSetVtxAttrFmt(0, 11, 1, 5, 0);
    GXSetVtxAttrFmt(1, 9, 0, 4, 0);
    GXSetVtxAttrFmt(1, 11, 1, 5, 0);
    GXSetNumChans(1);
    GXSetChanCtrl(4, 0, 0, 1, 0, 0, 2);
    GXSetNumTexGens(0);
    GXSetNumTevStages(1);
    GXSetTevOrder(0, 0xFF, 0xFF, 4);
    GXSetTevOp(0, 4);
    GXSetBlendMode(1, 4, 5, 0);
}

// A filled rectangle.
extern "C" void fn_8002F5A4(s16 x, s16 y, s16 z, u16 w, u16 h, const GXColor* color) {
    u32 c = (color->r << 24) | ((color->g << 16) & 0xFF0000) | ((color->b << 8) & 0xFF00) |
            (color->a & 0xFF);
    GXBegin(0x80, 0, 4);
    VertexCI(x, y, z, c);
    VertexCI(x + w, y, z, c);
    VertexCI(x + w, y + h, z, c);
    VertexCI(x, y + h, z, c);
}

// A filled rectangle with a border of the given width fading out.
extern "C" void fn_8002F674(s16 x, s16 y, s16 z, u16 w, u16 h, u16 border,
                            const GXColor* color) {
    u32 c = (color->r << 24) | ((color->g << 16) & 0xFF0000) | ((color->b << 8) & 0xFF00) |
            (color->a & 0xFF);
    u32 clear = (color->r << 24) | ((color->g << 16) & 0xFF0000) | ((color->b << 8) & 0xFF00);

    GXBegin(0x80, 0, 20);
    VertexCI(x, y, z, c);
    VertexCI(x + w, y, z, c);
    VertexCI(x + w, y + h, z, c);
    VertexCI(x, y + h, z, c);

    VertexCI(x, y - border, z, clear);
    VertexCI(x + w, y - border, z, clear);
    VertexCI(x + w, y, z, c);
    VertexCI(x, y, z, c);

    VertexCI(x, y + h, z, c);
    VertexCI(x + w, y + h, z, c);
    VertexCI(x + w, y + h + border, z, clear);
    VertexCI(x, y + h + border, z, clear);

    VertexCI(x - border, y, z, clear);
    VertexCI(x, y, z, c);
    VertexCI(x, y + h, z, c);
    VertexCI(x - border, y + h, z, clear);

    VertexCI(x + w, y, z, c);
    VertexCI(x + w + border, y, z, clear);
    VertexCI(x + w + border, y + h, z, clear);
    VertexCI(x + w, y + h, z, c);

    GXBegin(0x90, 0, 12);
    VertexCI(x, y - border, z, clear);
    VertexCI(x, y, z, c);
    VertexCI(x - border, y, z, clear);

    VertexCI(x + w, y - border, z, clear);
    VertexCI(x + w + border, y, z, clear);
    VertexCI(x + w, y, z, c);

    VertexCI(x + w, y + h, z, c);
    VertexCI(x + w + border, y + h, z, clear);
    VertexCI(x + w, y + h + border, z, clear);

    VertexCI(x - border, y + h, z, clear);
    VertexCI(x, y + h, z, c);
    VertexCI(x, y + h + border, z, clear);
}

extern "C" void fn_8002F9C4(int n, int texture);
extern "C" void fn_8002FC38(void);
extern "C" void fn_8002FC3C(const TexRect* uv, s16 x0, s16 y0, s16 x1, s16 y1, s16 z);

// A textured rectangle in the given colour.
extern "C" void fn_8002F934(s16 x, s16 y, s16 z, s16 w, s16 h, const GXColor* color,
                            int texture) {
    GXSetChanMatColor(4, *color);
    fn_8002F9C4(1, texture);
    fn_8002FC3C(&lbl_800F4508, x, y, x + w, y + h, z);
    fn_8002FC38();
}

extern "C" void fn_8002F9C4(int n, int texture) {
    GXSetBlendMode(1, 1, 5, 0);
    fn_8002EC24(texture);
    GXBegin(0x80, 0, n * 4);
}

extern "C" void fn_8002FA24(int n, int texture) {
    fn_8002EC24(texture);
    GXBegin(0x80, 0, n * 4);
}

extern "C" void fn_8002FA64(int n, int texture) {
    fn_8002EC24(texture);
    GXBegin(0x80, 1, n * 4);
}

extern "C" void fn_8002FAA4(int n, int texture, const GXColor* color) {
    GXSetChanMatColor(4, *color);
    GXSetBlendMode(1, 1, 5, 0);
    GXSetTevOp(0, 0);
    fn_8002EC24(texture);
    GXBegin(0x80, 0, n * 4);
}

extern "C" void fn_8002FB24(int n, int texture, const GXColor* color) {
    GXSetChanMatColor(4, *color);
    GXSetBlendMode(1, 4, 5, 0);
    GXSetTevOp(0, 0);
    fn_8002EC24(texture);
    GXBegin(0x80, 0, n * 4);
}

extern "C" void fn_8002FBA4(int texture, const GXColor* color) {
    GXSetChanMatColor(4, *color);
    GXSetTevOp(0, 0);
    GXSetBlendMode(1, 4, 5, 0);
    fn_8002EC24(texture);
}

extern "C" void fn_8002FC08(int n) {
    GXBegin(0x80, 0, n * 4);
}

extern "C" void fn_8002FC38(void) {
}

// One textured quad (integer positions).
extern "C" void fn_8002FC3C(const TexRect* uv, s16 x0, s16 y0, s16 x1, s16 y1, s16 z) {
    Pos3s16(x0, y0, z);
    TexCoord2f32(uv->u0, uv->v0);
    Pos3s16(x1, y0, z);
    TexCoord2f32(uv->u1, uv->v0);
    Pos3s16(x1, y1, z);
    TexCoord2f32(uv->u1, uv->v1);
    Pos3s16(x0, y1, z);
    TexCoord2f32(uv->u0, uv->v1);
}

// One textured quad (float positions).
extern "C" void fn_8002FCA4(const TexRect& uv, f32 x0, f32 y0, f32 x1, f32 y1, f32 z) {
    Pos3f32(x0, y0, z);
    TexCoord2f32(uv.u0, uv.v0);
    Pos3f32(x1, y0, z);
    TexCoord2f32(uv.u1, uv.v0);
    Pos3f32(x1, y1, z);
    TexCoord2f32(uv.u1, uv.v1);
    Pos3f32(x0, y1, z);
    TexCoord2f32(uv.u0, uv.v1);
}

// One textured quad showing the top-left w x h pixels of the rectangle (of
// a 256x256 texture), cropped rather than scaled.
extern "C" void fn_8002FD0C(const TexRect* uv, s16 x, s16 y, s16 w, s16 h, s16 z) {
    s16 tw;
    s16 th;
    int x1;
    int y1;
    tw = 256.0f * (uv->u1 - uv->u0);
    th = 256.0f * (uv->v1 - uv->v0);
    x1 = x + w;
    y1 = y + h;
    Pos3s16(x, y, z);
    TexCoord2f32(uv->u0, uv->v0);
    Pos3s16(x1, y, z);
    TexCoord2f32(uv->u0 + w * (uv->u1 - uv->u0) / tw, uv->v0);
    Pos3s16(x1, y1, z);
    TexCoord2f32(uv->u0 + w * (uv->u1 - uv->u0) / tw, uv->v0 + h * (uv->v1 - uv->v0) / th);
    Pos3s16(x, y1, z);
    TexCoord2f32(uv->u0, uv->v0 + h * (uv->v1 - uv->v0) / th);
}

// One quad with texture coordinates mapping the screen at the given scale.
extern "C" void fn_8002FE90(const TexRect* uv, s16 x0, s16 y0, s16 x1, s16 y1, s16 z,
                            f32 scale) {
    f32 sw = 640.0f / scale;
    f32 sh = 480.0f / scale;
    VertexTI(x0, y0, z, x0 / sw, y0 / sh);
    VertexTI(x1, y0, z, x1 / sw, y0 / sh);
    VertexTI(x1, y1, z, x1 / sw, y1 / sh);
    VertexTI(x0, y1, z, x0 / sw, y1 / sh);
}

// Switches to the screen projection.
extern "C" void fn_8002FF78(void) {
    GXSetProjection(lbl_8046052C, 1);
    GXLoadPosMtxImm(lbl_8046056C, 0);
    GXSetCurrentMtx(0);
    GXSetCullMode(0);
    GXSetZMode(0, 7, 0);
}

extern "C" void fn_8002FFD4(void) {
    fn_8002E174(1, 640, 480);
}

extern "C" void fn_80030000(int n) {
    GXBegin(0xA8, 0, n * 2);
}

extern "C" void fn_80030030(s16 x0, s16 y0, s16 z0, s16 x1, s16 y1, s16 z1, u32 color) {
    Pos3s16(x0, y0, z0);
    Color1u32(color);
    Pos3s16(x1, y1, z1);
    Color1u32(color);
}

extern "C" void fn_80030058(s16 x0, s16 y0, s16 z0, s16 x1, s16 y1, s16 z1,
                            const GXColor* color) {
    u32 c = (color->r << 24) | ((color->g << 16) & 0xFF0000) | ((color->b << 8) & 0xFF00) |
            (color->a & 0xFF);
    VertexCI(x0, y0, z0, c);
    VertexCI(x1, y1, z1, c);
}

// Fills the depth buffer with the far plane, leaving the colours alone.
extern "C" void fn_800300A0(void) {
    GXSetColorUpdate(0);
    GXSetAlphaUpdate(0);
    GXSetBlendMode(1, 4, 5, 0);
    GXSetZCompLoc(1);
    GXSetZMode(1, 7, 1);
    GXSetAlphaCompare(7, 0, 0, 7, 0);
    GXSetCullMode(0);
    GXClearVtxDesc();
    GXSetVtxDesc(9, 1);
    GXSetVtxAttrFmt(0, 9, 1, 4, 0);
    GXSetNumChans(1);
    GXSetChanCtrl(4, 0, 0, 0, 0, 0, 2);
    GXSetChanMatColor(4, *(const GXColor*)&COLOR_WHITE);
    GXSetNumTevStages(1);
    GXSetTevOrder(0, 0xFF, 0xFF, 4);
    GXSetTevOp(0, 4);
    GXBegin(0x80, 0, 4);
    Pos3f32(0.0f, 0.0f, 900.0f);
    Pos3f32(640.0f, 0.0f, 900.0f);
    Pos3f32(640.0f, 480.0f, 900.0f);
    Pos3f32(0.0f, 480.0f, 900.0f);
    GXSetColorUpdate(1);
    GXSetAlphaUpdate(1);
}

// The texture coordinates of a pixel rectangle.
extern "C" TexRect fn_80030228(int texture, const PixRect* rect) {
    GXTexObj* obj = fn_8002ED08(texture);
    f32 w = GXGetTexObjWidth(obj);
    f32 h = GXGetTexObjHeight(obj);
    TexRect uv = {0.0f, 0.0f, 0.0f, 0.0f};
    uv.u0 = rect->x0 / w;
    uv.v0 = rect->y0 / h;
    uv.u1 = rect->x1 / w;
    uv.v1 = rect->y1 / h;
    return uv;
}

// A pixel rectangle of a texture drawn into a screen rectangle.
extern "C" void fn_80030388(const TexRect* pos, int texture, const PixRect* rect, f32 z) {
    fn_8002FA64(1, texture);
    fn_8002FCA4(fn_80030228(texture, rect), pos->u0, pos->v0, pos->u1, pos->v1, z);
    fn_8002FC38();
}

// A pixel rectangle of a texture drawn at (x, y), scaled.
extern "C" void fn_8003040C(int texture, const PixRect* rect, f32 x, f32 y, f32 z, f32 sx,
                            f32 sy) {
    int h = labs(rect->y1 - rect->y0);
    int w = labs(rect->x1 - rect->x0);
    TexRect pos;
    pos.u0 = x;
    pos.v0 = y;
    pos.u1 = x + sx * w;
    pos.v1 = y + sy * h;
    fn_80030388(&pos, texture, rect, z);
}

// A pixel rectangle of a texture drawn at (x, y).
extern "C" void fn_8003052C(int texture, const PixRect* rect, f32 x, f32 y, f32 z) {
    int h = labs(rect->y1 - rect->y0);
    int w = labs(rect->x1 - rect->x0);
    TexRect pos;
    pos.u0 = x;
    pos.v0 = y;
    pos.u1 = x + w;
    pos.v1 = y + h;
    fn_80030388(&pos, texture, rect, z);
}

// A whole texture drawn at (x, y).
extern "C" void fn_8003061C(f32 x, f32 y, f32 z, int texture) {
    GXTexObj* obj = fn_8002ED08(texture);
    f32 w = GXGetTexObjWidth(obj);
    f32 h = GXGetTexObjHeight(obj);
    fn_8002FA64(1, texture);
    fn_8002FCA4(lbl_800F4508, x, y, x + w, y + h, z);
    fn_8002FC38();
}

// Sets the EFB clear colour; when it changed, fills the screen with it.
extern "C" void fn_80030724(u8 skip) {
    if (!skip) {
        if (lbl_804D7D38) {
            fn_8002FF78();
            fn_8002F36C();
            GXSetBlendMode(0, 4, 5, 0);
            fn_8002F5A4(0, 0, 900, 640, 480, &lbl_804D7D34);
            lbl_804D7D38 = 0;
        }
        GXSetCopyClear(lbl_804D7D34, 0xFFFFFF);
    }
}

extern "C" void fn_800307E0(u8 r, u8 g, u8 b, u8 a);

extern "C" void fn_800307AC(const GXColor* color) {
    fn_800307E0(color->r, color->g, color->b, color->a);
}

extern "C" void fn_800307E0(u8 r, u8 g, u8 b, u8 a) {
    lbl_804D7D34.r = r;
    lbl_804D7D34.g = g;
    lbl_804D7D34.b = b;
    lbl_804D7D34.a = a;
    lbl_804D7D38 = 1;
}
