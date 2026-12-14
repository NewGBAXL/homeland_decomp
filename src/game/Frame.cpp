// main.dol 0x8000A918-0x8000B738: Frame, the base of the UI windows (its
// set-up, destructor, heap and placement), and the window drawing helpers:
// text in a window, the window background (nine pieces around a shaded
// middle), a background scaled about its center and the scroll bar. Names
// are guesses; the functions other units call keep their fn_ names.
#include "game/main/Frame.h"

extern "C" {
long labs(long x);

// The frame manager (FrameManager.cpp).
void* fn_80009DEC(unsigned long size);
void fn_80009E24(void* p);
bool fn_8000A534(Frame* frame);
bool fn_8000A5EC(Frame* frame);

// Text (unk_8002D31C).
int fn_8002D72C(const char* text); // width
int fn_8002D8B0(int cols);         // width of cols characters
int fn_8002D980(int lines);        // height of lines lines
int fn_8002D9B4(const char* text); // height
void fn_8002DF28(s16 x, s16 y, s16 z, const char* format, ...);
extern s16 lbl_804D7CDC;
extern s16 lbl_804D7CE6;
// Window and icon textures (unk_8002D31C's .rodata).
extern u8 lbl_800F4508[];
extern u8 lbl_800F4528[];
extern u8 lbl_800F4538[];
extern u8 lbl_800F4548[];
extern u8 lbl_800F4558[];
extern u8 lbl_800F4568[];
extern u8 lbl_800F4578[];
extern u8 lbl_800F4588[];
extern u8 lbl_800F4598[];
extern u8 lbl_800F4788[]; // arrow up
extern u8 lbl_800F4798[]; // arrow down
extern u8 lbl_800F48E8[];
extern u8 lbl_800F48F8[];
extern u8 lbl_800F4908[];
extern u8 lbl_800F4918[];
extern u8 lbl_800F4928[];
extern u8 lbl_800F4938[];

// 2D drawing (unk_8002EFF4).
void fn_8002F108();
void fn_8002FAA4(int a, int b, TextColor color);
void fn_8002FC38();
void fn_8002FC3C(u8* texture, s16 x0, s16 y0, s16 x1, s16 y1, int flags);
void fn_8002FE90(u8* texture, s16 x0, s16 y0, s16 x1, s16 y1, int flags, f32 scale);
void fn_8002FF78();
void fn_8002FFD4();
void GXSetChanMatColor(u32 chan, TextColor color);

void fn_8000ABFC(int x, int y, int z, const char* text, TextColor color, int size);
int fn_8000AE2C(const char* text);
int fn_8000AED0(const char* text, int size);
void fn_8000AF08(int a, const TextColor& color, int style, const int* rect);
}

static inline void SetFontSize(s16 size) {
    lbl_804D7CDC = size << 4;
    lbl_804D7CE6 = 2;
}

static const TextColor sWindowColor = {0xEB, 0xEB, 0xEB, 0xE6};

void Frame::Init(s16 x, s16 y, s16 id, u16 width, u16 height, int centered) {
    if (centered == 1) {
        mX = x - width / 2;
        mY = y - height / 2;
    } else {
        mX = x;
        mY = y;
    }
    mRight = mX + width;
    mBottom = mY + height;
    mFlags = 0x80;
    fn_8000A534(this);
    m0 = id;
    _03 = 0;
}

// Centered on the screen.
extern "C" void fn_8000A9C4(Frame* frame, s16 id, u16 width, u16 height) {
    frame->Init(320, 240, id, width, height, 1);
}

Frame::~Frame() {
    fn_8000A5EC(this);
}

void* Frame::operator new(unsigned long size) {
    return fn_80009DEC(size);
}

void Frame::operator delete(void* p) {
    fn_80009E24(p);
}

void Frame::Move(s16 x, s16 y) {
    s16 width = mRight - mX;
    s16 height = mBottom - mY;
    int nx = mX = x;
    int ny = mY = y;
    mRight = nx + width;
    mBottom = ny + height;
}

