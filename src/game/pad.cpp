// main.dol 0x80021900-0x80022FAC: the controllers. Each frame the pads are
// read into a two-entry history (with the sticks scaled and the triggers
// given a dead zone), then turned into button words: the stick directions
// as extra bits, edge-triggered presses and auto-repeat. A player's pad
// (PlayerPad) is usable only while no menu above its focus level holds it.
// Rumble stops after 60 frames. Everything is called by address (the RELs
// too), so the address names are kept. Pad.h is the other units' view.


extern "C" {
void* memset(void* dst, int c, unsigned long n);
void* memcpy(void* dst, const void* src, unsigned long n);
double atan2(double y, double x);
}

struct PADStatus {
    u16 button;
    s8 stickX;
    s8 stickY;
    s8 substickX;
    s8 substickY;
    u8 triggerL;
    u8 triggerR;
    u8 analogA;
    u8 analogB;
    s8 err;
};

extern "C" {
int PADInit();
u32 PADRead(PADStatus* status);
int PADReset(u32 mask);
void PADControlMotor(s32 chan, u32 command);
}

// A controller's state (lbl_8030A138[port]).
struct PadState {
    /* 0x00 */ PADStatus mStatus;
    /* 0x0C */ u32 mButtons;   // held, with the stick directions
    /* 0x10 */ u32 mPressed;   // went down this frame
    /* 0x14 */ u32 mRepeat;    // auto-repeating
    /* 0x18 */ u32 mPrev;      // last frame's mButtons
    /* 0x1C */ u8 mRepeatTimer[2];
    /* 0x1E */ u8 mRepeatDelay;
    /* 0x1F */ u8 mRepeatRate;
    /* 0x20 */ int mMode;
    /* 0x24 */ s8 mClearPending;
    /* 0x25 */ s8 mLocked;
};

// A frame of PADRead results.
struct PadHistory {
    /* 0x00 */ u32 mMask;
    /* 0x04 */ PADStatus mStatus[4];
};

// A player's controller.
struct PlayerPad {
    /* 0x0 */ u8 mPort;
    /* 0x4 */ int mLevel; // focus level (9: always usable)
};

struct Angle {
    f32 value;
    f32 Distance(const Angle& other) const;
};
f32 NormalizeAngle(f32 a);
f32 GetDirAngle(s8 dir);

static u8 sUnused[0x24];

extern "C" {
extern u32 lbl_8016C420[]; // PAD_CHAN0_BIT...
extern char lbl_800F93FC[];
extern char lbl_800F9468[];
extern char lbl_800F94D0[];
extern char lbl_800F9548[];
extern char lbl_800F95E8[];

extern const char* const lbl_800E2EC0[] = {
    lbl_800F93FC, lbl_800F9468, lbl_800F94D0, lbl_800F9548, lbl_800F95E8, 0,
};

PadHistory lbl_8030A0D0[2];
PadState lbl_8030A138[4];
u32 lbl_8030A1D8[4]; // frames since the rumble started
PadState lbl_8030A1E8;  // all zero, for an unusable pad
u8 lbl_8030A210[4][7]; // the menus holding each pad, per focus level

u8 lbl_804D7840; // PADInit done
s8 lbl_804D7844[4]; // connected
u8 lbl_804D7848;
u8 lbl_804D7849;
volatile u16 lbl_804D784A; // frames of history filled (volatile: every read reloads)
int lbl_804D784C; // frames without input

void fn_80021900();
void fn_80021A14();
void fn_80021AF8();
void fn_80021B9C();
void fn_80021BFC(u32 chan);
void fn_80021C50(PadState* p);
void fn_80021EEC(int mode, PlayerPad* pad);
void fn_80021F5C(PlayerPad* pad);
void fn_80021FB8(PlayerPad* pad);
void fn_8002200C(PlayerPad* pad);
void fn_8002205C();
void fn_80022204(PADStatus* s);
u32 fn_800225F0(u32 buttons, u32 prev);
u32 fn_80022680(s8 x, s8 y);
int fn_80022728(s8 x, s8 y);
f32 fn_800227C8(s8 x, s8 y);
f32 fn_80022840(s8 x, s8 y);
int fn_80022944(f32* angle, PlayerPad* pad);
s8 fn_80022A9C(s8 cur, PlayerPad* pad);
s8 fn_80022B54(s8 cur, PlayerPad* pad);
s8 fn_80022C0C(s8 cur, PlayerPad* pad, int dir, f32 angle);
void fn_80022D50(PlayerPad* pad);
void fn_80022D90(PlayerPad* pad);
u8 fn_80022DE0(PlayerPad* pad);
int fn_80022E50(u8 chan);
void fn_80022E88(PadState* p);
}

