// The players' HP and power gauges (client unk_059058, alone SerLoader_2):
// the local player's top left, the sub player's bottom right; a frame,
// the numbers in digit sprites, the bars (coloured by side, grey when
// undead), and the charge meter. Also the small HP/power bar other menus
// draw. Placeholder names.
// NONMATCHING: fn_3_5919C (99.4%), only the loads at its top: the original
// loads mDelayedMaxPower after the rodata base, and copies mDelayedPower
// through r0 into r3. Lead: const members of CCreature returning the shown HP,
// power and maximum power as s16 make it exact (non-const ones change
// nothing); that is a shared header change.
#ifdef MODULE_ALONE
#define gClientFrame gAloneFrame // link-all: the alone name (tools/linkall/map_nowhere.py)
#endif
#include "types.h"
#ifdef MODULE_ALONE
#include "alone/unk_059058.h"
#endif
#include "game/StateCCP.h"
#include "game/RelMenu.h"
#include "game/common.h"

// A screen position.
struct GaugePoint {
    s16 x;
    s16 y;
};

// Unreferenced in this unit; kept as in the original (see HostRodata.h).
static const u16 sRodataHead[12] = {0xEBEB, 0xEBE6, 0x1010, 0x1010, 0, 0, 0, 0, 0, 6, 0, 0};
// Where things go, for the local player and the sub player.
static const GaugePoint sFramePos[2] = {{0x20, 0x28}, {0x17E, 0x186}};
static const GaugePoint sHpDigitPos[2] = {{0x70, 0x28}, {0x1CE, 0x186}};
static const GaugePoint sPowerDigitPos[2] = {{0x70, 0x40}, {0x1CE, 0x19E}};
static const GaugePoint sHpBarPos[2] = {{0x9D, 0x28}, {0x1FB, 0x186}};
static const GaugePoint sPowerBarPos[2] = {{0x9D, 0x40}, {0x1FB, 0x19E}};
// The charge meter's icon, digits and bar.
static const GaugePoint sChargeIconPos = {0x58, 0x58};
static const GaugePoint sChargeDigitPos = {0x70, 0x58};
static const GaugePoint sChargeBarPos = {0x9D, 0x5E};

// The small bar's colours.
static const Color sBarFrame(0, 0, 0, 0xFF);
static const Color sBarHp(0x80, 0xFF, 0x80, 0xFF);
static const Color sBarHpBack(0xFF, 0x80, 0x80, 0xFF);
static const Color sBarPower(0x3A, 0x61, 0xDB, 0xFF);
static const Color sBarPowerBack(0xFF, 0xFF, 0xFF, 0xFF);

// The HP bar of a friendly player.
static TextColor sHpFriend = {0x67, 0xCC, 0x67, 0xFF};

// The gauges are shown.
extern "C" {
u8 lbl_3_data_1452C = 1;
}

// A texture rectangle (main.dol; 0x10 bytes).
struct TexRect {
    f32 u0, v0, u1, v1;
};

