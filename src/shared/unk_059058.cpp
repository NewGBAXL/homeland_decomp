// The players' HP and power gauges (client unk_059058, alone SerLoader_2):
// the local player's top left, the sub player's bottom right; a frame,
// the numbers in digit sprites, the bars (coloured by side, grey when
// undead), and the charge meter. Also the small HP/power bar other menus
// draw. Placeholder names.
// NONMATCHING: draft.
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
void fn_3_59C44(s16 x, s16 y, u16 h, const TextColor* color, int w);
void fn_3_5A1E0(int x, int y, int z, int length, int fill, int height, const Color* frame, const Color* fillColor,
                const Color* back);
extern u8 lbl_3_data_1452C;           // the gauges are shown
extern u8 lbl_3_bss_5B78D;            // the charge meter is shown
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

// A number's digits at (x, y), right-aligned in three places.
#define DRAW_DIGITS(digits, count, pos, dx, dy, w, h)                                                        \
    for (int i_ = 0; i_ < (count); i_++) {                                                                  \
        int x_ = (pos)->x + (3 - (count) + i_) * 0xE;                                                       \
        fn_8002FC3C(&lbl_800F4848[(digits)[i_]], x_ + (dx), (pos)->y + (dy), x_ + (w), (pos)->y + (h), 0);   \
    }

// One player's gauges.
extern "C" void fn_3_5919C(CControllablePlayer* p) {
    int maxPower = p->mDelayedMaxPower;
    s8 hpDigits[4];
    int hpCount = fn_8001B4AC(p->mDelayedHp, hpDigits);
    s8 powerDigits[4];
    int powerCount = fn_8001B4AC(p->mDelayedPower, powerDigits);
    int side = fn_3_1F9BC(p);
    u8 undead = fn_3_87740(p);
    fn_3_1F9BC(p);
    int sub = p->mType != 0x4011;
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
    TextColor grey = {0x50, 0x50, 0x50, 0xFF};
    TextColor brown = {0x64, 0x28, 0x50, 0xFF};
    TextColor shadow = {0, 0, 0, 0xA0};
    TextColor white = {0xFF, 0xFF, 0xFF, 0xFF};
    TextColor green = {0x79, 0x9A, 0x35, 0xFF};
    TextColor blue = {0x40, 0x7C, 0x8D, 0xFF};
    TextColor purple = {0x50, 0x14, 0x50, 0xFF};
    TextColor red = {0xDD, 0x14, 0x3C, 0xFF};
    GXSetTevOp(0, 0);
    u8 blink = 0;
    if (side == 2 && (gClientFrame & 4)) {
        blink = 1;
    }
    fn_8002FAA4(1, 3, shadow);
    const GaugePoint* frame = &sFramePos[sub];
    fn_8002FC3C(&lbl_800F4948, frame->x + 2, frame->y + 2, frame->x + 0x55, frame->y + 0x19, 0);
    fn_8002FC38();
    u8 alive = !undead;
    fn_8002FAA4(1, 3, alive ? sHpFriend : grey);
    fn_8002FC3C(&lbl_800F4948, frame->x, frame->y, frame->x + 0x53, frame->y + 0x17, 0);
    fn_8002FC38();
    const GaugePoint* hpDigitPos = &sHpDigitPos[sub];
    if (!blink) {
        fn_8002FAA4(hpCount, 3, shadow);
        DRAW_DIGITS(hpDigits, hpCount, hpDigitPos, 2, 2, 0x11, 0x19);
        fn_8002FC38();
        fn_8002FAA4(hpCount, 3, white);
        DRAW_DIGITS(hpDigits, hpCount, hpDigitPos, 0, 0, 0xF, 0x17);
        fn_8002FC38();
    }
    fn_8002FAA4(3, 3, alive ? green : grey);
    const GaugePoint* hpBar = &sHpBarPos[sub];
    fn_8002FC3C(&lbl_800F4968, hpBar->x, hpBar->y, hpBar->x + 6, hpBar->y + 0x17, 0);
    fn_8002FC3C(&lbl_800F4988, hpBar->x + 6, hpBar->y, hpLength + (hpBar->x + 6), hpBar->y + 0x17, 0);
    fn_8002FC3C(&lbl_800F4978, hpBar->x + hpLength + 6, hpBar->y, hpBar->x + hpLength + 0xC, hpBar->y + 0x17, 0);
    fn_8002FC38();
    TextColor fill;
    if (undead) {
        fill = brown;
    } else if (side == 0) {
        fill = sHpFriend;
    } else {
        fill = white;
    }
    fn_8002FAA4(1, 3, fill);
    switch (side) {
    case 1:
        fn_8002FC3C(&lbl_800F49C8, hpBar->x + 6, hpBar->y, hpBar->x + 7 + hpFill, hpBar->y + 0x17, 0);
        break;
    case 2:
        fn_8002FC3C(&lbl_800F49B8, hpBar->x + 6, hpBar->y, hpBar->x + hpFill + 7, hpBar->y + 0x17, 0);
        break;
    default:
        fn_8002FC3C(&lbl_800F4998, hpBar->x + 6, hpBar->y, hpBar->x + hpFill + 7, hpBar->y + 0x17, 0);
        break;
    }
    fn_8002FC38();
    if (maxPower >= 1) {
        fn_8002FAA4(powerCount + 1, 3, shadow);
        fn_8002FC3C(&lbl_800F4958, frame->x + 2, frame->y + 0x1A, frame->x + 0x55, frame->y + 0x31, 0);
        const GaugePoint* powerDigitPos = &sPowerDigitPos[sub];
        DRAW_DIGITS(powerDigits, powerCount, powerDigitPos, 2, 2, 0x11, 0x19);
        fn_8002FC38();
        fn_3_59C44(sPowerBarPos[sub].x, sPowerBarPos[sub].y, 0x17, &blue, powerLength);
        fn_8002FAA4(powerCount + 2, 3, white);
        fn_8002FC3C(&lbl_800F4958, frame->x, frame->y + 0x18, frame->x + 0x53, frame->y + 0x2F, 0);
        DRAW_DIGITS(powerDigits, powerCount, powerDigitPos, 0, 0, 0xF, 0x17);
        fn_8002FC3C(&lbl_800F49A8, sPowerBarPos[sub].x + 6, sPowerBarPos[sub].y, sPowerBarPos[sub].x + 7 + powerFill,
                    sPowerBarPos[sub].y + 0x17, 0);
        fn_8002FC38();
    }
    if (blink) {
        fn_8002FAA4(hpCount, 3, *(const TextColor*)&COLOR_DARK_RED);
        DRAW_DIGITS(hpDigits, hpCount, hpDigitPos, 0, 0, 0xF, 0x17);
        fn_8002FC38();
    }
    if (lbl_3_bss_5B78D && !fn_3_87740(p)) {
        FlagAndValue* charge = p->V88();
        if (charge && Get__12FlagAndValueFv(charge)) {
            u16 value = ((CMyPlayer*)gLocalPlayer)->m728;
            s8 digits[4];
            int count = fn_8001B4AC(value, digits);
            fn_8002FAA4(1, 3, white);
            fn_8002FC3C(&lbl_800F49D8, sChargeIconPos.x, sChargeIconPos.y, sChargeIconPos.x + 0x18,
                        sChargeIconPos.y + 0x18, 0);
            fn_8002FC38();
            fn_3_59C44(sChargeBarPos.x, sChargeBarPos.y, 0xB, &purple, 0x98);
            fn_8002FAA4(1, 3, red);
            fn_8002FC3C(&lbl_800F4998, sChargeBarPos.x + 6, sChargeBarPos.y,
                        sChargeBarPos.x + (int)(152.0f * value / 100.0f) + 7, sChargeBarPos.y + 0xB, 0);
            fn_8002FC38();
            fn_8002FAA4(count, 3, shadow);
            DRAW_DIGITS(digits, count, &sChargeDigitPos, 2, 2, 0x11, 0x19);
            fn_8002FC38();
            fn_8002FAA4(count, 3, white);
            DRAW_DIGITS(digits, count, &sChargeDigitPos, 0, 0, 0xF, 0x17);
            fn_8002FC38();
        }
    }
}

