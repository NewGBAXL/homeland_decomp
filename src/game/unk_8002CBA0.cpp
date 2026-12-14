// main.dol 0x8002CBA0-0x8002D31C: the loading screen: a progress text and
// three lamps that light up as the load advances. Names are guesses.
// NONMATCHING: fn_8002CC98 (~98%): same code, saved registers assigned in a
// different order (declaration-order permutations tried). Batch 60:
// autowrap --pairs found nothing; a 15-minute permuter run on an exact C++
// harness (TexRect with its operator=) found no zero.
#include "game/main/Frame.h"

// Texture coordinates of an icon in the 2D sheet.
struct TexRect {
    f32 u0;
    f32 v0;
    f32 u1;
    f32 v1;

    TexRect& operator=(const TexRect& o) {
        u0 = o.u0;
        v0 = o.v0;
        u1 = o.u1;
        v1 = o.v1;
        return *this;
    }
};

// An icon size.
struct IconSize {
    s16 w;
    s16 h;
};

// A screen position.
struct IconPos {
    s16 x;
    s16 y;
};

extern "C" {
char* strcpy(char* dst, const char* src);
void GXSetChanMatColor(u32 chan, TextColor color);
void GXSetTevOp(int stage, int mode);
// Text (Font.cpp).
int fn_8002D72C(const char* text); // width
void fn_8002DF28(s16 x, s16 y, int color, const char* format, ...);
void fn_8002E0D4(int a);
extern TextColor lbl_804D5C88;
extern s16 lbl_804D7CDC;
extern s16 lbl_804D7CE6;
// 2D drawing (unk_8002EF60).
void fn_8002F108();
void fn_8002FAA4(int a, int b, TextColor color);
void fn_8002FC38();
void fn_8002FC3C(const TexRect* texture, s16 x0, s16 y0, s16 x1, s16 y1, int flags);
void fn_8002FF78();
void fn_8002FFD4();

void fn_8002CBA0();
void fn_8002CC98(s16 x, s16 y);
int fn_8002D0C0();
void fn_8002D1E4(const char* text);
}

int GetModeIndex();

extern const char* const lbl_804D95EC; // unk_800215D0

// Icon texture coordinates (Font.cpp's .rodata).
extern const TexRect lbl_800F4B98;
extern const TexRect lbl_800F4BA8;
extern const TexRect lbl_800F4BB8;
extern const TexRect lbl_800F4BC8;
extern const TexRect lbl_800F4BD8;

// The total of each kind of load.
int lbl_8016D2D8[22] = {
    0,   0x20E, 0x20E, 0x1E0, 0x1E0, 0x20E, 0xFD,  0x1CB, 0x2E3, 0xFC, 0x105,
    0xFC, 0x1CB, 0x111, 0x135, 0x112, 0x110, 0x134, 0x110, 4,    9,     0x16,
};

int lbl_804D7CA0; // kind of load (0: none)
int lbl_804D7CA4; // done
int lbl_804D7CA8; // total
int lbl_804D7CAC; // limit of done (0: none)
int lbl_804D7CB0; // style
u8 lbl_804D7CB4;  // frame counter
char lbl_8033E854[0x8C];

extern "C" void fn_8002CBA0() {
    lbl_804D7CA0 = 0;
    lbl_804D7CA4 = 0;
    lbl_804D7CA8 = 0;
    lbl_804D7CAC = 0;
    fn_8002D1E4(lbl_804D95EC);
    lbl_804D7CB0 = 0;
    lbl_804D7CB4 = 0;
}

extern "C" void fn_8002CBE4() {
    lbl_804D7CB4++;
}

extern "C" void fn_8002CBF4() {
    if (lbl_804D7CA0 == 0) {
        return;
    }
    fn_8002FF78();
    fn_8002FFD4();
    TextColor color = lbl_804D5C88;
    lbl_804D7CDC = 0x140;
    lbl_804D7CE6 = 2;
    GXSetChanMatColor(4, color);
    fn_8002E0D4(0);
    int x = (640 - fn_8002D72C(lbl_8033E854)) / 2;
    fn_8002DF28(x, 0x140, 0, lbl_8033E854);
    fn_8002CC98(x, 0x166);
}

