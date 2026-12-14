// main.dol 0x8000D380-0x8000D598: FrameNotice, a window with one line of
// text that closes itself after a while.
#include "game/main/Frame.h"

extern TextColor lbl_804D5C8C; // unk_8002D31C

FrameNotice::FrameNotice() {
    Init(320, 280, 0, 0, 0x24, 1);
    Reset();
}

void FrameNotice::Reset() {
    mTimer = 0;
    mText[0] = 0;
}

void FrameNotice::Update() {
    if (mTimer > 0) {
        mTimer--;
    }
}

void FrameNotice::Draw() {
    if (mTimer > 0) {
        BeginDraw();
        DrawText(8, 8, mText, lbl_804D5C8C, 0x14);
    }
}

FrameNotice::~FrameNotice() {}