// A bar's frame: its left end, middle (w wide) and right end.
extern "C" void fn_3_59C44(s16 x, s16 y, u16 h, const TextColor* color, int w) {
    fn_8002FAA4(3, 3, *color);
    int bottom = y + h;
    int x0 = x;
    int left = x0 + 6;
    fn_8002FC3C(&lbl_800F4968, x, y, left, bottom, 0);
    int right = left + w;
    fn_8002FC3C(&lbl_800F4988, left, y, right, bottom, 0);
    fn_8002FC3C(&lbl_800F4978, right, y, (x0 + w) + 0xC, bottom, 0);
    fn_8002FC38();
}

// A gauge's length for a maximum (longer, less steeply, the higher it is).
extern "C" int fn_3_59D1C(int max) {
    return 0.9f * max + -0.00044f * max * max;
}

static inline void Tint(Color* c, const MenuFrame* frame) {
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
    int right = x + (length + 2);
    fn_80030058(x, y + 1, 0, right, y + 1, 0, *frame);
    int bottom = y + (height + 2);
    fn_80030058(x, bottom, 0, right, bottom, 0, *frame);
    fn_80030058(x + 1, y + 1, 0, x + 1, bottom, 0, *frame);
    fn_80030058(right, y + 1, 0, right, bottom, 0, *frame);
    fn_8002FC38();
    fn_8002F5A4(x + fill + 1, y + 1, 0, length - fill, height, back);
    fn_8002F5A4(x + 1, y + 1, 0, fill, height, fillColor);
}

// The small bar's length.
extern "C" int fn_3_5A358(int max) {
    return 0.28f * fn_3_59D1C(max);
}
