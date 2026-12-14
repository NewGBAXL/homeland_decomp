// main.dol 0x8000D598-0x8000DAF0: the system message box, a window with a
// text that closes on a button press (type 0, with a blinking arrow), after
// a timeout (type 1) or when its owner closes it (type 2). A message only
// replaces one of lower or equal priority (3 never replaces 3). The REL
// sources call fn_8000D6F4 by address; other names are guesses.
#include "game/main/Frame.h"
#include "game/main/Pad.h"

typedef void (*MessageCallback)(void* arg);

extern "C" {
char* strcpy(char* dst, const char* src);
// Draws a window background (Frame.cpp).
void fn_8000AF08(int a, const TextColor& color, int style, const int* rect);
// Pad focus (unk_80021900).
void fn_80021F5C(PlayerPad* pad);
void fn_80022D50(PlayerPad* pad);
void fn_80022D90(PlayerPad* pad);
// Text (unk_8002D31C).
int fn_8002D72C(const char* text); // width
int fn_8002D8DC(const char* text); // line count
void fn_8002DF28(s16 x, s16 y, int color, const char* format, ...);
// 2D drawing (unk_8002EF60).
void fn_8002F108();
void fn_8002FAA4(int a, int b, TextColor color);
void fn_8002FC38();
void fn_8002FC3C(u8* texture, s16 x0, s16 y0, s16 x1, s16 y1, int flags);
void fn_8002FF78();
void fn_8002FFD4();
void GXSetChanMatColor(u32 chan, TextColor color);
extern TextColor lbl_804D5C8C; // unk_8002D31C
extern s16 lbl_804D7CDC;
extern s16 lbl_804D7CE6;
extern u8 lbl_800F47C8[]; // the arrow icon

void fn_8000D598();
void fn_8000D5B8(const char* text, int priority, int type, s16 timer, void* arg, MessageCallback cb);
void fn_8000D6C4(const char* text, int priority, void* arg, MessageCallback cb);
void fn_8000D6F4(const char* text, int priority, void* arg, MessageCallback cb);
void fn_8000D730(const char* text, int priority, s16 timer, void* arg, MessageCallback cb);
void fn_8000D768();
void fn_8000D818();
void fn_8000D984(int priority, u8 runCallback);
void fn_8000D9E4();
}

enum {
    TYPE_BUTTON,  // closes on any button
    TYPE_TIMEOUT, // closes when sTimer runs out
    TYPE_MANUAL,  // closed by its owner
};

static const TextColor sWindowColor = {0xEB, 0xEB, 0xEB, 0xE6};
static const TextColor sArrowColor = {0x80, 0x80, 0x80, 0x80};

static int sRect[4];
static char sText[0x104];
static PlayerPad sPad = {0, {0, 0, 0, 0, 0, 0, 5}};
static void* sArg;
static MessageCallback sCallback;
// Read by other units and the RELs (FrameNetWait), so global, under their
// address names.
s8 lbl_804D70B0; // a message is shown
long lbl_804D70B4; // its priority; long, not int: see fn_8000D5B8
static int sType;
static s16 sTimer; // the timeout, or the arrow's animation frame

static inline void SetTextSize(s16 size) {
    lbl_804D7CDC = size << 4;
    lbl_804D7CE6 = 2;
}

// The text colour; a by-value argument built inside an inline gets its own
// stack slot (the order of the two temporaries in fn_8000D818 depends on it).
static inline void SetColor(const TextColor& c) {
    GXSetChanMatColor(4, c);
}

extern "C" void fn_8000D598() {
    lbl_804D70B0 = 0;
    lbl_804D70B4 = 0;
    sType = TYPE_MANUAL;
    sArg = 0;
    sCallback = 0;
}

extern "C" void fn_8000D5B8(const char* text, int priority, int type, s16 timer, void* arg,
                            MessageCallback cb) {
    if (lbl_804D70B4 > priority || (lbl_804D70B4 == priority && priority == 3)) {
        return;
    }
    // The comparisons mix long (lbl_804D70B4) and int, so mwcc's front end
    // doesn't share its load with this call (which reloads it).
    fn_8000D984(lbl_804D70B4, 1);
    if (type == TYPE_BUTTON) {
        fn_80022D50(&sPad);
        fn_80021F5C(&sPad);
    }
    strcpy(sText, text);
    lbl_804D70B4 = priority;
    sType = type;
    sTimer = timer;
    sArg = arg;
    sCallback = cb;
    lbl_804D70B0 = 1;
    SetTextSize(20);
    int width = fn_8002D72C(sText) + 16;
    int x = (640 - width) / 2;
    int lines = fn_8002D8DC(sText);
    sRect[0] = x;
    sRect[2] = x + width;
    sRect[1] = 200;
    sRect[3] = lines * 22 + 216;
}

extern "C" void fn_8000D6C4(const char* text, int priority, void* arg, MessageCallback cb) {
    fn_8000D5B8(text, priority, TYPE_MANUAL, 0, arg, cb);
}

extern "C" void fn_8000D6F4(const char* text, int priority, void* arg, MessageCallback cb) {
    if (cb == 0) {
        while (true) {
        }
    }
    fn_8000D5B8(text, priority, TYPE_BUTTON, 0, arg, cb);
}

extern "C" void fn_8000D730(const char* text, int priority, s16 timer, void* arg,
                            MessageCallback cb) {
    fn_8000D5B8(text, priority, TYPE_TIMEOUT, timer, arg, cb);
}

extern "C" void fn_8000D768() {
    switch (sType) {
    case TYPE_BUTTON:
        if (PadButtonsHeld(&sPad, 0xFFFFFFFF)) {
            fn_8000D984(lbl_804D70B4, 1);
        }
        break;
    case TYPE_TIMEOUT:
        if (--sTimer <= 0) {
            fn_8000D984(lbl_804D70B4, 1);
        }
        break;
    }
}

extern "C" void fn_8000D818() {
    if (!lbl_804D70B0) {
        return;
    }
    fn_8002FF78();
    fn_8002F108();
    fn_8000AF08(0, sWindowColor, 0, sRect);
    fn_8002FFD4();
    SetColor(lbl_804D5C8C);
    SetTextSize(20);
    fn_8002DF28(sRect[0] + 8, sRect[1] + 8, 0, sText);
    if (sType == TYPE_BUTTON) {
        int x = sRect[0] + (sRect[2] - sRect[0]) / 2 - 8;
        int y = sRect[3] - 2;
        fn_8002FF78();
        fn_8002F108();
        fn_8002FAA4(1, 3, sArrowColor);
        int ay = y + sTimer / 6;
        fn_8002FC3C(lbl_800F47C8, x - 12, ay - 12, x + 12, ay + 12, 0);
        fn_8002FC38();
        if (++sTimer > 18) {
            sTimer = 0;
        }
    }
}

extern "C" void fn_8000D984(int priority, u8 runCallback) {
    if (lbl_804D70B4 == priority && lbl_804D70B0) {
        if (runCallback) {
            fn_8000D9E4();
        }
        if (sType == TYPE_BUTTON) {
            fn_80021F5C(&sPad);
            fn_80022D90(&sPad);
        }
        fn_8000D598();
    }
}

extern "C" void fn_8000D9E4() {
    if (sCallback) {
        sCallback(sArg);
    }
    sArg = 0;
    sCallback = 0;
}