extern "C" {
u16 Get__12FlagAndValueFv(struct FlagAndValue* v); // FlagAndValue::Get
void fn_8002FF78();
void fn_8002F36C();
void fn_8002F108();
void fn_8002FAA4(int count, int a, TextColor color);
void fn_8002FC3C(const TexRect* uv, s16 x0, s16 y0, s16 x1, s16 y1, s16 z);
void fn_8002FC38();
void fn_80030000(int count);
void fn_80030058(s16 x0, s16 y0, s16 z0, s16 x1, s16 y1, s16 z1, Color color); // a line (main.dol)
void fn_8002F5A4(s16 x, s16 y, int z, u16 w, u16 h, const Color* color);       // a filled box (main.dol)
int fn_8001B4AC(int value, s8* digits);                                          // the digits of a number
void GXSetTevOp(int stage, int mode);
void GXSetLineWidth(u8 width, int fmt);
int fn_3_1F9BC(CCreature* c);  // its side: 0 neutral, 1 enemy, 2 other
u8 fn_3_87740(CCreature* c);   // CCreature::IsUndead
int fn_3_85644(CCreature* c);  // 2: weakened (placeholder)
void fn_3_2C308(CCreature* p);
void fn_3_5919C(CControllablePlayer* p);
int fn_3_59D1C(int max);
int fn_3_5A358(int max);
void fn_3_59C44(s16 x, s16 y, u16 h, TextColor color, int w);
void fn_3_5A1E0(int x, int y, int z, int length, int fill, int height, const Color* frame, const Color* fillColor,
                const Color* back);
extern s8 lbl_3_bss_5B78D;            // the charge meter is shown
extern u32 gClientFrame;
extern TextColor lbl_804D91A4;        // the tint, unfocused (main.dol)
extern TextColor lbl_804D5400;        // the tint, focused (main.dol)
extern const TexRect lbl_800F4848[];  // the digits
extern const TexRect lbl_800F4948;    // the HP frame
extern const TexRect lbl_800F4958;    // the power frame
extern const TexRect lbl_800F4968;    // a bar's left end
extern const TexRect lbl_800F4978;    // a bar's right end
extern const TexRect lbl_800F4988;    // a bar's middle
extern const TexRect lbl_800F4998;    // the HP fill
extern const TexRect lbl_800F49A8;    // the power fill
extern const TexRect lbl_800F49B8;    // the HP fill, other side
extern const TexRect lbl_800F49C8;    // the HP fill, enemy
extern const TexRect lbl_800F49D8;    // the charge icon
}
extern CCreature* gLocalPlayer;
extern CCreature* gSubPlayer;

// The players' shown HP and power catch up.
extern "C" void fn_3_59058() {
    CControllablePlayer* players[2] = {(CControllablePlayer*)gLocalPlayer, (CControllablePlayer*)gSubPlayer};
    for (int i = 0; i < 2; i++) {
        CControllablePlayer* p = players[i];
        if (p) {
            p->UpdateShownHp();
            p->UpdateShownPower();
        }
    }
    fn_3_2C308(gLocalPlayer);
}

// Draws the players' gauges.
extern "C" void fn_3_59100() {
    if (lbl_3_data_1452C) {
        CControllablePlayer* players[2] = {(CControllablePlayer*)gLocalPlayer, (CControllablePlayer*)gSubPlayer};
        for (int i = 0; i < 2; i++) {
            if (players[i]) {
                fn_3_5919C(players[i]);
            }
        }
    }
}

// A number's digits at (x, y), right-aligned in three places, d pixels down
// and right (the shadow is the same digits 2 off). Uses the caller's i.
#define DRAW_DIGITS(digits, count, x, y, d)                                                                 \
    for (i = 0; i < (count); i++) {                                                                         \
        int dx = (3 - (count) + i) * 0xE + (d);                                                             \
        fn_8002FC3C(&lbl_800F4848[(digits)[i]], (x) + dx, (y) + (d), (x) + dx + 0xF, (y) + (d) + 0x17, 0);  \
    }

