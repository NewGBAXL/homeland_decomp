// main.dol 0x8000C408-0x8000D380: FrameSystemMessage, the message window at
// the bottom of the screen. It keeps up to 100 queued lines; the first
// mMaxLines are shown, each for mTimer frames (counting down once it has
// waited mDelay frames; -1 waits for a button). A line that times out
// scrolls up out of the window. A callback can wait for a button press.
// Names are guesses; the functions the RELs call keep their fn_ names.
// NONMATCHING: AddLine (epilogue scheduling only: the original keeps
// `addi r11,r1,32` right before _restgpr_28). Draw (99.8%): the original
// keeps the copy `k = index` (mr r26,r31 after li r31,0); ours folds it to
// li. Batch 60 tried k = 0, k = index = 0, k = row, k as int/u16/s8, index
// as int, other declaration orders, and autowrap --pairs.
#include "game/main/Frame.h"
#include "game/main/Pad.h"
#include "game/main/Sheet.h"

typedef void (*MessageCallback)(void* arg);

extern "C" {
void* memset(void* dst, int c, unsigned long n);
void* memcpy(void* dst, const void* src, unsigned long n);
char* strcpy(char* dst, const char* src);
char* strncpy(char* dst, const char* src, unsigned long n);
unsigned long strlen(const char* s);

void GXSetScissor(u32 left, u32 top, u32 width, u32 height);
void GXSetScissorBoxOffset(s32 x, s32 y);

// The scroll arrows (Frame.cpp; the color is by value there).
void fn_8000B338(s16 visible, s16 total, s16 top, u8 flag, const int* rect, const TextColor& color);
void fn_80021F5C(PlayerPad* pad);
// Text (unk_8002D31C).
TextColor fn_8002E7E0(u16 color);
// 2D drawing (unk_8002EFF4).
void fn_8002F108();
void fn_8002FAA4(int a, int b, TextColor color);
void fn_8002FC38();
void fn_8002FC3C(u8* texture, s16 x0, s16 y0, s16 x1, s16 y1, int flags);
void fn_8002FF78();

struct RenderMode {
    u32 mTvMode;
    u16 mFbWidth;
    u16 mEfbHeight;
    u8 _08[0x54 - 0x8];
};
extern RenderMode lbl_801ACACC;
extern volatile int lbl_804D6DA4; // offline (unk_80005D38)
struct ScreenLayer {
    int mType;
};
extern ScreenLayer lbl_804605AC[]; // the screen layers (unk_800308CC)
extern u8 lbl_800F47C8[]; // the arrow icon
extern u8 lbl_800F4808[];
}

struct MessageLine {
    /* 0x00 */ char mText[0x66];
    /* 0x66 */ s16 mTimer;
    /* 0x68 */ s16 mDelay;
    /* 0x6A */ u16 mColor;
};

class FrameSystemMessage : public Frame {
public:
    FrameSystemMessage(s16 lines, u8 flag);
    virtual void Update();
    virtual void Draw();

    void AddLine(s16 len, const char* text, int color);
    void Compact();
    s16 CountShown();
    s16 CountQueued();

    // The line scrolls out of the window.
    void ScrollOut(MessageLine* line) {
        u16 color = line->mColor;
        mScroll = 20;
        strcpy(mScrollText, line->mText);
        mScrollColor = color;
    }

    /* 0x0018 */ s16 mMaxLines;
    /* 0x001A */ u8 mVisible;
    /* 0x001B */ u8 mAlwaysVisible;
    /* 0x001C */ u8 mFixedSize;
    /* 0x001D */ u8 _1D;
    /* 0x001E */ u8 mCount;
    /* 0x0020 */ int mWaitType;
    /* 0x0024 */ s16 mArrowTimer;
    /* 0x0026 */ s16 mArrowFrame;
    /* 0x0028 */ s16 mWaitTimer;
    /* 0x002A */ s8 mInputEnabled;
    /* 0x002C */ s16 mDuration;
    /* 0x002E */ s16 mDelay;
    /* 0x0030 */ int mScroll;
    /* 0x0034 */ char mScrollText[0x66];
    /* 0x009A */ u16 mScrollColor;
    /* 0x009C */ MessageLine mLines[100];
    /* 0x2ACC */ MessageCallback mCallback;
    /* 0x2AD0 */ void* mArg;
};