static const u32 sDirBits[8] = {4, 6, 2, 10, 8, 9, 1, 5};

// sqrtf with the Newton constants as literals.
static inline f32 SqrtF(f32 x) {
    volatile f32 y;
    if (x > 0.0f) {
        double guess = __frsqrte((double)x);
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        y = (f32)(x * guess);
        return y;
    }
    return x;
}

static inline PadState* StateOf(PlayerPad* pad) {
    return &lbl_8030A138[pad->mPort];
}

static inline int MainDir(PlayerPad* pad) {
    return fn_80022DE0(pad) ? fn_80022728(StateOf(pad)->mStatus.stickX, StateOf(pad)->mStatus.stickY)
                            : -1;
}

static inline f32 MainAngle(PlayerPad* pad) {
    return fn_80022DE0(pad) ? fn_800227C8(StateOf(pad)->mStatus.stickX, StateOf(pad)->mStatus.stickY)
                            : 0.0f;
}

static inline int SubDir(PlayerPad* pad) {
    return fn_80022DE0(pad)
               ? fn_80022728(StateOf(pad)->mStatus.substickX, StateOf(pad)->mStatus.substickY)
               : -1;
}

static inline f32 SubAngle(PlayerPad* pad) {
    return fn_80022DE0(pad)
               ? fn_800227C8(StateOf(pad)->mStatus.substickX, StateOf(pad)->mStatus.substickY)
               : 0.0f;
}

static inline f32 WrapAngle(f32 a) {
    while (a < 0.0f) {
        a += 6.2831855f;
    }
    while (a > 6.2831855f) {
        a -= 6.2831855f;
    }
    return a;
}

// The trigger's dead zones: 0-30 reads 0, over 180 reads 150.
static inline u8 TriggerDeadZone(u8 v) {
    return v > 180 ? 150 : (v > 30 ? v - 30 : 0);
}

extern "C" void fn_80021900() {
    if (!lbl_804D7840) {
        PADInit();
        lbl_804D7840 = 1;
    }
    lbl_804D784A = 0;
    lbl_804D7849 = 0;
    lbl_804D7848 = 0;
    memset(lbl_8030A0D0, 0, sizeof(lbl_8030A0D0));
    memset(lbl_8030A138, 0, sizeof(lbl_8030A138));
    memset(&lbl_8030A1E8, 0, sizeof(lbl_8030A1E8));
    for (int i = 0; i < 4; i++) {
        lbl_804D7844[i] = 0;
        lbl_8030A1D8[i] = 60;
        lbl_8030A138[i].mRepeatDelay = 10;
        lbl_8030A138[i].mRepeatRate = 3;
        lbl_8030A138[i].mMode = 0;
        for (int j = 0; j < 7; j++) {
            lbl_8030A210[i][j] = 0;
        }
    }
    lbl_804D784C = 0;
}

extern "C" void fn_80021A14() {
    if (!lbl_804D7840) {
        while (true) {}
    }
    fn_8002205C();
    u32 delay = lbl_804D784A;
    if (delay) {
        lbl_804D784A = delay - 1;
    }
    if (delay == 0) {
        lbl_804D7848 = (lbl_804D7848 + 1) % 2;
    }
    for (int i = 0; i < 4; i++) {
        memcpy(&lbl_8030A138[i], &lbl_8030A0D0[lbl_804D7848].mStatus[i], sizeof(PADStatus));
    }
    lbl_804D7848 = (lbl_804D7848 + 3) % 2;
}