// One player's gauges.
extern "C" void fn_3_5919C(CControllablePlayer* p) {
    int maxPower = p->mDelayedMaxPower;
    s8 hpDigits[4];
    int hpCount = fn_8001B4AC(p->mDelayedHp, hpDigits);
    s8 powerDigits[4];
    int powerCount = fn_8001B4AC(p->mDelayedPower, powerDigits);
    int i;
    int side = fn_3_1F9BC(p);
    u8 undead = fn_3_87740(p);
    fn_3_1F9BC(p);
    int sub = p->mType == 0x4011 ? 0 : 1;
    int hpLength = fn_3_59D1C(p->mDelayedMaxHp);
    int hpFill = hpLength * p->mShownHp / p->mDelayedMaxHp;
    int powerLength = fn_3_59D1C(maxPower);
    int powerFill = powerLength * p->mShownPower / maxPower;
    if (p->mType == 0x4012) {
        powerFill /= 3;
        hpFill /= 3;
        hpLength /= 3;
        powerLength /= 3;
    }
    fn_8002FF78();
    fn_8002F108();
    const TextColor grey = {0x50, 0x50, 0x50, 0xFF};
    const TextColor brown = {0x64, 0x28, 0x50, 0xFF};
    const TextColor shadow = {0, 0, 0, 0xA0};
    const TextColor white = {0xFF, 0xFF, 0xFF, 0xFF};
    const TextColor green = {0x79, 0x9A, 0x35, 0xFF};
    const TextColor blue = {0x40, 0x7C, 0x8D, 0xFF};
    const TextColor purple = {0x50, 0x14, 0x50, 0xFF};
    const TextColor red = {0xDD, 0x14, 0x3C, 0xFF};
    GXSetTevOp(0, 0);
    bool blink = side == 2 && (gClientFrame & 4);
    fn_8002FAA4(1, 3, shadow);
    fn_8002FC3C(&lbl_800F4948, sFramePos[sub].x + 2, sFramePos[sub].y + 2, sFramePos[sub].x + 0x55,
                sFramePos[sub].y + 0x19, 0);
    fn_8002FC38();
    fn_8002FAA4(1, 3, !undead ? sHpFriend : grey);
    fn_8002FC3C(&lbl_800F4948, sFramePos[sub].x, sFramePos[sub].y, sFramePos[sub].x + 0x53, sFramePos[sub].y + 0x17, 0);
    fn_8002FC38();
    if (!blink) {
        fn_8002FAA4(hpCount, 3, shadow);
        DRAW_DIGITS(hpDigits, hpCount, sHpDigitPos[sub].x, sHpDigitPos[sub].y, 2);
        fn_8002FC38();
        fn_8002FAA4(hpCount, 3, white);
        DRAW_DIGITS(hpDigits, hpCount, sHpDigitPos[sub].x, sHpDigitPos[sub].y, 0);
        fn_8002FC38();
    }
    fn_8002FAA4(3, 3, !undead ? green : grey);
    fn_8002FC3C(&lbl_800F4968, sHpBarPos[sub].x, sHpBarPos[sub].y, sHpBarPos[sub].x + 6, sHpBarPos[sub].y + 0x17, 0);
    fn_8002FC3C(&lbl_800F4988, sHpBarPos[sub].x + 6, sHpBarPos[sub].y, hpLength + (sHpBarPos[sub].x + 6),
                sHpBarPos[sub].y + 0x17, 0);
    fn_8002FC3C(&lbl_800F4978, sHpBarPos[sub].x + 6 + hpLength, sHpBarPos[sub].y, sHpBarPos[sub].x + 0xC + hpLength,
                sHpBarPos[sub].y + 0x17, 0);
    fn_8002FC38();
    TextColor fill;
    if (undead) {
        fill.r = brown.r;
        fill.g = brown.g;
        fill.b = brown.b;
        fill.a = brown.a;
    } else if (side == 0) {
        fill.r = sHpFriend.r;
        fill.g = sHpFriend.g;
        fill.b = sHpFriend.b;
        fill.a = sHpFriend.a;
    } else {
        fill.r = white.r;
        fill.g = white.g;
        fill.b = white.b;
        fill.a = white.a;
    }
    fn_8002FAA4(1, 3, fill);
    switch (side) {
    case 1:
        fn_8002FC3C(&lbl_800F49C8, sHpBarPos[sub].x + 6, sHpBarPos[sub].y, sHpBarPos[sub].x + 7 + hpFill,
                    sHpBarPos[sub].y + 0x17, 0);
        break;
    case 2:
        fn_8002FC3C(&lbl_800F49B8, sHpBarPos[sub].x + 6, sHpBarPos[sub].y, sHpBarPos[sub].x + 7 + hpFill,
                    sHpBarPos[sub].y + 0x17, 0);
        break;
    case 0:
    default:
        fn_8002FC3C(&lbl_800F4998, sHpBarPos[sub].x + 6, sHpBarPos[sub].y, sHpBarPos[sub].x + 7 + hpFill,
                    sHpBarPos[sub].y + 0x17, 0);
        break;
    }
    fn_8002FC38();
    if (maxPower >= 1) {
        fn_8002FAA4(powerCount + 1, 3, shadow);
        fn_8002FC3C(&lbl_800F4958, sFramePos[sub].x + 2, sFramePos[sub].y + 0x1A, sFramePos[sub].x + 0x55,
                    sFramePos[sub].y + 0x31, 0);
        DRAW_DIGITS(powerDigits, powerCount, sPowerDigitPos[sub].x, sPowerDigitPos[sub].y, 2);
        fn_8002FC38();
        fn_3_59C44(sPowerBarPos[sub].x, sPowerBarPos[sub].y, 0x17, blue, powerLength);
        fn_8002FAA4(powerCount + 2, 3, white);
        fn_8002FC3C(&lbl_800F4958, sFramePos[sub].x, sFramePos[sub].y + 0x18, sFramePos[sub].x + 0x53,
                    sFramePos[sub].y + 0x2F, 0);
        DRAW_DIGITS(powerDigits, powerCount, sPowerDigitPos[sub].x, sPowerDigitPos[sub].y, 0);
        fn_8002FC3C(&lbl_800F49A8, sPowerBarPos[sub].x + 6, sPowerBarPos[sub].y, sPowerBarPos[sub].x + 7 + powerFill,
                    sPowerBarPos[sub].y + 0x17, 0);
        fn_8002FC38();
    }
    if (blink) {
        fn_8002FAA4(hpCount, 3, *(const TextColor*)&COLOR_DARK_RED);
        DRAW_DIGITS(hpDigits, hpCount, sHpDigitPos[sub].x, sHpDigitPos[sub].y, 0);
        fn_8002FC38();
    }
    if (lbl_3_bss_5B78D && !fn_3_87740(p)) {
        FlagAndValue* charge = p->V88();
        if (charge && Get__12FlagAndValueFv(charge)) {
            int value = ((CMyPlayer*)gLocalPlayer)->m728;
            s8 digits[4];
            int count = fn_8001B4AC(value, digits);
            fn_8002FAA4(1, 3, white);
            fn_8002FC3C(&lbl_800F49D8, sChargeIconPos.x, sChargeIconPos.y, sChargeIconPos.x + 0x18,
                        sChargeIconPos.y + 0x18, 0);
            fn_8002FC38();
            fn_3_59C44(sChargeBarPos.x, sChargeBarPos.y, 0xB, purple, 0x98);
            fn_8002FAA4(1, 3, red);
            fn_8002FC3C(&lbl_800F4998, sChargeBarPos.x + 6, sChargeBarPos.y,
                        sChargeBarPos.x + 7 + (int)(152.0f * value / 100.0f), sChargeBarPos.y + 0xB, 0);
            fn_8002FC38();
            fn_8002FAA4(count, 3, shadow);
            DRAW_DIGITS(digits, count, sChargeDigitPos.x + 2, sChargeDigitPos.y, 2);
            fn_8002FC38();
            fn_8002FAA4(count, 3, white);
            for (i = 0; i < count; i++) {
                int x = (3 - count + i) * 0xE + 2 + sChargeDigitPos.x;
                fn_8002FC3C(&lbl_800F4848[digits[i]], x, sChargeDigitPos.y, x + 0xF, sChargeDigitPos.y + 0x17, 0);
            }
            fn_8002FC38();
        }
    }
}