extern "C" {
void fn_8000C728(FrameSystemMessage* frame, const char* text, u8 log);
void fn_8000C750(FrameSystemMessage* frame, const char* text, u8 log);
int fn_8000C7D8(FrameSystemMessage* frame, const char* text, int color, u8 log);
void fn_8000C980(FrameSystemMessage* frame);
void fn_8000C9AC(FrameSystemMessage* frame, MessageCallback cb, void* arg, int type, s16 timer);
}

static inline int LinesHeight(int n) {
    return n * 20 + (n - 1) * 4 + 16;
}

static PlayerPad sPad = {0, {0, 0, 0, 0, 0, 0, 4}};

static const TextColor sWindowColor = {0xEB, 0xEB, 0xEB, 0xE6};

static inline bool IsLeadByte(u8 b) {
    u32 c = b;
    return (c >= 0x81 && c <= 0x9F) || (c >= 0xE0 && c <= 0xEF) || c == 0xFD || c == 0xFE ||
           c >= 0x100;
}

static inline bool IsFading() {
    int t = lbl_804605AC[0].mType;
    return (t == 8) | ((t == 4) | (t == 1));
}

inline u8 PadButton11Held(PlayerPad* pad) {
    return fn_80022DE0(pad) ? (lbl_8030A138[pad->mPort].mButtons >> 11) & 1 : 0;
}

FrameSystemMessage::FrameSystemMessage(s16 lines, u8 flag)
    : Frame(0x46, 0x1AC - lines * 20 + (lines - 1) * 4, 0, 500, lines * 20 + 16, 0) {
    if ((int)lines > 4) {
        mMaxLines = 4;
    } else {
        mMaxLines = lines;
    }
    static const u8 noFrame = 1;
    mFlags |= noFrame;
    mCount = 0;
    memset(mLines, 0, sizeof(mLines));
    mAlwaysVisible = flag;
    mFixedSize = 0;
    mCallback = 0;
    mArrowTimer = 6;
    mArrowFrame = 0;
    _1D = 0;
    mDuration = 120;
    _03 = 1;
    mDelay = 0;
    mWaitTimer = 0;
    mInputEnabled = 1;
}

void FrameSystemMessage::AddLine(s16 len, const char* text, int color) {
    Compact();
    if (mCount > 99) {
        mLines[0].mTimer = 0;
        Compact();
    }
    strncpy(mLines[mCount].mText, text, len);
    mLines[mCount].mText[len] = 0;
    mLines[mCount].mTimer = mDuration;
    mLines[mCount].mColor = color;
    mDuration = 120;
    mLines[mCount].mDelay = mDelay;
}

void FrameSystemMessage::Compact() {
    mCount = 0;
    bool found = false;
    for (int i = 0; i < 100; i++) {
        if (mLines[i].mTimer == 0) {
            found = true;
            bool moved = false;
            for (int j = i + 1; j < 100; j++) {
                if (mLines[j].mTimer != 0) {
                    memcpy(&mLines[i], &mLines[j], sizeof(MessageLine));
                    mLines[j].mTimer = 0;
                    moved = true;
                    mCount = j;
                    break;
                }
            }
            if (!moved) {
                mCount = i;
                break;
            }
        }
    }
    if (!found) {
        mCount = 100;
    }
}

extern "C" void fn_8000C728(FrameSystemMessage* frame, const char* text, u8 log) {
    fn_8000C7D8(frame, text, 0, log);
}

extern "C" void fn_8000C750(FrameSystemMessage* frame, const char* text, u8 log) {
    if (frame->CountQueued() >= 4) {
        frame->ScrollOut(&frame->mLines[0]);
        frame->mLines[0].mTimer = 0;
        frame->Compact();
    }
    fn_8000C7D8(frame, text, 0, log);
}