extern "C" void fn_80021AF8() {
    if (!lbl_804D7840) {
        while (true) {}
    }
    for (int i = 0; i < 4; i++) {
        if (lbl_8030A1D8[i] <= 60) {
            lbl_8030A1D8[i]++;
            if (lbl_8030A1D8[i] == 60 && lbl_804D7844[i]) {
                PADControlMotor(i, 2);
            }
        }
    }
    fn_80021A14();
    fn_80021B9C();
}

extern "C" void fn_80021B9C() {
    lbl_804D784C++;
    for (int i = 0; i < 4; i++) {
        fn_80021C50(&lbl_8030A138[i]);
    }
}

extern "C" void fn_80021BFC(u32 chan) {
    if (chan >= 4) {
        while (true) {}
    }
    if (lbl_804D7844[chan]) {
        lbl_8030A1D8[chan] = 0;
        PADControlMotor(chan, 1);
    }
}

extern "C" void fn_80021C50(PadState* p) {
    u32 prev = p->mPrev;
    p->mButtons = p->mStatus.button;
    u32 dirL = fn_80022680(p->mStatus.stickX, p->mStatus.stickY);
    u32 dirR = fn_80022680(p->mStatus.substickX, p->mStatus.substickY);
    if (p->mMode == 0 || p->mMode == 2) {
        p->mButtons = fn_800225F0(p->mButtons, p->mPrev);
        dirL = fn_800225F0(dirL, p->mPrev >> 16);
        dirR = fn_800225F0(dirR, p->mPrev >> 20);
        prev = fn_800225F0(p->mPrev, p->mButtons);
    }
    p->mButtons |= dirL << 16;
    p->mButtons |= dirR << 20;
    if (p->mStatus.triggerL >= 70.0f) {
        p->mButtons |= 0x40;
    }
    if (p->mStatus.triggerR >= 70.0f) {
        p->mButtons |= 0x20;
    }
    p->mButtons |= ((p->mButtons | (p->mButtons >> 16)) & 0xF) << 24;
    if (p->mButtons != p->mPrev) {
        lbl_804D784C = 0;
    }
    p->mPressed = p->mButtons & ~p->mPrev;
    p->mRepeat = 0;
    for (u32 k = 0; k < 2; k++) {
        u8* timer = k == 0 ? &p->mRepeatTimer[0] : &p->mRepeatTimer[1];
        u32 held = p->mButtons & (k == 0 ? 0x0FFF000F : 0x1F70);
        if (held) {
            if (held & ~p->mPrev) {
                p->mRepeat |= held;
                *timer = p->mRepeatDelay;
            } else if (--*timer == 0) {
                p->mRepeat |= held;
                *timer = p->mRepeatRate;
            }
        }
    }
    p->mPrev = p->mButtons;
    if (p->mClearPending) {
        p->mPressed = 0;
        p->mRepeat = 0;
        p->mRepeatTimer[0] = p->mRepeatTimer[1] = p->mRepeatDelay;
        p->mClearPending = 0;
    }
    if (p->mLocked) {
        u32 cur = p->mButtons & 0x0FFF000F;
        if (cur == 0 || cur != (prev & 0x0FFF000F)) {
            p->mLocked = 0;
        } else {
            fn_80022E88(p);
        }
    }
}

extern "C" void fn_80021EEC(int mode, PlayerPad* pad) {
    if (fn_80022DE0(pad)) {
        PadState* s = StateOf(pad);
        if (s->mMode != mode) {
            s->mMode = mode;
            fn_80021F5C(pad);
        }
    }
}

extern "C" void fn_80021F5C(PlayerPad* pad) {
    if (fn_80022DE0(pad)) {
        PadState* s = StateOf(pad);
        s->mClearPending = 1;
        s->mPressed = 0;
        s->mRepeat = 0;
    }
}