// Centers the window horizontally.
extern "C" void fn_8000AAE0(Frame* frame) {
    s16 width = frame->mRight - frame->mX;
    frame->mX = 320 - width / 2;
    frame->mRight = frame->mX + width;
}

extern "C" void fn_8000AB10(Frame* frame, u16 width, u16 height) {
    frame->mX = -width / 2;
    frame->mY = -height / 2;
    frame->mRight = frame->mX + width;
    frame->mBottom = frame->mY + height;
}

void Frame::SetSize(u16 width, u16 height) {
    mRight = mX + width;
    mBottom = mY + height;
}

void Frame::BeginDraw() {
    fn_8002FF78();
    fn_8000AF08(0, sWindowColor, 0, &mX);
}

void Frame::DrawText(int x, int y, const char* text, TextColor color, int size) {
    fn_8000ABFC(mX + x, mY + y, m0, text, color, size);
}

extern "C" void fn_8000ABFC(int x, int y, int z, const char* text, TextColor color, int size) {
    fn_8002FFD4();
    GXSetChanMatColor(4, color);
    SetFontSize(size);
    fn_8002DF28(x, y, z, text);
}

// Draws text centered across the window.
extern "C" void fn_8000AC84(Frame* frame, int y, const char* text, TextColor color, int size) {
    SetFontSize(size);
    int width = labs(frame->mRight - frame->mX);
    int half = fn_8002D72C(text) / 2;
    frame->DrawText(width / 2 - half, y, text, color, size);
}

// Draws text in a window of its size centered at (x, y).
extern "C" void fn_8000AD28(int x, int y, const char* text, TextColor color, int size) {
    int width = fn_8000AE2C(text);
    int height = fn_8000AED0(text, 20);
    int rect[4];
    x -= width / 2;
    y -= height / 2;
    rect[0] = x;
    rect[1] = y;
    rect[2] = x + width;
    rect[3] = y + height;
    fn_8002FF78();
    fn_8002F108();
    fn_8000AF08(0, sWindowColor, 0, rect);
    fn_8000ABFC(x + 8, y + 8, 0, text, color, size);
}

extern "C" void fn_8000ADF0(const char* text, TextColor color, int size) {
    fn_8000AD28(320, 240, text, color, size);
}

// The window width for text.
extern "C" int fn_8000AE2C(const char* text) {
    SetFontSize(20);
    return fn_8002D72C(text) + 16;
}

extern "C" int fn_8000AE60(int cols, int size) {
    SetFontSize(size);
    return fn_8002D8B0(cols) + 16;
}

extern "C" int fn_8000AE98(int lines, int size) {
    SetFontSize(size);
    return fn_8002D980(lines) + 16;
}

// The window height for text.
extern "C" int fn_8000AED0(const char* text, int size) {
    SetFontSize(size);
    return fn_8002D9B4(text) + 16;
}

// Draws a window background over rect.
extern "C" void fn_8000AF08(int a, const TextColor& color, int style, const int* rect) {
    s16 y0 = rect[1];
    s16 y1 = rect[3];
    s16 x0 = rect[0];
    s16 x1 = rect[2];
    TextColor shade;
    f32 k = 0.7f;
    shade.r = color.r * k;
    shade.g = color.g * k;
    shade.b = color.b * k;
    shade.a = color.a * k;
    fn_8002FAA4(1, style, shade);
    fn_8002FE90(lbl_800F4508, x0 + 8, y0 + 8, x1 - 8, y1 - 8, a, 2.0f);
    fn_8002FC38();
    fn_8002FAA4(8, 2, shade);
    fn_8002FC3C(lbl_800F4528, x0, y0, x0 + 8, y0 + 8, a);
    fn_8002FC3C(lbl_800F4538, x1 - 8, y0, x1 + 8, y0 + 16, a);
    fn_8002FC3C(lbl_800F4558, x0, y1 - 8, x0 + 16, y1 + 8, a);
    fn_8002FC3C(lbl_800F4548, x1 - 8, y1 - 8, x1 + 8, y1 + 8, a);
    fn_8002FC3C(lbl_800F4578, x0 + 8, y0, x1 - 8, y0 + 8, a);
    fn_8002FC3C(lbl_800F4568, x0, y0 + 8, x0 + 8, y1 - 8, a);
    fn_8002FC3C(lbl_800F4598, x0 + 16, y1 - 8, x1 - 8, y1 + 8, a);
    fn_8002FC3C(lbl_800F4588, x1 - 8, y0 + 16, x1 + 8, y1 - 8, a);
    fn_8002FC38();
}

