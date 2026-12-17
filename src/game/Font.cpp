// main.dol 0x8002D31C-0x8002E8E8: Font.cpp, text drawn with the boot ROM's
// Shift-JIS font (after the demo library's DEMOPuts: LoadSheet and
// DrawFontChar are near-copies). Positions are in 1/16 pixels. Some full-width
// symbols come from the game's own glyph textures instead of the ROM font
// (texture 11, 24x24 cells), and a second print routine draws every glyph
// from texture 12 (20x20 cells). Text can switch colours with 0xB0-0xBF bytes
// or "#nn". Its .rodata ends with the texture coordinate tables the menus and
// the RELs use. Names are guesses; the functions other code calls keep their
// fn_ names.

#include "libc/stdarg.h"

typedef f32 Mtx[3][4];

struct GXColor {
    u8 r, g, b, a;
};

struct GXTexObj {
    u32 dummy[8];
};

// A texture-coordinate rectangle.
struct TexRect {
    f32 u0, v0, u1, v1;
};

// From dolphin/os/OSFont.h.
struct OSFontHeader {
    /* 0x00 */ u16 fontType;
    /* 0x02 */ u16 firstChar;
    /* 0x04 */ u16 lastChar;
    /* 0x06 */ u16 invalChar;
    /* 0x08 */ u16 ascent;
    /* 0x0A */ u16 descent;
    /* 0x0C */ u16 width;
    /* 0x0E */ u16 leading;
    /* 0x10 */ u16 cellWidth;
    /* 0x12 */ u16 cellHeight;
    /* 0x14 */ u32 sheetSize;
    /* 0x18 */ u16 sheetFormat;
    /* 0x1A */ u16 sheetColumn;
    /* 0x1C */ u16 sheetRow;
    /* 0x1E */ u16 sheetWidth;
    /* 0x20 */ u16 sheetHeight;
    /* 0x22 */ u16 widthTable;
    /* 0x24 */ u32 sheetImage;
    /* 0x28 */ u32 sheetFullSize;
    /* 0x2C */ u8 c0, c1, c2, c3;
};

// A range of Shift-JIS codes drawn from one of the game's glyph textures.
struct GlyphRange {
    u16 first;
    u16 last;
    u16 index; // the first one's cell
};

