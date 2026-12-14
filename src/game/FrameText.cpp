// main.dol 0x8000B738-0x8000BF78: FrameText, a window showing a block of
// text, either of a fixed size or sized to fit its text.
#include "game/main/Frame.h"

extern "C" {
char* strcpy(char* dst, const char* src);
unsigned long strlen(const char* s);
void* memcpy(void* dst, const void* src, unsigned long n);

// Text measuring (Frame.cpp), in pixels at the given font size.
int fn_8000AE2C(const char* text);           // width of text
int fn_8000AE60(int cols, s16 size);         // width of cols characters
int fn_8000AED0(const char* text, s16 size); // height of text
// Word-wraps text into at most count lines of width characters; returns the
// line count, or a negative value when it does not fit.
int fn_8001B854(char** lines, int count, u32 width, const char* text);
}

extern TextColor lbl_804D5C8C; // unk_8002D31C

FrameText::FrameText(s16 x, s16 y, u16 width, u16 height, const char* text)
    : Frame(x, y, 0, width, height, 0) {
    mAutoSize = false;
    mWidth = width;
    mHeight = height;
    strcpy(mText, text);
}

FrameText::FrameText(s16 x, s16 y, int cols, const char* text) {
    int width = fn_8000AE60(cols, 20);
    int height = fn_8000AED0(text, 20);
    Init(x, y, 0, width, height, 0);
    mAutoSize = false;
    mWidth = width;
    mHeight = height;
    strcpy(mText, text);
}

FrameText::FrameText(s16 x, s16 y, int cols, int lines) {
    char buf[16];
    if (lines >= 9) {
        while (true) {}
    }
    int i = 0;
    if (lines >= 2) {
        for (i = 0; i < lines - 1; i++) {
            buf[i] = '\n';
        }
    }
    buf[i] = 0;
    int width = fn_8000AE60(cols, 20);
    int height = fn_8000AED0(buf, 20);
    Init(x, y, 0, width, height, 0);
    mAutoSize = false;
    mWidth = width;
    mHeight = height;
    mText[0] = 0;
}

FrameText::FrameText(s16 x, s16 y, const char* text) {
    Init(x, y, 0, fn_8000AE2C(text), fn_8000AED0(text, 20), 0);
    mAutoSize = true;
    strcpy(mText, text);
}

FrameText::FrameText(s16 x, s16 y, const char* text, int centered) {
    Init(x, y, 0, fn_8000AE2C(text), fn_8000AED0(text, 20), centered);
    mAutoSize = true;
    strcpy(mText, text);
}

FrameText::FrameText(const char* text) {
    Init(320, 240, 0, fn_8000AE2C(text), fn_8000AED0(text, 20), 1);
    mAutoSize = true;
    strcpy(mText, text);
}

// Really FrameText::SetText(const char*); the REL code names it
// Frame::SetCode(int).
void Frame::SetCode(int code) {
    FrameText* self = static_cast<FrameText*>(this);
    const char* text = (const char*)code;
    strcpy(self->mText, text);
    if (self->mAutoSize) {
        SetSize(fn_8000AE2C(text), fn_8000AED0(text, 20));
    }
}

void FrameText::SetWrappedText(const char* text, u32 width) {
    if (width > 60) {
        return;
    }
    char* lines[3];
    char work[3][60];
    char out[0x100];
    for (int i = 0; i < 3; i++) {
        lines[i] = work[i];
    }
    int count = fn_8001B854(lines, 3, width, text);
    if (count < 0) {
        count = 3;
    }
    out[0] = 0;
    u32 pos = 0;
    u8 more = false;
    for (int i = 0; i < count; i++) {
        u32 len = strlen(lines[i]);
        if (pos + (more ? 1 : 0) + len + 1 >= 0x100) {
            break;
        }
        if (more) {
            out[pos++] = '\n';
        }
        memcpy(out + pos, lines[i], len);
        pos += len;
        out[pos] = 0;
        more = true;
    }
    SetCode((int)out);
}

void FrameText::SetAutoSize(bool autoSize) {
    mAutoSize = autoSize;
    if (mAutoSize) {
        SetSize(fn_8000AE2C(mText), fn_8000AED0(mText, 20));
    } else {
        mWidth = mRight - mX;
        mHeight = mBottom - mY;
    }
}

void FrameText::Update() {
    if (!mAutoSize) {
        u16 width = fn_8000AE2C(mText);
        u16 height = fn_8000AED0(mText, 20);
        if (mWidth < width) {
            mRight = mX + width;
        }
        if (mHeight < height) {
            mBottom = mY + height;
        }
    }
}

void FrameText::Draw() {
    BeginDraw();
    DrawText(8, 8, mText, lbl_804D5C8C, 20);
}