// Draws a window background over rect scaled by scale about its center
// (nothing while smaller than 16 pixels both ways).
extern "C" void fn_8000B180(int a, const TextColor& color, int style, const int* rect, f32 scale) {
    f32 width = scale * labs(rect[2] - rect[0]);
    f32 height = scale * labs(rect[3] - rect[1]);
    f32 cx = 0.5f * (rect[0] + rect[2]);
    f32 cy = 0.5f * (rect[1] + rect[3]);
    if (width >= 16.0f || height >= 16.0f) {
        if (width < 16.0f) {
            width = 16.0f;
        }
        if (height < 16.0f) {
            height = 16.0f;
        }
        int w = width;
        int h = height;
        int x = cx - 0.5f * width;
        int y = cy - 0.5f * height;
        int r[4];
        r[0] = x;
        r[1] = y;
        r[2] = x + w;
        r[3] = y + h;
        fn_8000AF08(a, color, style, r);
    }
}

// Draws a scroll bar along the right edge of rect: rows visible of total,
// from top.
extern "C" void fn_8000B338(s16 visible, s16 total, s16 top, u8 arrows, const int* rect, TextColor color) {
    int end;
    int left;
    int right;
    int y0;
    int len;
    int barTop;
    int barBottom;
    int style;
    right = rect[2] - 8;
    left = right - 16;
    end = top + visible;
    y0 = rect[1] + 8;
    len = rect[3] - rect[1] - 16;
    s16 count = total > (s16)end ? total : (s16)end;
    f32 n = count;
    f32 above = top / n;
    f32 below = (n - end) / n;
    barTop = (y0 + 16) + (len - 32) * above;
    barBottom = (rect[3] - 24) - (len - 32) * below;
    style = 6;
    if (arrows) {
        if (top != 0) {
            style = 7;
        }
        if (end < total) {
            style++;
        }
    }
    fn_8002F108();
    fn_8002FAA4(style, 3, color);
    fn_8002FC3C(lbl_800F48E8, left, y0, right, y0 + 16, 0);
    fn_8002FC3C(lbl_800F48F8, left, y0 + len - 16, right, y0 + len, 0);
    fn_8002FC3C(lbl_800F4908, left, y0 + 16, right, rect[3] - 16, 0);
    fn_8002FC3C(lbl_800F4918, left, barTop, right, barBottom, 0);
    fn_8002FC3C(lbl_800F4928, left, barTop - 16, right, barTop, 0);
    fn_8002FC3C(lbl_800F4938, left, barBottom, right, barBottom + 16, 0);
    if (arrows) {
        if (top != 0) {
            s16 x = rect[0] + (rect[2] - rect[0]) / 2 - 12;
            s16 y = rect[1] - 12;
            fn_8002FC3C(lbl_800F4788, x, y, x + 24, y + 24, 0);
        }
        if (end < total) {
            s16 x = rect[0] + (rect[2] - rect[0]) / 2 - 12;
            s16 y = rect[3] - 12;
            fn_8002FC3C(lbl_800F4798, x, y, x + 24, y + 24, 0);
        }
    }
    fn_8002FC38();
}