extern "C" int fn_8000C7D8(FrameSystemMessage* frame, const char* text, int color, u8 log) {
    s16 i;
    u16 len = strlen(text);
    if (log) {
        gSysMsgSheet.Load(len, text, color);
    }
    bool lead = false;
    i = 0;
    s16 count = 0;
    s16 start = 0;
    for (; i < len; i++) {
        u8 c = text[i];
        if (c == '\n') {
            frame->AddLine(count, text + start, color);
            start = i + 1;
            count = 0;
        } else {
            if (lead) {
                lead = false;
            } else if (IsLeadByte(c)) {
                lead = true;
            }
            count++;
            if (count >= 50) {
                if (lead) {
                    count--;
                    frame->AddLine(count, text + start, color);
                    start = i;
                    count = 1;
                } else {
                    frame->AddLine(count, text + start, color);
                    start = i + 1;
                    count = 0;
                }
            }
        }
    }
    if (count) {
        frame->AddLine(count, text + start, color);
    }
    frame->mDuration = 120;
    return 1;
}

extern "C" void fn_8000C980(FrameSystemMessage* frame) {
    for (int i = 0; i < 100; i++) {
        frame->mLines[i].mTimer = 0;
    }
    frame->mDelay = 0;
}

extern "C" void fn_8000C9AC(FrameSystemMessage* frame, MessageCallback cb, void* arg, int type,
                            s16 timer) {
    if (frame->mCallback) {
        while (true) {}
    }
    frame->mCallback = cb;
    frame->mArg = arg;
    frame->mArrowTimer = 6;
    frame->mArrowFrame = 0;
    frame->mWaitType = type;
    frame->mWaitTimer = timer;
}

s16 FrameSystemMessage::CountShown() {
    s16 n = 0;
    for (s16 i = 0; i < 5; i++) {
        if (mLines[i].mTimer != 0) {
            n++;
        }
    }
    return n;
}

s16 FrameSystemMessage::CountQueued() {
    s16 n = 0;
    for (s16 i = 0; i < 99; i++) {
        if (mLines[i].mTimer != 0) {
            n++;
        }
    }
    return n;
}

void FrameSystemMessage::Update() {
    bool busy = IsFading();
    if (!mInputEnabled) {
        busy = false;
    }
    if (mScroll != 0) {
        mScroll -= 2;
        if (mScroll <= 0) {
            mScroll = 0;
        }
    }
    if (mWaitTimer > 0) {
        mWaitTimer--;
    }
    s16 shown = 0;
    for (s16 i = 0; i < 5; i++) {
        if (mLines[i].mTimer == 0) {
            continue;
        }
        if (busy) {
            shown++;
            continue;
        }
        if (shown == 0 && !mAlwaysVisible && (!mCallback || mWaitType != 2)) {
            if (fn_80022DE0(&sPad) && PadButton11Held(&sPad) && mLines[i].mDelay == 0) {
                fn_80029D18(3);
                fn_80021F5C(&sPad);
                if (mLines[i].mTimer > 1 || mLines[i].mTimer == -1) {
                    if (mLines[i].mTimer == -1) {
                        for (int j = 0; j <= i; j++) {
                            mLines[i].mTimer = 0;
                        }
                    } else {
                        mLines[i].mTimer = 0;
                        ScrollOut(&mLines[i]);
                    }
                    Compact();
                }
            } else if (mLines[i].mTimer >= 0) {
                mLines[i].mTimer--;
                if (mLines[i].mTimer == 0) {
                    ScrollOut(&mLines[i]);
                    Compact();
                }
            }
        }
        if (mLines[i].mDelay > 0) {
            if (--mLines[i].mDelay == 0 && lbl_804D6DA4 != 0) {
                if (CountShown() < 4) {
                    mLines[i].mTimer = mDuration;
                } else {
                    mLines[i].mTimer = mDuration / 4;
                }
            }
        }
        if (mLines[i].mTimer < -1) {
            mLines[i].mTimer++;
        }
        if (mLines[i].mTimer != 0) {
            shown++;
        }
    }
    if (shown >= mMaxLines) {
        shown = mMaxLines;
    }
    if (!mAlwaysVisible) {
        if (shown == 0) {
            mVisible = 0;
        } else {
            mVisible = 1;
        }
    } else {
        mVisible = 1;
    }
    if (mCallback && mWaitTimer <= 0) {
        if (PadConfirmHeld(&sPad) || (mWaitType == 1 && PadCancelHeld(&sPad))) {
            fn_80029D18(3);
            fn_80021F5C(&sPad);
            mCallback(mArg);
            mCallback = 0;
        }
    }
}