extern "C" void fn_80021FB8(PlayerPad* pad) {
    if (fn_80022DE0(pad)) {
        PadState* s = StateOf(pad);
        s->mLocked = 1;
        fn_80022E88(s);
    }
}

extern "C" void fn_8002200C(PlayerPad* pad) {
    if (fn_80022DE0(pad)) {
        StateOf(pad)->mLocked = 0;
    }
}

static inline bool IsFull(u16 n) {
    return n >= 2;
}

extern "C" void fn_8002205C() {
    int i;
    PADStatus status[4];
    u32 mask = PADRead(status);
    for (i = 0; i < 4; i++) {
        if (mask & lbl_8016C420[i]) {
            lbl_804D7844[i] = 1;
        } else {
            lbl_804D7844[i] = 0;
            lbl_8030A1D8[i] = 60;
        }
    }
    if (lbl_804D784A >= 2) {
        lbl_804D7849 = (lbl_804D7849 + 1) % 2;
    }
    u16 n = lbl_804D784A;
    if (!IsFull(n)) {
        lbl_804D784A = n + 1;
    }
    PadHistory* h = &lbl_8030A0D0[lbl_804D7849];
    h->mMask = mask;
    memcpy(h->mStatus, status, sizeof(status));
    for (i = 0; i < 4; i++) {
        fn_80022204(&h->mStatus[i]);
    }
    lbl_804D7849 = (lbl_804D7849 + 3) % 2;
    u32 reset = 0;
    for (i = 0; i < 4; i++) {
        if (status[i].err == -1) {
            reset |= lbl_8016C420[i];
            lbl_8030A1D8[i] = 60;
        }
    }
    if (reset) {
        PADReset(reset);
    }
}

extern "C" void fn_80022204(PADStatus* s) {
    f32 scale;
    f32 mag = SqrtF(s->stickX * s->stickX + s->stickY * s->stickY);
    if (mag < 15.0f) {
        scale = 0.0f;
    } else if (mag > 71.0f) {
        scale = 100.0f / mag;
    } else {
        scale = 1.4084507f;
    }
    s->stickX = s->stickX * scale;
    s->stickY = s->stickY * scale;
    mag = SqrtF(s->substickX * s->substickX + s->substickY * s->substickY);
    if (mag < 15.0f) {
        scale = 0.0f;
    } else if (mag > 59.0f) {
        scale = 100.0f / mag;
    } else {
        scale = 1.6949153f;
    }
    s->substickX = s->substickX * scale;
    s->substickY = s->substickY * scale;
    s->triggerL = TriggerDeadZone(s->triggerL);
    s->triggerL *= 0.6666667f;
    s->triggerR = TriggerDeadZone(s->triggerR);
    s->triggerR *= 0.6666667f;
    s->analogA = TriggerDeadZone(s->analogA);
    s->analogA *= 0.6666667f;
    s->analogB = TriggerDeadZone(s->analogB);
    s->analogB *= 0.6666667f;
}

// Of two opposite directions held at once, keeps the newer one.
extern "C" u32 fn_800225F0(u32 b, u32 prev) {
    if ((b & 0xA) == 0xA) {
        if (prev & 8) {
            b &= ~2;
        } else {
            b &= ~8;
        }
    } else if ((b & 6) == 6) {
        if (prev & 4) {
            b &= ~2;
        } else {
            b &= ~4;
        }
    } else if ((b & 9) == 9) {
        if (prev & 8) {
            b &= ~1;
        } else {
            b &= ~8;
        }
    } else if ((b & 5) == 5) {
        if (prev & 4) {
            b &= ~1;
        } else {
            b &= ~4;
        }
    }
    return b;
}

extern "C" u32 fn_80022680(s8 x, s8 y) {
    if (fn_80022840(x, y) < 70.0f) {
        return 0;
    }
    f32 a = WrapAngle(0.3926991f + fn_800227C8(x, y));
    return sDirBits[(u32)(a / 0.7853982f)];
}

extern "C" int fn_80022728(s8 x, s8 y) {
    if (fn_80022840(x, y) < 70.0f) {
        return -1;
    }
    f32 a = WrapAngle(0.19634955f + fn_800227C8(x, y));
    return a / 0.3926991f;
}