extern "C" void fn_8002CC98(s16 x, s16 y) {
    IconSize lamp = {24, 32};
    IconSize size0 = {32, 32};
    IconSize size1 = {40, 40};
    IconSize size1b = {40, 40};
    IconSize size2 = {48, 56};
    int i;
    s16 w2;
    s16 h2;
    int level;
    s16 h;
    s16 w;
    if (fn_8002D0C0() >= 100) {
        level = 3;
    } else {
        level = fn_8002D0C0() / 33;
        if (level >= 3) {
            level = 2;
        }
    }
    fn_8002FF78();
    fn_8002F108();
    GXSetTevOp(0, 3);
    TextColor white = {0xFF, 0xFF, 0xFF, 0xFF};
    TextColor grey = {0x40, 0x40, 0x40, 0xFF};
    TexRect rect;
    switch (lbl_804D7CB0) {
    case 0:
        rect = lbl_800F4BA8;
        w = size0.w;
        h = size0.h;
        break;
    case 1:
        rect = lbl_800F4BB8;
        w = size1.w;
        h = size1.h;
        break;
    case 2:
        rect = lbl_800F4BD8;
        w = size2.w;
        h = size2.h;
        break;
    }
    IconPos pos = {0, 0};
    pos.x = 272 - w;
    pos.y = y + (32 - h) / 2;
    fn_8002FAA4(1, 3, white);
    fn_8002FC3C(&rect, pos.x, pos.y, pos.x + w, pos.y + h, 0);
    fn_8002FC38();

    TexRect rect2;
    switch (lbl_804D7CB0) {
    case 0:
    case 2:
        rect2 = lbl_800F4BB8;
        w2 = size1.w;
        h2 = size1.h;
        break;
    case 1:
        rect2 = lbl_800F4BC8;
        w2 = size1b.w;
        h2 = size1b.h;
        break;
    }
    IconPos pos2 = {368, 0};
    pos2.y = y + (32 - h2) / 2;
    fn_8002FAA4(1, 3, white);
    fn_8002FC3C(&rect2, pos2.x, pos2.y, pos2.x + w2, pos2.y + h2, 0);
    fn_8002FC38();

    IconPos pos3 = {0, 0};
    pos3.x = 272 - lamp.w;
    pos3.y = y + (32 - lamp.h) / 2;
    for (i = 0; i < 3; i++) {
        u8 states[4][3] = {{1, 0, 0}, {1, 1, 0}, {1, 1, 1}, {2, 2, 2}};
        u8 state = lbl_804D7CA0 == 0x15 ? states[2][i] : states[level][i];
        switch (state) {
        case 0:
            fn_8002FAA4(1, 3, grey);
            break;
        case 1:
            if (lbl_804D7CB4 % 13 <= 10) {
                fn_8002FAA4(1, 3, white);
            } else {
                fn_8002FAA4(1, 3, grey);
            }
            break;
        case 2:
            fn_8002FAA4(1, 3, white);
            break;
        }
        int lx = 284 + i * 24;
        fn_8002FC3C(&lbl_800F4B98, lx, pos3.y, lx + lamp.w, pos3.y + lamp.h, 0);
        fn_8002FC38();
    }
}

// The load's progress in percent.
extern "C" int fn_8002D0C0() {
    f32 p = 1.0 + 100.0f * ((f32)lbl_804D7CA4 / (f32)lbl_804D7CA8);
    return (int)((int)p > 100 ? 100.0f : p);
}

// Starts a load of the given kind.
extern "C" void fn_8002D144(int kind) {
    fn_8002CBA0();
    lbl_804D7CA0 = kind;
    int total = lbl_8016D2D8[kind];
    lbl_804D7CAC = 0;
    lbl_804D7CA8 = total;
    if (kind == 0x15) {
        lbl_804D7CA4 = total;
    }
}

extern "C" void fn_8002D19C() {
    fn_8002CBA0();
}

extern "C" void fn_8002D1BC(int n) {
    lbl_804D7CA4 += n;
    if (lbl_804D7CAC > 0L && lbl_804D7CA4 > lbl_804D7CAC) {
        lbl_804D7CA4 = lbl_804D7CAC;
    }
}

extern "C" void fn_8002D1E4(const char* text) {
    strcpy(lbl_8033E854, text);
}

extern "C" void fn_8002D210(int style) {
    if (style != 2 || GetModeIndex() != 1) {
        lbl_804D7CB0 = style;
    }
}