void FrameSystemMessage::Draw() {
    s16 shown = 0;
    s16 y;
    s16 total;
    s16 visible = 0;
    s16 bottom;
    if (mVisible) {
        for (s16 i = 0; i < 100; i++) {
            if (mLines[i].mTimer != 0) {
                shown++;
            }
        }
        total = shown;
        if (shown >= mMaxLines) {
            shown = mMaxLines;
        }
        visible = shown;
        if (!mAlwaysVisible) {
            if (shown == 0) {
                mVisible = 0;
            } else {
                mVisible = 1;
                s16 scroll = shown == mMaxLines ? 0 : mScroll;
                if (mFixedSize) {
                    y = 0x150;
                    bottom = LinesHeight(mMaxLines);
                } else {
                    y = 0x1AC - shown * 20 - (shown - 1) * 4 - scroll;
                    bottom = LinesHeight(shown) + scroll;
                }
                Move(0x46, y);
                SetSize(500, bottom);
            }
        }
        bottom = y + shown * 20 + (shown - 1) * 4 + 16;
        BeginDraw();
        fn_8002FF78();
        GXSetScissor(mX, mY - 8, 500, bottom - y - 15 + (shown == mMaxLines ? 0 : mScroll));
        GXSetScissorBoxOffset(0, 0);
        if (mScroll != 0) {
            TextColor color = fn_8002E7E0(mScrollColor);
            DrawText(16, mScroll - 16, mScrollText, color, 20);
        }
        s16 k;
        s16 index = 0;
        s16 row = 0;
        for (k = index; k < 5; k++, index++) {
            if (index < 0) {
                index = 4;
            }
            if (mLines[index].mTimer != 0) {
                TextColor color = fn_8002E7E0(mLines[index].mColor);
                DrawText(16, mScroll + 8 + row * 24, mLines[index].mText, color, 20);
                row++;
            }
            if (row >= mMaxLines) {
                break;
            }
        }
    }
    GXSetScissor(0, 0, lbl_801ACACC.mFbWidth, lbl_801ACACC.mEfbHeight);
    if (((mCallback && mWaitType != 0) || mLines[0].mTimer <= -1 || mLines[0].mTimer > 0) &&
        (!mCallback || mWaitTimer <= 0) &&
        (mCallback || (mLines[0].mDelay <= 0 && (lbl_804D6DA4 != 0 || mLines[0].mTimer < 0) &&
                       mLines[0].mTimer >= -1))) {
        if (lbl_804D6DA4 == 0) {
            if (--mArrowTimer < 0) {
                mArrowTimer = 6;
                if (++mArrowFrame > 2) {
                    mArrowFrame = 0;
                }
            }
        } else {
            mArrowFrame = 0;
        }
        fn_8002F108();
        static const TextColor arrowColor = {0x80, 0x80, 0x80, 0xB4};
        fn_8002FAA4(1, 3, arrowColor);
        u16 x;
        if (mWaitType == 1) {
            x = 320;
        } else {
            x = 320;
        }
        if (lbl_804D6DA4) {
            fn_8002FC3C(lbl_800F4808, x - 16, mArrowFrame + 0x1AB, x + 16, mArrowFrame + 0x1BF, 0);
        } else {
            fn_8002FC3C(lbl_800F47C8, x - 18, mArrowFrame + 0x1AB, x + 18, mArrowFrame + 0x1C9, 0);
        }
        fn_8002FC38();
    }
    if (mVisible && visible > 0 && total > 4) {
        fn_8000B338(visible, total, 0, 0, &mX, sWindowColor);
    }
}