extern "C" f32 fn_800227C8(s8 x, s8 y) {
    f32 a = 1.5707964f + (f32)atan2(y, x);
    if (a < 0.0f) {
        a += 6.2831855f;
    }
    return a;
}

extern "C" f32 fn_80022840(s8 x, s8 y) {
    return SqrtF(y * y + x * x);
}

extern "C" int fn_80022944(f32* angle, PlayerPad* pad) {
    if (!fn_80022DE0(pad)) {
        return -1;
    }
    int dir = MainDir(pad);
    if ((s8)dir == -1) {
        return dir;
    }
    f32 a = MainAngle(pad);
    f32 d = a - *angle;
    if ((d > 0.034906585f && d < 6.248279f) || (d < -0.034906585f && d > -6.248279f)) {
        *angle = a;
    }
    if (!(*angle >= 0.0f)) {
        while (true) {}
    }
    f32 b = 0.19634955f + *angle;
    if (b >= 6.2831855f) {
        b -= 6.2831855f;
    }
    return 16.0f * (b / 6.2831855f);
}

extern "C" s8 fn_80022A9C(s8 cur, PlayerPad* pad) {
    int dir = MainDir(pad);
    return fn_80022C0C(cur, pad, dir, MainAngle(pad));
}

extern "C" s8 fn_80022B54(s8 cur, PlayerPad* pad) {
    int dir = SubDir(pad);
    return fn_80022C0C(cur, pad, dir, SubAngle(pad));
}

extern "C" s8 fn_80022C0C(s8 cur, PlayerPad* pad, int dir, f32 angle) {
    if (cur != -1 && cur % 2 != 0) {
        while (true) {}
    }
    if ((s8)dir == -1) {
        return -1;
    }
    if (cur != -1) {
        Angle b;
        Angle a;
        a.value = NormalizeAngle(angle);
        int c = cur;
        b.value = GetDirAngle(c);
        f32 dist = b.Distance(a);
        if (dist < 0.7853982f * ((c / 2) % 2 == 0 ? 0.6f : 0.8f)) {
            return cur;
        }
    }
    f32 x = WrapAngle(0.3926991f + angle);
    return (s8)(s8)(x / 0.7853982f) * 2;
}

extern "C" void fn_80022D50(PlayerPad* pad) {
    if (pad->mPort >= 4) {
        while (true) {}
    }
    if (pad->mLevel > 0) {
        lbl_8030A210[pad->mPort][pad->mLevel - 1]++;
    }
}

extern "C" void fn_80022D90(PlayerPad* pad) {
    if (pad->mPort >= 4) {
        while (true) {}
    }
    if (pad->mLevel > 0) {
        if (lbl_8030A210[pad->mPort][pad->mLevel - 1] == 0) {
            while (true) {}
        }
        lbl_8030A210[pad->mPort][pad->mLevel - 1]--;
    }
}

extern "C" u8 fn_80022DE0(PlayerPad* pad) {
    if (pad->mPort >= 4) {
        return 0;
    }
    if (pad->mLevel == 9) {
        return 1;
    }
    for (int i = pad->mLevel; i < 7; i++) {
        if (lbl_8030A210[pad->mPort][i]) {
            return 0;
        }
    }
    return 1;
}

extern "C" int fn_80022E50(u8 chan) {
    if (chan < 4) {
        return lbl_8030A138[chan].mStatus.err == 0 ? 1 : 0;
    }
    return 0;
}

extern "C" void fn_80022E88(PadState* p) {
    p->mStatus.button &= 0xFFF0;
    p->mStatus.stickX = 0;
    p->mStatus.stickY = 0;
    p->mStatus.substickX = 0;
    p->mStatus.substickY = 0;
    p->mButtons &= 0xF000FFF0;
    p->mPressed &= 0xF000FFF0;
    p->mRepeat &= 0xF000FFF0;
    p->mRepeatTimer[0] = p->mRepeatDelay;
}