extern "C" {
int vsnprintf(char* s, unsigned long n, const char* format, va_list arg);
void OSPanic(const char* file, int line, const char* msg, ...);
int OSInitFont(OSFontHeader* fontData);
char* OSGetFontTexture(const char* string, void** image, s32* x, s32* y, s32* width);

void PSMTXScale(Mtx m, f32 x, f32 y, f32 z);
void GXInitTexObj(GXTexObj* obj, void* image, u16 width, u16 height, int format, int wrapS,
                  int wrapT, u8 mipmap);
void GXInitTexObjLOD(GXTexObj* obj, int minFilter, int magFilter, f32 minLOD, f32 maxLOD,
                     f32 lodBias, u8 biasClamp, u8 edgeLOD, int maxAniso);
void GXLoadTexObj(GXTexObj* obj, int id);
void GXLoadTexMtxImm(Mtx m, u32 id, int type);
void* GXGetTexObjData(GXTexObj* obj);
void GXSetNumTexGens(u8 n);
void GXSetTexCoordGen2(int dst, int func, int src, u32 mtx, u8 normalize, u32 ptMtx);
void GXClearVtxDesc(void);
void GXSetVtxDesc(int attr, int type);
void GXSetVtxAttrFmt(int vtxfmt, int attr, int cnt, int type, u8 frac);
void GXSetNumChans(u8 n);
void GXSetChanCtrl(int chan, u8 enable, int amb, int mat, u32 lights, int diff, int attn);
void GXSetChanMatColor(int chan, GXColor color);
void GXSetNumTevStages(u8 n);
void GXSetTevOrder(int stage, int coord, int map, int color);
void GXSetTevOp(int stage, int mode);
void GXSetBlendMode(int type, int src, int dst, int op);
void GXBegin(int type, int vtxfmt, u16 nverts);

GXTexObj* fn_8002ED08(int texture); // textures_2d.cpp
void fn_8002FF78(void);             // draw_2d.cpp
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

// The text colours (0xB0-0xBF bytes or "#nn").
GXColor lbl_8016D330[14] = {
    {0x00, 0x00, 0x00, 0xFF}, {0xEB, 0xEB, 0xEB, 0xFF}, {0x8A, 0x29, 0x35, 0xFF},
    {0x33, 0x80, 0x33, 0xFF}, {0x80, 0x33, 0x80, 0xFF}, {0x80, 0x80, 0x80, 0xFF},
    {0xA1, 0xA1, 0x20, 0xFF}, {0x23, 0x8C, 0x8C, 0xFF}, {0x23, 0x23, 0x8C, 0xFF},
    {0x99, 0x20, 0x18, 0xFF}, {0xD2, 0x00, 0x00, 0xFF}, {0x64, 0x00, 0x00, 0xFF},
    {0x14, 0x35, 0xC8, 0xFF}, {0x00, 0x5A, 0x00, 0xFF},
};

GXColor lbl_804D5C88 = {0xEB, 0xEB, 0xEB, 0xFF}; // white
GXColor lbl_804D5C8C = {0x00, 0x00, 0x00, 0xFF}; // black
GXColor lbl_804D5C90 = {0xEB, 0x00, 0x00, 0xFF}; // red
GXColor lbl_804D5C94 = {0x20, 0xB4, 0xB4, 0xFF};
GXColor lbl_804D5C98 = {0x00, 0x00, 0xEB, 0xFF}; // blue
GXColor lbl_804D5C9C = {0xEB, 0x00, 0xEB, 0xFF}; // magenta
GXColor lbl_804D5CA0 = {0x00, 0xEB, 0xEB, 0xFF}; // cyan
GXColor lbl_804D5CA4 = {0x7F, 0x7F, 0x7F, 0xFF}; // grey
GXColor lbl_804D5CA8 = {0xDC, 0xA0, 0x14, 0xFF}; // orange
GXColor lbl_804D5CAC = {0x14, 0x37, 0xEB, 0xFF};

u8 lbl_8033E900[0x120F00] __attribute__((aligned(32)));

OSFontHeader* lbl_804D7CD8; // the ROM font
s16 lbl_804D7CDC;           // the glyph size (1/16 pixels)
s16 lbl_804D7CDE;
void* lbl_804D7CE0; // the sheet loaded last
s16 lbl_804D7CE4;   // the space taken off each glyph's advance (pixels)
s16 lbl_804D7CE6;   // the line spacing (1/16 pixels)

static inline bool IsLeadByte(u16 c) {
    return (c >= 0x81 && c <= 0x9F) || (c >= 0xE0 && c <= 0xEF) || c == 0xFD || c == 0xFE ||
           c >= 0x100;
}

extern "C" OSFontHeader* fn_8002D31C(void) {
    lbl_804D7CD8 = (OSFontHeader*)lbl_8033E900;
    if (!OSInitFont(lbl_804D7CD8)) {
        OSPanic("Font.cpp", 85, "ROM font is available in boot ROM ver 0.8 or later.");
    }
    lbl_804D7CDC = lbl_804D7CD8->cellWidth * 16;
    lbl_804D7CE4 = 2;
    lbl_804D7CE6 = 2;
    lbl_804D7CDE = -16;
    return lbl_804D7CD8;
}

static inline bool IsLeadByteI(u32 c) {
    return (c >= 0x81 && c <= 0x9F) || (c >= 0xE0 && c <= 0xEF) || c == 0xFD || c == 0xFE ||
           c >= 0x100;
}

static inline void FontVertex(s16 x, s16 y, s16 z, s16 s, s16 t) {
    GXWGFifo.s16 = x;
    GXWGFifo.s16 = y;
    GXWGFifo.s16 = z;
    GXWGFifo.s16 = s;
    GXWGFifo.s16 = t;
}

static inline void FontVertexI(int x, int y, int z, int s, int t) {
    GXWGFifo.s16 = x;
    GXWGFifo.s16 = y;
    GXWGFifo.s16 = z;
    GXWGFifo.s16 = s;
    GXWGFifo.s16 = t;
}

static inline bool IsLeadByte8(u8 c) {
    return (c >= 0x81 && c <= 0x9F) || (c >= 0xE0 && c <= 0xEF) || c == 0xFD || c == 0xFE ||
           c >= 0x100;
}

// LoadSheet
extern "C" void fn_8002D390(void* image, int mapID, int format) {
    Mtx mtx;
    GXTexObj texObj;

    if (lbl_804D7CE0 == image) {
        return;
    }
    lbl_804D7CE0 = image;
    GXInitTexObj(&texObj, image, lbl_804D7CD8->sheetWidth, lbl_804D7CD8->sheetHeight, format, 0, 0,
                 0);
    GXInitTexObjLOD(&texObj, 1, 1, 0.0f, 0.0f, 0.0f, 0, 0, 0);
    GXLoadTexObj(&texObj, mapID);
    PSMTXScale(mtx, 1.0f / lbl_804D7CD8->sheetWidth, 1.0f / lbl_804D7CD8->sheetHeight, 1.0f);
    GXLoadTexMtxImm(mtx, 30, 1);
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(0, 1, 4, 30, 0, 125);
}

// DrawFontChar
extern "C" void fn_8002D4A0(int x, int y, int z, int xChar, int yChar) {
    s16 posLeft = x;
    int cellWidth = lbl_804D7CD8->cellWidth;
    s16 size = lbl_804D7CDC + 32;
    s16 posRight = posLeft + lbl_804D7CDC;
    int posBottom;
    int posTop;
    posTop = (s16)(y - lbl_804D7CD8->ascent * size / cellWidth) + size;
    posBottom = (s16)(y + lbl_804D7CD8->descent * size / cellWidth) + size;
    s16 texBottom = yChar + lbl_804D7CD8->cellHeight;

    GXBegin(0x80, 0, 4);
    FontVertex(posLeft, posTop, z, xChar, yChar);
    FontVertex(posRight, posTop, z, xChar + cellWidth, yChar);
    FontVertex(posRight, posBottom, z, xChar + cellWidth, texBottom);
    FontVertex(posLeft, posBottom, z, xChar, texBottom);
}

extern "C" const char* fn_8002DD7C(const char* text, void** image, s32* x, s32* y, s32* width);

static inline void SetFontVtxFmt(void) {
    lbl_804D7CE0 = 0;
    GXClearVtxDesc();
    GXSetVtxDesc(9, 1);
    GXSetVtxDesc(13, 1);
    GXSetVtxAttrFmt(0, 9, 1, 3, 4);
    GXSetVtxAttrFmt(0, 13, 1, 3, 0);
}

// Draws one character code.
extern "C" void fn_8002D59C(s16 x, s16 y, s16 z, u16 code) {
    s32 width;
    void* image;
    s32 fx;
    s32 fy;
    int offset;

    if (lbl_804D7CD8 == 0) {
        return;
    }
    SetFontVtxFmt();
    fn_8002DD7C((const char*)&code, &image, &fx, &fy, &width);
    fn_8002D390(image, 0, lbl_804D7CD8->sheetFormat);
    if (code >= 0xFF) {
        f32 f = (f32)lbl_804D7CDC * (f32)(24 - width) / 2.0f / 24.0f;
        if (f > 0.0f) {
            offset = 0.5f + f;
        } else {
            offset = 0;
        }
        if (offset <= 0) {
            offset = 0;
        }
    } else {
        offset = 0;
    }
    fn_8002D4A0((s16)(x << 4) + offset, (s16)(y << 4), (s16)(z << 4), fx, fy);
}

// The width of the widest line, in pixels.
extern "C" int fn_8002D72C(const char* text) {
    int width = 0;
    int space;
    int maxWidth = 0;
    char c;

    while (*text != 0) {
        c = *text;
        if (c == '#') {
            text += 3;
            continue;
        }
        if (c == '\n') {
            if (width > maxWidth) {
                maxWidth = width;
            }
            width = 0;
            text++;
            continue;
        }
        space = lbl_804D7CE4;
        bool wide;
        if (IsLeadByte((u8)c)) {
            u16 code = ((u8)c << 8) + (u8)text[1];
            if (code == 0x81CE) {
                width += 0x30;
                text += 2;
                continue;
            }
            if (code >= 0x824F && code <= 0x8258) {
                space = 5;
            } else if (code == 0x815B || code == 0x8160) {
                u16 next = ((u8)text[2] << 8) + (u8)text[3];
                if (next == 0x815B || next == 0x8160) {
                    space = 5;
                }
            }
            wide = true;
        } else {
            wide = false;
        }
        if (!wide) {
            text++;
            width += (lbl_804D7CDC / 16 / 2 - space / 2) << 4;
        } else {
            text += 2;
            width += (lbl_804D7CDC / 16 - space) << 4;
        }
    }
    if (width > maxWidth) {
        maxWidth = width;
    }
    return (maxWidth + 15) / 16;
}

// The width of n full-width characters, in pixels.
extern "C" int fn_8002D8B0(int n) {
    return (n * ((lbl_804D7CDC / 16 - lbl_804D7CE4) << 4) + 15) / 16;
}

// The number of lines.
extern "C" int fn_8002D8DC(const char* text) {
    int lines = 1;

    while (*text != 0) {
        if (*text == '#') {
            text += 3;
        } else if (*text == '\n') {
            lines++;
            text++;
        } else if (!IsLeadByte((u8)*text)) {
            text++;
        } else {
            text += 2;
        }
    }
    return lines;
}

// The height of n lines, in pixels.
extern "C" int fn_8002D980(int lines) {
    if (lines <= 0) {
        return 0;
    }
    return lbl_804D7CDC / 16 * lines + lbl_804D7CE6 * (lines - 1);
}

// The height of the text, in pixels.
extern "C" int fn_8002D9B4(const char* text) {
    return fn_8002D980(fn_8002D8DC(text));
}

extern "C" void fn_8002E798(u16 color);

// Draws text; returns its width in pixels.
extern "C" int fn_8002D9D8(s16 x, int y, s16 z, const char* text) {
    s32 width;
    void* image;
    s32 fx;
    s32 fy;

    if (lbl_804D7CD8 == 0) {
        return 0;
    }
    SetFontVtxFmt();
    int advance = 0;
    s16 py = y << 4;
    s16 pz = z << 4;
    s16 px = x << 4;
    while (*text != 0) {
        if ((u8)*text >= 0xB0 && (u8)*text <= 0xBF) {
            fn_8002E798((u8)*text - 0xB0);
            text++;
            continue;
        }
        if (*text == '#') {
            if (text[1] >= '0' && text[1] <= '9') {
                u16 color = (u16)((u8)text[1] - '0') * 10;
                if (text[2] >= '0' && text[2] <= '9') {
                    fn_8002E798(color + (u16)((u8)text[2] - '0'));
                }
            }
            text += 3;
            continue;
        }
        if (*text == '\n') {
            advance = 0;
            text++;
            py += lbl_804D7CE6 + lbl_804D7CDC;
            continue;
        }
        int space = lbl_804D7CE4;
        u16 code;
        int narrow;
        if (IsLeadByte((u8)*text)) {
            code = ((u8)*text << 8) + (u8)text[1];
            if (code == 0x81CE) {
                advance += 0x30;
                text += 2;
                continue;
            }
            if (code >= 0x824F && code <= 0x8258) {
                space = 5;
            } else if (code == 0x815B || code == 0x8160) {
                u16 next = ((u8)text[2] << 8) + (u8)text[3];
                if (next == 0x815B || next == 0x8160) {
                    space = 5;
                }
            }
            narrow = 0;
        } else {
            code = (u8)*text;
            narrow = 1;
        }
        text = fn_8002DD7C(text, &image, &fx, &fy, &width);
        fn_8002D390(image, 0, lbl_804D7CD8->sheetFormat);
        int offset;
        if (narrow == 0) {
            f32 f = (f32)lbl_804D7CDC * (f32)(24 - width) / 2.0f / 24.0f;
            if (f > 0.0f) {
                offset = 0.5f + f;
            } else {
                offset = 0;
            }
            if (offset <= 0 || code == 0x8140) {
                offset = 0;
            }
        } else {
            offset = 0;
        }
        fn_8002D4A0(px + (offset + advance), py, pz, fx, fy);
        if (narrow == 1) {
            advance += (lbl_804D7CDC / 16 / 2 - space / 2) << 4;
        } else {
            advance += (lbl_804D7CDC / 16 - space) << 4;
        }
    }
    return (advance + 15) / 16;
}

// The glyph of the next character: the game's own for some symbols, else
// the ROM font's. Returns the character after it.
extern "C" const char* fn_8002DD7C(const char* text, void** image, s32* x, s32* y, s32* width) {
    GlyphRange ranges[4] = {
        {0x81DA, 0x81E8, 0x00},
        {0x81F0, 0x81F1, 0x0F},
        {0x81F5, 0x81F7, 0x11},
        {0, 0, 0},
    };
    const char c = *text;

    if (IsLeadByteI((u8)c)) {
        bool found = false;
        u16 code = ((u8)c << 8) + (u8)text[1];
        for (int i = 0; ranges[i].first != 0; i++) {
            if (code >= ranges[i].first && code <= ranges[i].last) {
                u16 cell = code + ranges[i].index - ranges[i].first;
                *image = GXGetTexObjData(fn_8002ED08(11));
                *x = (cell % 21) * 24 + 1;
                *y = (cell / 21) * 24 + 1;
                *width = 22;
                found = true;
                text += 2;
                break;
            }
        }
        if (!found) {
            text = OSGetFontTexture(text, image, x, y, width);
        }
    } else {
        text = OSGetFontTexture(text, image, x, y, width);
    }
    return text;
}

// DEMOPrintf
extern "C" int fn_8002DF28(s16 x, int y, s16 z, const char* format, ...) {
    va_list args;
    char buf[256];

    va_start(args, format);
    vsnprintf(buf, 256, format, args);
    va_end(args);
    buf[255] = 0;
    return fn_8002D9D8(x, y, z, buf);
}

// Draws a number in full-width digits, right-aligned at x. Returns its width.
extern "C" int fn_8002DFF0(s16 x, int y, int value) {
    bool negative = value < 0;
    int right = (s16)(-lbl_804D7CDC / 16 + 5) + x;
    char digit[3] = "\x82\x4F";
    s16 offset = 0;

    do {
        digit[1] = value % 10 + 0x4F;
        offset -= fn_8002DF28(offset + right, y, 0, digit);
        value /= 10;
    } while (value != 0);
    if (negative) {
        offset -= fn_8002DF28(offset + right, y, 0, "\x81\x7C");
    }
    return -offset;
}

// Sets the blend mode.
extern "C" void fn_8002E0D4(int mode) {
    switch (mode) {
    case 2:
        GXSetBlendMode(1, 1, 1, 0);
        break;
    case 1:
        GXSetBlendMode(1, 4, 5, 0);
        break;
    case 3:
        GXSetBlendMode(2, 0, 0, 12);
        break;
    case 0:
        GXSetBlendMode(1, 1, 0, 0);
        break;
    }
}

// DEMOInitCaption
extern "C" void fn_8002E174(int mode, int width, int height) {
    fn_8002FF78();
    GXSetNumChans(1);
    GXSetChanCtrl(4, 0, 0, 0, 0, 0, 2);
    GXSetNumTevStages(1);
    GXSetNumTexGens(0);
    GXSetTevOrder(0, 0, 0, 4);
    GXSetTevOp(0, 0);
    fn_8002E0D4(mode);
    GXSetChanMatColor(4, lbl_804D5C88);
}

extern "C" int fn_8002E2DC(s16 x, int y, s16 z, const char* text);

extern "C" int fn_8002E214(s16 x, int y, s16 z, const char* format, ...) {
    va_list args;
    char buf[256];

    va_start(args, format);
    vsnprintf(buf, 256, format, args);
    va_end(args);
    buf[255] = 0;
    return fn_8002E2DC(x, y, z, buf);
}

extern "C" const char* fn_8002E5A0(const char* text, void** image, s32* x, s32* y, s32* width);
extern "C" void fn_8002E4CC(int x, int y, int z, int xChar, int yChar);

// Draws text in the game's own font; returns its width in pixels.
extern "C" int fn_8002E2DC(s16 x, int y, s16 z, const char* text) {
    s32 width;
    void* image;
    s32 fx;
    s32 fy;

    if (lbl_804D7CD8 == 0) {
        return 0;
    }
    SetFontVtxFmt();
    int advance = 0;
    s16 py = y << 4;
    s16 pz = z << 4;
    s16 px = x << 4;
    while (*text != 0) {
        if (*text == '\n') {
            advance = 0;
            text++;
            py += lbl_804D7CE6 + lbl_804D7CDC;
            continue;
        }
        int narrow;
        if (IsLeadByte((u8)*text)) {
            narrow = 0;
        } else {
            narrow = 1;
        }
        text = fn_8002E5A0(text, &image, &fx, &fy, &width);
        fn_8002D390(image, 0, 2);
        fn_8002E4CC(px + advance, py, pz, fx, fy);
        if (narrow == 1) {
            advance += (lbl_804D7CDC / 16 / 2) << 4;
        } else {
            advance += (lbl_804D7CDC / 16 - 2) << 4;
        }
    }
    return (advance + 15) / 16;
}

// DrawFontChar for the game's 20x20 glyphs.
extern "C" void fn_8002E4CC(int x, int y, int z, int xChar, int yChar) {
    s16 size = lbl_804D7CDC;
    s16 posLeft = x;
    s16 posRight = posLeft + size;
    int posTop;
    int posBottom;
    posBottom = (s16)(y + 0 * size / 20) + size;
    posTop = (s16)(y - 20 * size / 20) + size;

    GXBegin(0x80, 0, 4);
    FontVertex(posLeft, posTop, z, xChar, yChar);
    FontVertex(posRight, posTop, z, xChar + 20, yChar);
    FontVertex(posRight, posBottom, z, xChar + 20, yChar + 20);
    FontVertex(posLeft, posBottom, z, xChar, yChar + 20);
}

// The glyph of the next character in the game's font (texture 12).
// NONMATCHING: the original loads *text as a char and keeps (u8)c in its own
// register for both lead-byte tests, building the code from the raw char;
// ours folds (u8)c into the load. Not fixed by: u8/u32/const c, IsLeadByte8,
// "+" for "|", *text for c, other declaration orders. An identity wrapper
// around the first IsLeadByteI argument helps a little (not kept).
extern "C" const char* fn_8002E5A0(const char* text, void** image, s32* x, s32* y, s32* width) {
    GlyphRange ranges[9] = {
        {0x8140, 0x817E, 0x000}, {0x8180, 0x81AC, 0x03F}, {0x824F, 0x8258, 0x06C},
        {0x8260, 0x8279, 0x076}, {0x8281, 0x829A, 0x090}, {0x829F, 0x82F1, 0x0AA},
        {0x8340, 0x837E, 0x0FD}, {0x8380, 0x8396, 0x13C}, {0, 0, 0},
    };
    char c = *text;
    bool found = false;

    if (IsLeadByteI((u8)c)) {
        u16 code = ((u8)c << 8) | (u8)text[1];
        for (int i = 0; ranges[i].first != 0; i++) {
            if (code >= ranges[i].first && code <= ranges[i].last) {
                u16 cell = code + ranges[i].index - ranges[i].first;
                *image = GXGetTexObjData(fn_8002ED08(12));
                *x = (cell % 25) * 20 + 1;
                *y = (cell / 25) * 20 + 1;
                *width = 18;
                found = true;
                text += 2;
                break;
            }
        }
    }
    if (!found) {
        *image = GXGetTexObjData(fn_8002ED08(12));
        *x = 1;
        *y = 1;
        *width = 18;
        if (IsLeadByteI((u8)c)) {
            text += 2;
        } else {
            text += 1;
        }
    }
    return text;
}

// Sets the text colour.
extern "C" void fn_8002E798(u16 color) {
    if (color < 14) {
        GXSetChanMatColor(4, lbl_8016D330[color]);
    }
}

extern "C" GXColor fn_8002E7E0(u16 color) {
    if (color < 14) {
        return lbl_8016D330[color];
    }
    return lbl_804D5C88;
}

// Texture coordinate tables for the menus' and the RELs' sprites.
extern const TexRect lbl_800F4508 = {0.0f, 0.0f, 1.0f, 1.0f};
extern const TexRect lbl_800F4518 = {1.0f, 1.0f, 0.0f, 0.0f};
extern const TexRect lbl_800F4528 = {0.0f, 0.0f, 0.25f, 0.25f};
extern const TexRect lbl_800F4538 = {0.5f, 0.0f, 1.0f, 0.5f};
extern const TexRect lbl_800F4548 = {0.5f, 0.5f, 1.0f, 1.0f};
extern const TexRect lbl_800F4558 = {0.0f, 0.5f, 0.5f, 1.0f};
extern const TexRect lbl_800F4568 = {0.0f, 0.25f, 0.25f, 0.25f};
extern const TexRect lbl_800F4578 = {0.25f, 0.0f, 0.25f, 0.25f};
extern const TexRect lbl_800F4588 = {0.5f, 0.5f, 1.0f, 0.5f};
extern const TexRect lbl_800F4598 = {0.5f, 0.5f, 0.5f, 1.0f};
extern const TexRect lbl_800F45A8 = {0.125f, 0.28125f, 0.34375f, 0.375f};
extern const TexRect lbl_800F45B8 = {0.25f, 0.1875f, 0.3125f, 0.28125f};
extern const TexRect lbl_800F45C8 = {0.3125f, 0.1875f, 0.359375f, 0.28125f};
extern const TexRect lbl_800F45D8 = {0.359375f, 0.1875f, 0.40625f, 0.28125f};
extern const TexRect lbl_800F45E8 = {0.359375f, 0.1875f, 0.359375f, 0.28125f};
extern const TexRect lbl_800F45F8 = {0.359375f, 0.1875f, 0.359375f, 0.203125f};
extern const TexRect lbl_800F4608 = {0.359375f, 0.203125f, 0.359375f, 0.265625f};
extern const TexRect lbl_800F4618 = {0.359375f, 0.265625f, 0.359375f, 0.28125f};
extern const TexRect lbl_800F4628 = {0.3125f, 0.1875f, 0.359375f, 0.23046875f};
extern const TexRect lbl_800F4638 = {0.3125f, 0.23046875f, 0.359375f, 0.23828125f};
extern const TexRect lbl_800F4648 = {0.3125f, 0.23828125f, 0.359375f, 0.28125f};
extern const TexRect lbl_800F4658 = {0.359375f, 0.1875f, 0.40625f, 0.23046875f};
extern const TexRect lbl_800F4668 = {0.359375f, 0.23046875f, 0.40625f, 0.23828125f};
extern const TexRect lbl_800F4678 = {0.359375f, 0.23828125f, 0.40625f, 0.28125f};
extern const TexRect lbl_800F4688 = {0.5625f, 0.0f, 0.65625f, 0.08984375f};
extern const TexRect lbl_800F4698 = {0.65625f, 0.0f, 0.6875f, 0.08984375f};
extern const TexRect lbl_800F46A8 = {0.6875f, 0.0f, 0.78125f, 0.08984375f};
extern const TexRect lbl_800F46B8 = {0.5625f, 0.1015625f, 0.65625f, 0.1171875f};
extern const TexRect lbl_800F46C8 = {0.6875f, 0.1015625f, 0.78125f, 0.1171875f};
extern const TexRect lbl_800F46D8 = {0.78125f, 0.00390625f, 0.875f, 0.25f};
extern const TexRect lbl_800F46E8 = {0.875f, 0.00390625f, 0.90625f, 0.25f};
extern const TexRect lbl_800F46F8 = {0.90625f, 0.00390625f, 1.0f, 0.25f};
extern const TexRect lbl_800F4708 = {0.5625f, 0.125f, 0.78125f, 0.1875f};
extern const TexRect lbl_800F4718 = {0.0f, 0.8125f, 0.46875f, 0.90625f};
extern const TexRect lbl_800F4728 = {0.0f, 0.90625f, 0.09375f, 1.0f};
extern const TexRect lbl_800F4738 = {0.09375f, 0.90625f, 0.1875f, 1.0f};
extern const TexRect lbl_800F4748 = {0.1875f, 0.90625f, 0.28125f, 1.0f};
extern const TexRect lbl_800F4758 = {0.28125f, 0.90625f, 0.375f, 1.0f};
extern const TexRect lbl_800F4768 = {0.375f, 0.90625f, 0.46875f, 1.0f};
extern const TexRect lbl_800F4778 = {0.46875f, 0.90625f, 0.5625f, 1.0f};
extern const TexRect lbl_800F4788 = {0.40625f, 0.1875f, 0.5f, 0.28125f};
extern const TexRect lbl_800F4798 = {0.5f, 0.1875f, 0.59375f, 0.28125f};
extern const TexRect lbl_800F47A8 = {0.78125f, 0.375f, 0.875f, 0.46875f};
extern const TexRect lbl_800F47B8 = {0.84375f, 0.46875f, 0.9375f, 0.5625f};
extern const TexRect lbl_800F47C8 = {0.59375f, 0.1875f, 0.6875f, 0.28125f};
extern const TexRect lbl_800F47D8 = {0.6875f, 0.1875f, 0.78125f, 0.28125f};
extern const TexRect lbl_800F47E8 = {0.65625f, 0.46875f, 0.75f, 0.5625f};
extern const TexRect lbl_800F47F8 = {0.75f, 0.46875f, 0.84375f, 0.5625f};
extern const TexRect lbl_800F4808 = {0.375f, 0.7265625f, 0.5f, 0.8046875f};
extern const TexRect lbl_800F4818[3] = {
    {0.6875f, 0.90625f, 0.8125f, 1.0f},
    {0.125f, 0.0f, 0.1875f, 0.0625f},
    {0.1875f, 0.0f, 0.25f, 0.0625f},
};
extern const TexRect lbl_800F4848[10] = {
    {0.0625f, 0.0625f, 0.125f, 0.125f},
    {0.125f, 0.0625f, 0.1875f, 0.125f},
    {0.1875f, 0.0625f, 0.25f, 0.125f},
    {0.0f, 0.125f, 0.0625f, 0.1875f},
    {0.0625f, 0.125f, 0.125f, 0.1875f},
    {0.125f, 0.125f, 0.1875f, 0.1875f},
    {0.1875f, 0.125f, 0.25f, 0.1875f},
    {0.0f, 0.1875f, 0.0625f, 0.25f},
    {0.0625f, 0.1875f, 0.125f, 0.25f},
    {0.125f, 0.1875f, 0.1875f, 0.25f},
};
extern const TexRect lbl_800F48E8 = {0.0f, 0.25f, 0.0625f, 0.3125f};
extern const TexRect lbl_800F48F8 = {0.0f, 0.3125f, 0.0625f, 0.375f};
extern const TexRect lbl_800F4908 = {0.0f, 0.28125f, 0.0625f, 0.34375f};
extern const TexRect lbl_800F4918 = {0.0625f, 0.28125f, 0.125f, 0.34375f};
extern const TexRect lbl_800F4928 = {0.0625f, 0.25f, 0.125f, 0.3125f};
extern const TexRect lbl_800F4938 = {0.0625f, 0.3125f, 0.125f, 0.375f};
extern const TexRect lbl_800F4948 = {0.25f, 0.0f, 0.46875f, 0.0625f};
extern const TexRect lbl_800F4958 = {0.25f, 0.0625f, 0.46875f, 0.125f};
extern const TexRect lbl_800F4968 = {0.25f, 0.125f, 0.265625f, 0.1875f};
extern const TexRect lbl_800F4978 = {0.29296875f, 0.125f, 0.30859375f, 0.1875f};
extern const TexRect lbl_800F4988 = {0.28125f, 0.125f, 0.28125f, 0.1875f};
extern const TexRect lbl_800F4998 = {0.34375f, 0.125f, 0.34375f, 0.1875f};
extern const TexRect lbl_800F49A8 = {0.40625f, 0.125f, 0.40625f, 0.1875f};
extern const TexRect lbl_800F49B8 = {0.46875f, 0.125f, 0.46875f, 0.1875f};
extern const TexRect lbl_800F49C8 = {0.53125f, 0.125f, 0.53125f, 0.1875f};
extern const TexRect lbl_800F49D8 = {0.46875f, 0.0f, 0.5625f, 0.09375f};
extern const TexRect lbl_800F49E8 = {0.0f, 0.5f, 0.03125f, 0.53125f};
extern const TexRect lbl_800F49F8 = {0.03125f, 0.5f, 0.0625f, 0.53125f};
extern const TexRect lbl_800F4A08 = {0.0f, 0.53125f, 0.03125f, 0.5625f};
extern const TexRect lbl_800F4A18 = {0.03125f, 0.53125f, 0.0625f, 0.5625f};
extern const TexRect lbl_800F4A28 = {0.03125f, 0.5f, 0.03125f, 0.53125f};
extern const TexRect lbl_800F4A38 = {0.03125f, 0.53125f, 0.03125f, 0.5625f};
extern const TexRect lbl_800F4A48 = {0.0f, 0.53125f, 0.03125f, 0.53125f};
extern const TexRect lbl_800F4A58 = {0.03125f, 0.53125f, 0.0625f, 0.53125f};
extern const TexRect lbl_800F4A68 = {0.3125f, 0.375f, 0.4375f, 0.46875f};
extern const TexRect lbl_800F4A78 = {0.03125f, 0.515625f, 0.03125f, 0.515625f};
extern const TexRect lbl_800F4A88 = {0.6875f, 0.46875f, 0.71875f, 0.5f};
extern const TexRect lbl_800F4A98 = {0.5f, 0.0f, 0.6875f, 0.15625f};
extern const TexRect lbl_800F4AA8 = {0.6875f, 0.0f, 0.875f, 0.1875f};
extern const TexRect lbl_800F4AB8 = {0.5f, 0.15625f, 0.6875f, 0.34375f};
extern const TexRect lbl_800F4AC8 = {0.125f, 0.0f, 0.25f, 0.125f};
extern const TexRect lbl_800F4AD8 = {0.125f, 0.25f, 0.25f, 0.375f};
extern const TexRect lbl_800F4AE8 = {0.125f, 0.125f, 0.25f, 0.25f};
extern const TexRect lbl_800F4AF8 = {0.0f, 0.0f, 0.125f, 0.125f};
extern const TexRect lbl_800F4B08 = {0.0f, 0.25f, 0.125f, 0.375f};
extern const TexRect lbl_800F4B18 = {0.0f, 0.125f, 0.125f, 0.25f};
extern const TexRect lbl_800F4B28 = {0.46875f, 0.28125f, 0.625f, 0.46875f};
extern const TexRect lbl_800F4B38 = {0.625f, 0.28125f, 0.78125f, 0.46875f};
extern const TexRect lbl_800F4B48 = {0.15625f, 0.46875f, 0.28125f, 0.59375f};
extern const TexRect lbl_800F4B58 = {0.28125f, 0.46875f, 0.40625f, 0.59375f};
extern const TexRect lbl_800F4B68 = {0.40625f, 0.46875f, 0.53125f, 0.59375f};
extern const TexRect lbl_800F4B78 = {0.53125f, 0.46875f, 0.65625f, 0.59375f};
extern const TexRect lbl_800F4B88 = {0.0625f, 0.5f, 0.15625f, 0.59375f};
extern const TexRect lbl_800F4B98 = {0.0f, 0.59375f, 0.09375f, 0.71875f};
extern const TexRect lbl_800F4BA8 = {0.09375f, 0.59375f, 0.21875f, 0.71875f};
extern const TexRect lbl_800F4BB8 = {0.5f, 0.71875f, 0.65625f, 0.875f};
extern const TexRect lbl_800F4BC8 = {0.65625f, 0.71875f, 0.8125f, 0.875f};
extern const TexRect lbl_800F4BD8 = {0.8125f, 0.71875f, 1.0f, 0.9375f};