// A bar's frame: its left end, middle (w wide) and right end.
extern "C" void fn_3_59C44(s16 x, s16 y, u16 h, TextColor color, int w) {
    fn_8002FAA4(3, 3, color);
    fn_8002FC3C(&lbl_800F4968, x, y, x + 6, y + h, 0);
    fn_8002FC3C(&lbl_800F4988, x + 6, y, x + 6 + w, y + h, 0);
    fn_8002FC3C(&lbl_800F4978, x + 6 + w, y, x + 0xC + w, y + h, 0);
    fn_8002FC38();
}

// A gauge's length for a maximum (longer, less steeply, the higher it is).
extern "C" int fn_3_59D1C(int max) {
    return 0.9f * max + -0.00044f * max * max;
}

static inline void Tint(Color* c, MenuFrame* frame) {
    TextColor t = (frame->mFrameFlags & 1) ? lbl_804D5400 : lbl_804D91A4;
    c->r = c->r * t.r / 0xFF;
    c->g = c->g * t.g / 0xFF;
    c->b = c->b * t.b / 0xFF;
    c->a = c->a * t.a / 0xFF;
}

// A creature's small HP and power bars (in a menu frame, tinted when it
// isn't focused).
extern "C" void fn_3_59D98(int x, int y, CCreature* c, u8 alpha, MenuFrame* frame) {
    int hpLength = fn_3_5A358(c->GetMaxHp());
    int hpFill = hpLength * c->mHp / c->GetMaxHp();
    int powerLength = fn_3_5A358((s16)c->GetMaxPower());
    int powerFill = powerLength * c->mPower / (s16)c->GetMaxPower();
    // The colours are copied as words (the original's Color copies are).
    Color border;
    Color hp;
    Color weak;
    Color hpBack;
    Color power;
    Color powerBack;
    *(u32*)&border = *(const u32*)&sBarFrame;
    *(u32*)&hp = *(const u32*)&sBarHp;
    *(u32*)&weak = *(const u32*)&COLOR_DARK_RED;
    *(u32*)&hpBack = *(const u32*)&sBarHpBack;
    *(u32*)&power = *(const u32*)&sBarPower;
    *(u32*)&powerBack = *(const u32*)&sBarPowerBack;
    border.a = alpha;
    hp.a = alpha;
    weak.a = alpha;
    hpBack.a = alpha;
    power.a = alpha;
    powerBack.a = alpha;
    if (frame && !(frame->mFrameFlags & 1)) {
        Tint(&border, frame);
        Tint(&hp, frame);
        Tint(&weak, frame);
        Tint(&hpBack, frame);
        Tint(&power, frame);
        Tint(&powerBack, frame);
    }
    fn_3_5A1E0(x, y + 3, 0, hpLength, hpFill, 10, &border, fn_3_85644(c) == 2 ? &weak : &hp, &hpBack);
    if ((s16)c->GetMaxPower() > 0) {
        fn_3_5A1E0(x, y + 0x11, 0, powerLength, powerFill, 3, &border, &power, &powerBack);
    }
}

// A bar: a border, then the fill and the rest.
extern "C" void fn_3_5A1E0(int x, int y, int z, int length, int fill, int height, const Color* frame,
                           const Color* fillColor, const Color* back) {
    fn_8002F36C();
    GXSetLineWidth(6, 0);
    fn_80030000(4);
    fn_80030058(x, y + 1, 0, x + length + 2, y + 1, 0, *frame);
    fn_80030058(x, y + height + 2, 0, x + length + 2, y + height + 2, 0, *frame);
    fn_80030058(x + 1, y + 1, 0, x + 1, y + height + 2, 0, *frame);
    fn_80030058(x + length + 2, y + 1, 0, x + length + 2, y + height + 2, 0, *frame);
    fn_8002FC38();
    fn_8002F5A4(x + 1 + fill, y + 1, 0, length - fill, height, back);
    fn_8002F5A4(x + 1, y + 1, 0, fill, height, fillColor);
}

// The small bar's length.
extern "C" int fn_3_5A358(int max) {
    return 0.28f * fn_3_59D1C(max);
}
