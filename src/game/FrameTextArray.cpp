// main.dol 0x8000C100-0x8000C408: FrameTextArray, a window listing lines of
// text, sized to fit them.
#include "game/main/Frame.h"

extern "C" unsigned long strlen(const char* s);
extern TextColor lbl_804D5C8C; // unk_8002D31C

FrameTextArray::FrameTextArray(s16 x, s16 y, const char** lines, int count) {
    Init(x, y, 0, 0, CalcHeight(), 0);
    SetLines(lines, count);
}

int FrameTextArray::CalcWidth(int length) {
    return length * 20 / 2 + 32;
}

int FrameTextArray::CalcHeight() {
    return mCount * 23 + 16;
}

void FrameTextArray::SetLines(const char** lines, int count) {
    mLines = lines;
    mCount = count;
    int width = 0;
    while (--count >= 0) {
        int length = strlen(lines[count]);
        if (length > width) {
            width = length;
        }
    }
    SetSize(CalcWidth(width), CalcHeight());
}

void FrameTextArray::Update() {}

void FrameTextArray::Draw() {
    BeginDraw();
    int step = (CalcHeight() - 16) / mCount;
    for (int i = 0; i < mCount; i++) {
        DrawText(16, i * step + 8, mLines[i], lbl_804D5C8C, 0x14);
    }
}

FrameTextArray::~FrameTextArray() {}
