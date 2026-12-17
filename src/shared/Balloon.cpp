// The name and speech balloon over a creature: its text lines and log,
// typing a pending message out a character at a time (with the message's
// wait, speed and pause codes), and drawing it over the creature.
// Placeholder names. The server's copy (server Balloon.cpp) has no drawing,
// typing sounds or talk input: those are left out under MODULE_SERVER
// (include/server/Balloon.h maps the client names).
// NONMATCHING: draft. Notes (2026-12-14):
// - fn_3_B714: the original adds the pool's 0.0f at three compares (ax vs
//   304, *y vs 440, *x vs 624); mwcc folds a literal `+ 0.0f` in every
//   spelling. A zero passed through an inline parameter survives (95.6 ->
//   97.1) but nothing shows what the zero was, so it is not used.
// - ClearIcon: only register choices differ (p, lead); declaration orders
//   and loop forms don't fix them.
// Notes (2026-12-16):
// - Draw (97.4): 304.0f and 5.0f sit in the other order in the constant
//   pool (5.0f lands first in every spelling of the shift expression tried,
//   with the compare's 304.0f as written); this also moves fn_3_B714's
//   304.0f loads. The wait mark's colour copy sits above the other colour
//   temporaries in the original (36(r1)); a named local or a DrawQuad inline
//   for the mark doesn't put it there. `(int)owner->unk2 == 0x249` gives the
//   original's cmpwi (+0.1) but is a cast only for the compiler; not used.
// - fn_3_9EA0 (96.4): the stack order differs (original: up 24, the range
//   36, eye 48, side 60, above 72; ours puts the range and up above eye).
//   Building side and above with Vec3's constructor or as call temporaries
//   doesn't move them. Copying the eye as a Vec3 makes mwcc defer the
//   function past fn_3_A328 in .text.
// - AddIcon (95.2): the original compares c unsigned (cmplwi 10, and three
//   separate cmplwi for the voicing marks where ours folds two into a range).
//   `(u16)c == ...` reproduces the voicing chain but costs a saved register;
//   a switch gives a signed binary search. The original adds before taking
//   2 off the voicing pointer; `at -= 2` as its own statement does that but
//   scores lower overall.
// - fn_3_A4B8: the original's IsLead tests read the byte and the u16 copy
//   from different registers; `IsLead(c)` and naming orders score lower.
#include "types.h"

// The view the balloons are drawn with, set by the draw pass (after
// common.h's statics in .bss). Separate objects, not one struct: the
// original addresses them from the section base (...bss.0 + offset), which
// mwcc does for several pooled statics but not for one struct's members.
// The sUnk objects hold the layout; this file never reads them.
static u8 sUnk2C[0x28];
static f32 sProjection[7];
static f32 sViewport[6];
static u8 sUnk5C[4];
static f32 sUp[3];     // the camera's up vector
static f32 sPlane[4];  // through the eye, facing sideways
static f32 sPlaneD;    // the camera target's side of it
static u8 sUnk80[4];

#include "game/CCreature.h"
#include "game/Camera.h"
#include "game/NetMsg.h"
#include "game/common.h"
#ifdef MODULE_ALONE
#include "alone/Balloon.h"
#endif
#ifdef MODULE_SERVER
#include "server/Balloon.h"
#endif

// The head of the file's constants (see CCreature.cpp): a header colour
// pair, an action parameter and a table this file never reads.
// (Not in the server's copy.)
#ifndef MODULE_SERVER
static const u32 sHeaderColors[4] = {0xEBEBEBE6, 0x10101010, 0, 0};
static const u32 sReflectParam[2] = {6, 0};
static const u32 sUnkTable[116] = {
    0x1EC, 0x1EC, 0x1EC, 0x34, 0x1, 0x20, 0x1, 0x1EC,
    0x1, 0x1, 0x1, 0x1, 0x1, 0x2, 0xC, 0xC,
    0x2, 0x4, 0x4, 0x2, 0x2, 0x6, 0x18, 0x80,
    0x84, 0x4, 0x4, 0x2, 0xC, 0x2, 0x4, 0x8,
    0x4C, 0x4, 0x6, 0x80, 0x1C, 0x1C, 0x4, 0x4,
    0x8, 0x8, 0x4, 0xC, 0x2, 0x4, 0x2, 0x2,
    0x2, 0x8, 0x8, 0x8, 0x4, 0x4, 0x2, 0x2,
    0x10, 0x1EC, 0x10, 0x1EC, 0xC, 0x2, 0x4, 0x2E,
    0x2, 0x2E, 0x2, 0xC, 0x2, 0x4, 0x2, 0x4,
    0x8, 0x10, 0x8, 0xC, 0x2, 0x2, 0x4, 0x4,
    0x2, 0x2, 0x2, 0x4, 0x8, 0x8, 0x4, 0x8,
    0x4, 0x4, 0x4, 0x4, 0x4, 0x4, 0x4, 0x4,
    0x82, 0x4, 0x4, 0x20, 0x4, 0x1, 0x6, 0x4,
    0x1, 0x1, 0x1EC, 0x1070108, 0x109010A, 0x112012F, 0x1300140, 0xFFFF0000,
    0x1070108, 0x109010A, 0x12F0130, 0x140FFFF,
};
#endif

extern "C" {
char* strcpy(char* dst, const char* src);
char* strncpy(char* dst, const char* src, unsigned long n);
char* strcat(char* dst, const char* src);
unsigned long strlen(const char* s);
void* memcpy(void* dst, const void* src, unsigned long n);

void fn_3_8C00(Balloon* b);
void fn_3_8D24(Balloon* b);
void fn_3_ABF4(Balloon* b);
void fn_3_A580(Balloon* b, const char* message);
void fn_3_AC68(Balloon* b, const char* text);
void fn_3_ADA4(Balloon* b);
void fn_3_AE88(Balloon* b);
void fn_3_B0E4(Balloon* b, CCreature* owner);
void fn_3_B3A4(Balloon* b, CCreature* owner);
void fn_3_B598(Balloon* b, u8 on);
void fn_3_B5C8(Balloon* b, u8 on);
u8 fn_3_B5F8(Balloon* b, u16 c);
u32 fn_3_B9C0(Balloon* b);
int fn_3_BA28(Balloon* b, int line);
void fn_3_BA9C(Balloon* b);
u16 fn_8001C37C(u16 c, u16 mark); // a character with a voicing mark (main.dol)
u8 fn_3_2D8F8(CCreature* player);
void fn_3_84288();
void fn_3_842C8(const Vec3* pos, u8 a);
extern u16 lbl_3_data_1B298; // the creature in focus (Creature_2.cpp)
extern u8 lbl_3_data_5000;
}

extern CCreature* gLocalPlayer;

// The mFlags bits, loaded from memory (their definitions follow later).
extern const u16 sTyping;
extern const u16 sFlag2;

// A Shift-JIS lead byte, a control code (0xFD, 0xFE) or a whole character.
static inline bool IsLead(int c) {
    bool lead = 0;
    if (((u16)c >= 0x81 && (u16)c <= 0x9F) || ((u16)c >= 0xE0 && (u16)c <= 0xEF) || (u16)c == 0xFD ||
        (u16)c == 0xFE || (u16)c >= 0x100) {
        lead = 1;
    }
    return lead;
}

Balloon::Balloon() {
    fn_3_8C00(this);
}

extern "C" void fn_3_8C00(Balloon* b) {
    b->mLogPos = 0;
    b->unk104 = 0;
    b->mName[0] = 0;
    fn_3_8D24(b);
    fn_3_ABF4(b);
    char* buf = b->Buffer();
    buf[0] = 0;
    b->mPending = 0;
    b->mMode = 2;
    b->mFlags = 0;
    b->m198 = 0;
    b->m19A = 0;
    b->mF8 = 0;
    b->unk100 = 0;
    b->mWidth = b->Width();
}

s16 Balloon::Width() {
    return 30;
}

char* Balloon::Buffer() {
    return mBuffer;
}

void Balloon::Clear() {
    mLogPos = 0;
    unk104 = 0;
    fn_3_8D24(this);
    fn_3_ABF4(this);
    char* buf = Buffer();
    buf[0] = 0;
    mPending = 0;
    mMode = 2;
    mFlags = 0;
    m198 = 0;
    m19A = 0;
    unk100 = 0;
}

// Empties the lines.
extern "C" void fn_3_8D24(Balloon* b) {
    for (int i = 0; i < 3; i++) {
        b->SetLineChar(i, 0, 0);
    }
    b->mRestart = 0;
}

void Balloon::SetLineChar(int line, int i, char c) {
    mLines[line][i] = c;
}

#include "game/RelFrame.h"

// The characters typing makes no sound for.
static const u16 sSilent[7] = {0x8164, 0x8142, 0x8145, 0x8149, 0x8148, '\r', '\n'};
#ifndef MODULE_SERVER // (not in the server's copy)
// The balloon colours: by side, and for the wait mark.
static const TextColor sColorNeutral = {0xB4, 0xB4, 0xB4, 0x5A};
static const TextColor sColorEnemy = {0xB4, 0xB4, 0x6E, 0x5A};
static const TextColor sColorOther = {0xB4, 0x5A, 0x5A, 0x5A};
static const TextColor sColorAlly = {0x64, 0xB4, 0x64, 0x5A};
static const TextColor sColorMark = {0x80, 0x80, 0x80, 0x80};
#endif
// The screen edges a point was outside (loaded from memory). Weak, so that
// the code addresses them by symbol (as the original does) though they are
// defined above it.
#ifndef MODULE_SERVER // (the server defines them with the left edge)
__declspec(weak) extern const u16 sEdgeTop = 1;
__declspec(weak) extern const u16 sEdgeBottom = 2;
__declspec(weak) extern const u16 sEdgeRight = 8;
#endif

struct TexRect;
extern "C" {
void fn_8002FF78();
void fn_8002F36C();
void fn_8002F108();
void fn_8002FFD4();
void fn_8002FAA4(int count, int a, TextColor color);
void fn_8002FC3C(const TexRect* uv, s16 x0, s16 y0, s16 x1, s16 y1, s16 z);
void fn_8002FC38();
int fn_8002D72C(const char* text); // its width
int fn_8002DF28(s16 x, int y, int color, const char* format, ...);
void GXSetTevOp(int stage, int mode);
void GXSetAlphaCompare(int comp0, u8 ref0, int op, int comp1, u8 ref1);
void GXSetChanMatColor(int chan, TextColor color);
void GXProject(f32 x, f32 y, f32 z, const f32 mtx[3][4], const f32* pm, const f32* vp, f32* sx, f32* sy, f32* sz);
void PSVECScale(const void* src, void* dst, f32 scale);
u8 fn_3_21618(CCreature* c);
int fn_3_1F9BC(CCreature* c); // its side: 0 neutral, 1 enemy, 2 other
u16 fn_3_B714(f32* x, f32* y, u8* visible);
extern s16 lbl_804D7CDC; // text size (main.dol)
extern s16 lbl_804D7CE6;
extern TextColor lbl_804D5C8C; // the text colours (main.dol)
extern TextColor lbl_804D5C94;
extern TextColor lbl_804D5C98;
extern TextColor lbl_804D5C9C;
extern const TexRect lbl_800F47C8; // the wait mark
}
extern f32 gTFHViewMtx[3][4];
extern "C" void fn_3_99D4(int x, int y, int w, int h, bool tail, const TextColor* color, int tabW, int tabH,
                          u32 tailX);
#define CAM(T, off) (*(T*)((u8*)&gCamera + CAM_OFS(off)))
#ifndef MODULE_SERVER // (not in the server's copy)
void Balloon::Draw(CCreature* owner, int height) {
    fn_8002FF78();
    fn_8002F36C();
    fn_8002F108();
    GXSetTevOp(0, 0);
    GXSetAlphaCompare(7, 0, 0, 7, 0);
    fn_8002F36C();
    int lines = fn_3_B9C0(this);
    int logs = 0;
    for (int i = 0; i < 3; i++) {
        if (LogLine(i)[0]) {
            logs++;
        }
    }
    int h;
    if (logs + lines != 0) {
        if (mF8 != 0) {
            if (mF8 / 4 == height / 4) {
                mF8 = height;
            } else {
                mF8 = height > mF8 ? mF8 + 2 : mF8 - 2;
            }
        } else {
            mF8 = height;
        }
        h = mF8;
    } else {
        h = height;
        mF8 = 0;
    }
    int rows = (h - 32) / 16;
    int nameSize = (0.5f + 0.8f * (h - 32)) / 16.0f;
    if (nameSize < 4) {
        nameSize = 4;
    }
    lbl_804D7CDC = h - 32;
    int width = 0;
    int line;
    for (line = 0; line < 3; line++) {
        if (!Line(line)[0]) {
            break;
        }
        int w = fn_8002D72C(Line(line));
        if (width < w) {
            width = w;
        }
    }
    int logCount = 0;
    for (int i = 0; i < 3; i++) {
        char* l = LogLine(i);
        if (l[0]) {
            int w = fn_8002D72C(l);
            if (width < w) {
                width = w;
            }
            logCount++;
        }
    }
    f32 sx;
    f32 sy;
    f32 sz;
    GXProject(mPos18[0], mPos18[1], mPos18[2], gTFHViewMtx, sProjection, sViewport, &sx, &sy, &sz);
    u8 visible = 1;
    u16 off = fn_3_B714(&sx, &sy, &visible);
    u8 behind = 0;
    if (off) {
        f32 side = mPos18[0] * sPlane[0] + mPos18[1] * sPlane[1] + mPos18[2] * sPlane[2] +
                   sPlane[3];
        if ((sPlaneD <= 0.0f && side > 0.0f) || (sPlaneD >= 0.0f && side < 0.0f)) {
            behind = 1;
        }
    }
    Vec3 up;
    PSVECScale(sUp, &up, mHeight);
    f32 bx;
    f32 by;
    f32 bz;
    if (!behind) {
        GXProject(mPos[0] + up.x, mPos[1] + up.y, mPos[2] + up.z, gTFHViewMtx, sProjection, sViewport,
                  &bx, &by, &bz);
    } else {
        GXProject(mPos[0] + up.x, mPos[1] + up.y, up.z + CAM(f32, 0x130), gTFHViewMtx, sProjection,
                  sViewport, &bx, &by, &bz);
    }
    int boxW = width;
    if (width < rows * 5) {
        boxW = rows * 5;
    }
    int lineH = rows + 2;
    int textH = (line + logCount) * lineH + 16;
    int tabW = 0;
    int tabH = 0;
    bx -= rows * 2;
    by -= lineH * 3;
    f32 boxWidth = boxW + 16;
    f32 boxHeight = textH;
    sx = bx;
    sy = by;
    if (!mHideName && mName[0]) {
        lbl_804D7CDC = (s16)nameSize * 16;
        lbl_804D7CE6 = 2;
        tabW = fn_8002D72C(mName) + 16;
        tabH = nameSize + 1;
        if (tabW > boxWidth) {
            boxWidth = tabW + 8;
        }
    }
    if (bx > 304.0f) {
        bx = bx - rows * (5.0f * ((bx - 304.0f) / 320.0f));
    }
    visible = 1;
    u16 edges = fn_3_B714(&bx, &by, &visible);
    u16 offScreen = edges;
    f32 inner = boxHeight - 16.0f;
    if (by < 38.0f) {
        by = 38.0f;
        edges |= sEdgeTop;
    } else if (by + inner > 440.0f) {
        by = 440.0f - inner;
        edges |= sEdgeBottom;
    }
    if (bx < 16.0f) {
        bx = 16.0f;
    } else if (-16.0f + bx > 624.0f) {
        bx = 640.0f;
        edges |= sEdgeRight;
    }
    f32 left = bx;
    u8 right = 0;
    if (left > 304.0f) {
        right = 1;
    }
    if (offScreen) {
        tabH = 0;
        tabW = 0;
    }
    if (left + boxWidth - 16.0f > 624.0f) {
        left = 16.0f + (624.0f - boxWidth);
    }
    f32 top = by;
    if (unk104 || logCount != 0) {
        TextColor other = sColorEnemy;
        TextColor color;
        if (owner->unk2 == 0x249) {
            color = sColorAlly;
        } else if (owner->unk2 == 8 && fn_3_21618(owner)) {
            color = sColorAlly;
        } else {
            switch (fn_3_1F9BC(owner)) {
            case 0:
                color = sColorNeutral;
                break;
            case 1:
                color = other;
                break;
            case 2:
                color = sColorOther;
                break;
            }
        }
        int tailX;
        if (right) {
            tailX = sx > bx ? 16.0f + (sx - bx) : 16.0f;
        } else if (edges & 4) {
            tailX = 16;
        } else if (edges & 8) {
            tailX = sx > bx ? 16.0f + (sx - bx) : 16.0f;
        } else {
            tailX = 16;
        }
        u32 boxH = boxHeight;
        u32 boxWW = boxWidth;
        fn_3_99D4((int)(left - 8.0f), (int)(top - 8.0f), boxWW, boxH, visible && !offScreen && line < 3, &color,
                  tabW, tabH, tailX);
    }
    fn_8002FFD4();
    if (owner->unk2 == 8 && fn_3_21618(owner)) {
        GXSetChanMatColor(4, lbl_804D5C94);
    } else {
        GXSetChanMatColor(4, lbl_804D5C8C);
    }
    lbl_804D7CDC = h - 32;
    for (int i = 0; i < line; i++) {
        fn_8002DF28(left, top + i * lineH, 0, Line(i));
    }
    GXSetChanMatColor(4, lbl_804D5C9C);
    int k = mLogPos;
    for (int i = 0; i < logCount;) {
        char* l = LogLine(k);
        if (l[0]) {
            fn_8002DF28(left, top + i * lineH, 0, l);
            i++;
        }
        k = (k + 1) % 3;
    }
    if (mName[0] && (unk104 || logCount + line != 0) && !mHideName && !offScreen) {
        fn_8002FFD4();
        GXSetChanMatColor(4, lbl_804D5C98);
        lbl_804D7CDC = nameSize * 16;
        fn_8002DF28(left, top - nameSize - 2.0f, 0, mName);
    }
    if (unk104 && (mFlags & 1) && mMode == 0) {
        bx = (left - 8.0f) + boxWidth / 2.0f;
        by = (top - 8.0f) + textH;
        fn_8002FF78();
        fn_8002F108();
        fn_8002FAA4(1, 3, sColorMark);
        fn_8002FC3C(&lbl_800F47C8, bx - 12.0f, (by - 12.0f) + mBlinkFrame, 12.0f + bx, (12.0f + by) + mBlinkFrame, 0);
        fn_8002FC38();
    }
}
#endif

char* Balloon::Line(int line) {
    return mLines[line];
}

char* Balloon::LogLine(int line) {
    return mLog[line];
}

// The balloon frame's pieces (main.dol).
extern "C" {
extern const TexRect lbl_800F49E8; // top left
extern const TexRect lbl_800F49F8; // top right
extern const TexRect lbl_800F4A08; // bottom left
extern const TexRect lbl_800F4A18; // bottom right
extern const TexRect lbl_800F4A28; // top
extern const TexRect lbl_800F4A38; // bottom
extern const TexRect lbl_800F4A48; // left
extern const TexRect lbl_800F4A58; // right
extern const TexRect lbl_800F4A68; // the tail
extern const TexRect lbl_800F4A78; // inside
}

// The balloon's frame, with the name's tab on top and the tail below.
extern "C" void fn_3_99D4(int x, int y, int w, int h, bool tail, const TextColor* color, int tabW, int tabH,
                          u32 tailX) {
    int count = 9;
    if (tail) {
        count = 10;
    }
    if (tabW > 0 && tabH > 0) {
        count += 5;
    }
    fn_8002FF78();
    fn_8002F108();
    fn_8002FAA4(count, 3, *color);
    if (tabW <= 0 || tabH <= 0) {
        fn_8002FC3C(&lbl_800F49E8, x, y, x + 8, y + 8, 0);
    }
    int right = x + w;
    int innerRight;
    fn_8002FC3C(&lbl_800F4A28, x + 8, y, innerRight = right - 8, y + 8, 0);
    fn_8002FC3C(&lbl_800F49F8, innerRight, y, right, y + 8, 0);
    int bottom = y + h;
    int innerBottom;
    fn_8002FC3C(&lbl_800F4A48, x, y + 8, x + 8, innerBottom = bottom - 8, 0);
    fn_8002FC3C(&lbl_800F4A78, x + 8, y + 8, innerRight, innerBottom, 0);
    fn_8002FC3C(&lbl_800F4A58, innerRight, y + 8, right, innerBottom, 0);
    fn_8002FC3C(&lbl_800F4A08, x, innerBottom, x + 8, bottom, 0);
    fn_8002FC3C(&lbl_800F4A38, x + 8, innerBottom, innerRight, bottom, 0);
    fn_8002FC3C(&lbl_800F4A18, innerRight, innerBottom, right, bottom, 0);
    if (tabW > 0 && tabH > 0) {
        int top;
        int edge;
        int tabBottom = y + 3;
        top = tabBottom - tabH;
        edge = top + 8;
        fn_8002FC3C(&lbl_800F49E8, x, top, x + 8, edge, 0);
        int tabRight = x + tabW;
        int tabInner;
        fn_8002FC3C(&lbl_800F4A28, x + 8, top, tabInner = tabRight - 8, edge, 0);
        fn_8002FC3C(&lbl_800F49F8, tabInner, top, tabRight, edge, 0);
        fn_8002FC3C(&lbl_800F4A48, x, edge, x + 8, y + 8, 0);
        fn_8002FC3C(&lbl_800F4A78, x + 8, edge, tabInner, tabBottom, 0);
        fn_8002FC3C(&lbl_800F4A58, tabInner, edge, tabRight, tabBottom, 0);
    }
    if (tail) {
        if (tailX > w - 32) {
            tailX = w - 32;
        }
        int tx = x + tailX;
        fn_8002FC3C(&lbl_800F4A68, tx, bottom - 4, tx + 0x18, bottom + 0xC, 0);
    }
    fn_8002FC38();
}

// Counts down the shown time and the log's, blinks the wait mark, and
// types on.
extern "C" void fn_3_9D1C(Balloon* b, CCreature* owner) {
    if (b->unk104 && !b->mPending && b->unk100 > 0 && --b->unk100 <= 0) {
        fn_3_8D24(b);
        b->mLogPos = 0;
        fn_3_ABF4(b);
        fn_3_BA9C(b);
    }
    if (b->mLogTimer > 0 && --b->mLogTimer <= 0) {
        fn_3_ADA4(b);
        b->mLogTimer = 300;
    }
    if (b->unk104 && (b->mFlags & 1)) {
        if (--b->mBlink < 0) {
            b->mBlink = 6;
            if (++b->mBlinkFrame > 2) {
                b->mBlinkFrame = 0;
            }
        }
    }
    fn_3_B0E4(b, owner);
}

struct ObjectRange {
    ObjectRange(Camera* area);
    void Next();

    CCreature** mBegin;
    CCreature** mEnd;
    CCreature** mCur;
};

// Updates every creature's balloon.
#ifndef MODULE_SERVER // (not in the server's copy)
extern "C" void fn_3_9E24() {
    for (ObjectRange r = ObjectRange(&gCamera); r.mCur < r.mEnd;) {
        CCreature* c = *r.mCur;
        r.Next();
        fn_3_9D1C(c->GetBalloon(), c);
    }
}
#endif

// Sorts farthest first.
#ifndef MODULE_SERVER // (not in the server's copy)
extern "C" int fn_3_A48C(const f32* a, const f32* b) {
    if (*a < *b) {
        return 1;
    }
    if (*a > *b) {
        return -1;
    }
    return 0;
}
#endif

extern "C" {
void PSMTXInverse(const f32 src[3][4], f32 inv[3][4]);
void PSMTXMultVecSR(const f32 m[3][4], const void* src, void* dst);
void GXSetProjection(const f32 m[4][4], int type);
void GXGetProjectionv(f32* p);
void GXGetViewportv(f32* viewport);
void qsort(void* base, unsigned long n, unsigned long size, int (*compare)(const f32*, const f32*));
double sin(double x);
double cos(double x);
extern u8 lbl_3_bss_5B748; // the camera is free (placeholder)
}
struct Plane;
void MakePlane(Plane* out, const Vec3* a, const Vec3* b, const Vec3* c); // the plane through three points (Geometry002CAC.cpp)
extern f32 gTFHProjMtx[4][4];
extern int gTFHProjection;


// A balloon to draw, by its distance.
struct BalloonEntry {
    f32 mDistance;
    Balloon* mBalloon;
    CCreature* mOwner;
    f32 mHeight;
};

#ifndef MODULE_SERVER // (not in the server's copy)
// The square root of a positive value (the caller checks).
static inline f32 SqrtF(f32 x) {
    double guess = __frsqrte((double)x);
    guess = 0.5 * guess * (3.0 - guess * guess * x);
    guess = 0.5 * guess * (3.0 - guess * guess * x);
    guess = 0.5 * guess * (3.0 - guess * guess * x);
    volatile f32 y = (f32)(x * guess);
    return y;
}

// (as server unk_09DB68.cpp has them)
static inline f32 Min(f32 limit, f32 v) {
    return v < limit ? v : limit;
}

static inline f32 Max(f32 limit, f32 v) {
    return v > limit ? v : limit;
}
#endif

// Draws the balloons of the creatures around a point, farthest first:
// names only within range, balloons higher the farther they are.
#ifndef MODULE_SERVER // (not in the server's copy)
extern "C" void fn_3_9EA0(f32 x, f32 z, f32 range, f32 nearHeight, f32 farHeight) {
    BalloonEntry entries[65];
    int count = 0;
    for (ObjectRange r = ObjectRange(&gCamera); r.mCur < r.mEnd;) {
        CCreature* c = *r.mCur;
        r.Next();
        BalloonEntry* e = &entries[count];
        if (!c->FieldCheckA()) {
            continue;
        }
        e->mBalloon = c->GetBalloon();
        f32 dx = __fabs(x - c->mPos.x);
        f32 dz = __fabs(z - c->mPos.y);
        f32 d = dx * dx + dz * dz;
        if (d > 0.0f) {
            d = SqrtF(d);
        }
        e->mDistance = d;
        e->mBalloon->mHideName = e->mDistance > range ? 1 : 0;
        e->mOwner = c;
        if (e->mBalloon->mHideName) {
            s16 h = lbl_3_data_5000 ? 128.0f : nearHeight;
            e->mBalloon->mF8 = h;
            e->mHeight = h;
        } else {
            f32 t = Max(0.0f, Min(1.0f, (e->mDistance - 10.0f) / range));
            f32 h = nearHeight + t * (farHeight - nearHeight);
            if (h < 128.0f) {
                h = 128.0f;
            }
            e->mHeight = h;
        }
        count++;
    }
    if (count > 1) {
        qsort(entries, count, sizeof(BalloonEntry), fn_3_A48C);
    }
    f32 inverse[3][4];
    PSMTXInverse(gTFHViewMtx, inverse);
    struct {
        f32 x, y, z;
    } up = {0.0f, 1.0f, 0.0f};
    PSMTXMultVecSR(inverse, &up, sUp);
    GXSetProjection(gTFHProjMtx, gTFHProjection);
    GXGetProjectionv(sProjection);
    GXGetViewportv(sViewport);
    fn_8002FF78();
    Camera* cam = &gCamera;
    Vec3 eye(cam->mFollow.mCur.mFocus.x, cam->mFollow.mCur.mFocus.y, cam->mFollow.mCur.mFocus.z);
    f32 yaw = cam->mFollow.mRoll;
    if (yaw > 0.0f) {
        yaw = 90.0f + yaw;
    } else {
        yaw = yaw - 90.0f;
    }
    while (yaw < 0.0f) {
        yaw += 360.0f;
    }
    while (yaw > 360.0f) {
        yaw -= 360.0f;
    }
    f32 angle = 6.2831855f * -yaw / 360.0f;
    f32 sn = sin(angle);
    f32 cs = cos(angle);
    Vec3 side;
    side.y = eye.y;
    side.x = eye.x + 10.0f * sn;
    side.z = eye.z + 10.0f * cs;
    Vec3 above;
    above.x = eye.x;
    above.y = 100.0f + eye.y;
    above.z = eye.z;
    MakePlane((Plane*)sPlane, &eye, &side, &above);
    sPlaneD = sPlane[0] * cam->mFollow.mCur.mTarget.x + sPlane[1] * cam->mFollow.mCur.mTarget.y +
              sPlane[2] * cam->mFollow.mCur.mTarget.z + sPlane[3];
    for (int i = 0; i < count; i++) {
        entries[i].mBalloon->Draw(entries[i].mOwner, (int)entries[i].mHeight);
    }
}
#endif

// The draw pass: around the local player (or the free camera's target).
#ifndef MODULE_SERVER // (not in the server's copy)
extern "C" void fn_3_A328() {
    f32 x;
    f32 z;
    f32 range;
    f32 nearHeight;
    f32 farHeight;
    if (lbl_3_bss_5B748) {
        range = 50.0f;
        x = CAM(f32, 0x134);
        z = CAM(f32, 0x13C);
        if (lbl_3_data_5000) {
            nearHeight = 320.0f;
            farHeight = 192.0f;
        } else {
            farHeight = 320.0f;
            nearHeight = farHeight;
        }
    } else {
        x = gLocalPlayer->mPos.x;
        z = gLocalPlayer->mPos.y;
        if (((u8*)gLocalPlayer->V4C())[5] == 8) {
            range = 100.0f;
        } else {
            range = 50.0f;
        }
        if (((u8*)gLocalPlayer->V4C())[5] == 8) {
            nearHeight = 320.0f;
            farHeight = 192.0f;
        } else if (((u8*)gLocalPlayer->V4C())[5] == 7) {
            nearHeight = 224.0f;
            farHeight = 64.0f;
        } else {
            nearHeight = 320.0f;
            farHeight = 192.0f;
        }
    }
    fn_3_9EA0(x, z, range, nearHeight, farHeight);
}
#endif

// The next character of a message (two bytes for a lead byte or '#').
extern "C" u16 fn_3_A4B8(const char* s, const char** next) {
    u8 b = *(const u8*)s++;
    u16 c = b;
    if (IsLead(b) || c == '#') { // a two-byte character or a #-code
        c <<= 8;
        c |= *(const u8*)s++;
    }
    *next = s;
    return c;
}

#if defined(MODULE_ALONE) || defined(MODULE_SERVER)
// Skips past the next page mark.
extern "C" const char* fn_2_97B8(const char* s) {
    const char* next;
    while (*s) {
        u16 c = fn_3_A4B8(s, &next);
        s = next;
        // (two tests: the original does not fold them into a range)
        if (c == 0x81A4) {
            break;
        }
        if (c == 0x81A5) {
            break;
        }
    }
    return s;
}
#endif

void Balloon::Set(const void* message) {
    fn_3_8D24(this);
    fn_3_A580(this, (const char*)message);
}

// Shows a message at once: its characters, and whether it stays.
extern "C" void fn_3_A580(Balloon* b, const char* message) {
    u16 mark = 0;
    const char* next;
    u16 c = fn_3_A4B8(message, &next);
    while (c) {
        if (c == 0x81A1 || c == 0x819A) {
            mark = c;
        } else if (c != 0x81A5 && c != 0x81A4) {
            u8 hi = c >> 8; // 0xFE, 0xFD: control codes, not shown
            if (hi != 0xFE && hi != 0xFD) {
                b->AddIcon(c);
            }
        } else if (c == 0x81A5) {
            b->mRestart = 1;
        }
        c = fn_3_A4B8(next, &next);
    }
    if (mark == 0x819A) {
        b->unk100 = 0;
    } else {
        b->unk100 = 90;
    }
}

// Adds a character, wrapping and scrolling the lines.
#pragma push
#pragma opt_common_subs off
void Balloon::AddIcon(u16 c) {
    int line;
    int col;
    unk100 = 0;
    if (mRestart) {
        fn_3_8D24(this);
        mLogPos = 0;
        col = 0;
        line = 0;
        fn_3_ABF4(this);
    } else {
        for (line = 0; line < 2; line++) {
            if (!Line(line + 1)[0]) {
                break;
            }
        }
        char* s = Line(line);
        char* p = s;
        int width = mWidth;
        col = 0;
        for (int k = width; k > 0; k--) {
            if (!*p) {
                break;
            }
            if (*p == '\n') {
                col = 0;
                line++;
                break;
            }
            col++;
            p++;
        }
        if (col >= width || (IsLead(c) && col >= width - 1)) {
            s[col] = 0;
            line++;
            col = 0;
        }
    }
    if (c == '\n') {
        char* l = Line(line);
        if (col != 0) {
            l[col] = '\n';
            col++;
        }
        l[col] = 0;
        return;
    }
    char* at;
    if (c == 0x814A || c == 0x814B || c == 0x81A0) {
        // A voicing mark joins the character before it.
        if (col == 0) {
            at = Line(line - 1);
            if (line > 0) {
                at = fn_3_BA28(this, line - 1) + at - 2;
            } else {
                at = 0;
            }
        } else if (line >= 3) {
            at = Line(2);
            at = fn_3_BA28(this, 2) + at - 2;
        } else {
            at = col + Line(line) - 2;
        }
        if (at) {
            u16 prev = *(u16*)at;
            if (!IsLead(prev)) {
                while (true) {
                }
            }
            c = fn_8001C37C(prev, c);
        }
    } else {
        if (line >= 3) {
            fn_3_AC68(this, Line(0));
            for (int i = 1; i < 3; i++) {
                SetLine(i - 1, Line(i));
            }
            col = 0;
            line--;
        }
        at = Line(line) + col;
    }
    if (at) {
        if (IsLead(c)) {
            *(u16*)at = c;
            at += 2;
        } else if (((c >> 8) & 0xFF) == '#') {
            *(u16*)at = c;
            at += 2;
        } else {
            *at = c;
            at++;
        }
        *at = 0;
        unk104 = 1;
    }
}
#pragma pop

void Balloon::SetLine(int line, const char* text) {
    strcpy(mLines[line], text);
}

// Takes the last character back off.
void Balloon::ClearIcon() {
    int line;
    unk100 = 0;
    for (line = 0; line < 2; line++) {
        if (!Line(line + 1)[0]) {
            break;
        }
    }
    char* s = Line(line);
    u8 lead = 0;
    char* p = s;
    int width = mWidth;
    int n = 0;
    while (n < width) {
        if (!*p) {
            break;
        }
        if (IsLead(*p)) {
            lead = 1;
            n++;
            p++;
        } else {
            lead = 0;
        }
        n++;
        p++;
    }
    if (n > 0) {
        int k = n - 1;
        if (lead) {
            k = n - 2;
        }
        if (k < 0) {
            while (true) {
            }
        }
        s[k] = 0;
        s[k + 1] = 0;
    }
}

// Empties the log.
extern "C" void fn_3_ABF4(Balloon* b) {
    for (int i = 0; i < 3; i++) {
        b->SetLogChar(i, 0, 0);
    }
}

void Balloon::SetLogChar(int line, int i, char c) {
    mLog[line][i] = c;
}

// Adds text to the log, as many lines as it takes.
// Copies as much of src as fits in width columns, not splitting a two-byte
// character; returns the bytes taken.
static inline int CopyFitting(char* dst, const char* src, int width) {
    int n = (u16)strlen(src);
    if (n <= width) {
        strcpy(dst, src);
        return n;
    }
    u8 lead = 0;
    n = 0;
    for (int k = 0; k < width; k++) {
        *dst = *src++;
        if (!lead) {
            if (*(u8*)dst >= 0x80) {
                lead = 1;
                if (n >= width - 1) {
                    break;
                }
            }
        } else {
            lead = 0;
        }
        n++;
        dst++;
    }
    *dst = 0;
    return n;
}

extern "C" void fn_3_AC68(Balloon* b, const char* text) {
    int length = strlen(text);
    int pos = 0;
    while (pos < length) {
        pos += CopyFitting(b->LogLine(b->mLogPos), text + pos, b->LogWidth());
        b->mLogPos = (b->mLogPos + 1) % 3;
    }
    b->mLogTimer = 300;
}

s16 Balloon::LogWidth() {
    return 30;
}

// Drops the oldest log line.
extern "C" void fn_3_ADA4(Balloon* b) {
    int i = b->mLogPos;
    for (int left = 2; left > 0; left--) {
        if (!b->LogLine(i)[0]) {
            break;
        }
        i = (i + 1) % 3;
    }
    b->SetLogChar(i, 0, 0);
    b->mLogPos = (i + 1) % 3;
}

extern "C" void fn_3_AE54(Balloon* b) {
    fn_3_AE88(b);
    b->unk100 = 90;
}

// Shows the rest of the pending message at once.
extern "C" void fn_3_AE88(Balloon* b) {
    if (b->mPending) {
        fn_3_A580(b, b->mPending);
        b->mPending = 0;
    }
    fn_3_B598(b, 0);
    b->m198 = 0;
}

// The lines joined.
#ifndef MODULE_SERVER // (not in the server's copy)
extern "C" void fn_3_AEDC(Balloon* b, char* out) {
    out[0] = 0;
    for (int i = 0; i < 3; i++) {
        if (!b->Line(i)[0]) {
            break;
        }
        strcat(out, b->Line(i));
    }
}
#endif

// Starts typing a message (mode 0 talking, 1, 2 free).
extern "C" void fn_3_AF70(Balloon* b, int length, const char* text, int mode, u8 flag2, u8 keep) {
    if (b->mPending) {
        if (mode == 2 && b->mMode != 2) {
            return;
        }
        if (*b->mPending) {
            fn_3_A580(b, b->mPending);
        }
    }
    b->mMode = mode;
    if (!keep) {
        fn_3_8D24(b);
        b->mSpeed = 1;
        b->mLogPos = 0;
        fn_3_ABF4(b);
    }
    char* buffer = b->Buffer();
    if (length >= b->BufferSize()) {
        while (true) {
        }
    }
    strncpy(buffer, text, length);
    buffer[length] = 0;
    b->mFlags = 0;
    fn_3_B5C8(b, flag2);
    b->mPending = buffer;
    b->mWait = 0;
    b->m198 = 0;
    b->mBlink = 6;
    b->mBlinkFrame = 0;
}

s16 Balloon::BufferSize() {
    return 0x78;
}

extern "C" void fn_3_B0A0(Balloon* b) {
    b->mPending = 0;
    b->Set("");
    b->unk104 = 0;
}

// Types the pending message on: control codes, then one character.
extern "C" void fn_3_B0E4(Balloon* b, CCreature* owner) {
    if (!b->mPending) {
        return;
    }
    if (b->mFlags & 1) {
        if (b->mMode == 0) {
#ifndef MODULE_SERVER
            fn_3_B3A4(b, owner);
#endif
            return;
        }
        if (b->mMode == 1) {
            return;
        }
    }
    if (b->mWait > 1) {
        b->mWait--;
        return;
    }
#ifndef MODULE_SERVER
    CCreature* me = gLocalPlayer;
#endif
    int c;
    u8 quiet = 0;
    while (true) {
        const char* next;
        u16 ch = fn_3_A4B8(b->mPending, &next);
        c = ch;
        if (c == 0) {
#ifndef MODULE_SERVER
            if (b->mMode == 0) {
                u16 myId = me->mId;
                u16 id = owner->mId;
                if (NetMsgBegin(0x158)) {
                    NetMsgWriteU16(id);
                    NetMsgWriteU16(myId);
                    NetMsgEnd();
                }
            }
#endif
            if (quiet) {
                b->unk100 = 0;
            } else {
                b->unk100 = 90;
            }
            b->mPending = 0;
            return;
        }
        b->mPending = next;
        fn_3_B598(b, 0);
        b->m19A = 0;
        switch (c) {
        case 0x81A1:
            fn_3_8D24(b);
            b->mLogPos = 0;
            fn_3_ABF4(b);
            quiet = 0;
            b->unk104 = 0;
            continue;
        case 0x819A:
            quiet = 1;
            continue;
        case 0x81A5:
            b->mRestart = 1;
        case 0x81A4:
            if (b->mMode != 2) {
                fn_3_B598(b, 1);
                b->mBlink = 6;
                b->mBlinkFrame = 0;
                b->m198 = 0;
                b->mWait = 1;
#ifdef MODULE_SERVER
                b->m19A = 90;
#else
                if (fn_3_2D8F8(me)) {
                    b->m19A = 90;
                } else {
                    b->m19A = 900;
                }
#endif
            }
            b->unk100 = 0;
            return;
        }
        switch (c >> 8) {
        case 0xFE:
            b->mWait = c & 0xFF;
            return;
        case 0xFD:
            b->mWait = b->mSpeed = c & 0xFF;
            continue;
        case '#':
            b->AddIcon(ch);
            continue;
        }
        b->AddIcon(ch);
        b->mWait = b->mSpeed;
#ifndef MODULE_SERVER
        if (fn_3_B5F8(b, c)) {
            if (lbl_3_data_1B298 == owner->mId) {
                fn_3_84288();
            } else {
                const Vec3& pos = owner->GetPosition();
                fn_3_842C8(&pos, lbl_3_data_5000);
            }
        }
#endif
        return;
    }
}

#include "game/main/Pad.h"

// Talking: waits for the player to page on (or skip) and tells the host.
#ifndef MODULE_SERVER // (not in the server's copy)
extern "C" void fn_3_B3A4(Balloon* b, CCreature* owner) {
    if (!(b->mFlags & 1) || b->mMode != 0) {
        return;
    }
    if (b->m198 > 0) {
        b->m198--;
    }
    if (b->m198 > 0) {
        return;
    }
    CCreature* me = gLocalPlayer;
    PlayerPad pad = *(PlayerPad*)((u8*)me + 0x418);
    u8 fast = fn_3_2D8F8(me);
    if (b->mFlags & 2) {
        if (fast || PadCancelHeld(&pad)) {
            u16 myId = me->mId;
            u16 id = owner->mId;
            if (NetMsgBegin(0x159)) {
                NetMsgWriteU16(id);
                NetMsgWriteU16(myId);
                NetMsgEnd();
            }
            b->m198 = 30;
            return;
        }
    }
    u8 timeout = 0;
#ifdef MODULE_ALONE
    // Offline the timeout only runs while fn_3_2D8F8 holds; online it always does.
    if (fast)
#endif
    {
        if (b->m19A > 0) {
            b->m19A--;
        }
        if (b->m19A <= 0) {
            timeout = 1;
        }
    }
    if (timeout || PadConfirmHeld(&pad) || (u8)(fn_80022DE0(&pad) ? (lbl_8030A138[pad.mPort].mPressed >> 9) & 1 : 0)) {
        u16 myId = me->mId;
        u16 id = owner->mId;
        if (NetMsgBegin(0x158)) {
            NetMsgWriteU16(id);
            NetMsgWriteU16(myId);
            NetMsgEnd();
        }
        b->m198 = 30;
    }
}
#endif

// The flags (typing, 2) and the left screen edge.
__declspec(weak) extern const u16 sTyping = 1;
__declspec(weak) extern const u16 sFlag2 = 2;
__declspec(weak) extern const u16 sEdgeLeft = 4;
#ifdef MODULE_SERVER
__declspec(weak) extern const u16 sEdgeRight = 8;
__declspec(weak) extern const u16 sEdgeTop = 1;
__declspec(weak) extern const u16 sEdgeBottom = 2;
#endif

extern "C" void fn_3_B598(Balloon* b, u8 on) {
    if (on) {
        b->mFlags |= sTyping;
    } else {
        b->mFlags &= ~1;
    }
}

extern "C" void fn_3_B5C8(Balloon* b, u8 on) {
    if (on) {
        b->mFlags |= sFlag2;
    } else {
        b->mFlags &= ~2;
    }
}


// Whether a character makes the typing sound.
#ifndef MODULE_SERVER // (not in the server's copy)
extern "C" u8 fn_3_B5F8(Balloon* b, u16 c) {
    for (int i = 0; i < 7; i++) {
        if (c == sSilent[i]) {
            return 0;
        }
    }
    return 1;
}
#endif

// The name, cut before a split double-byte character.
#ifndef MODULE_SERVER // (not in the server's copy)
void Balloon::SetText(const char* name) {
    memcpy(mName, name, 0x14);
    int last = -1;
    const char* p = name;
    for (int i = 0; i < 0x14;) {
        u8 b = *(const u8*)p;
        if (IsLead(b)) {
            last = i;
            p += 2;
            i += 2;
        } else {
            p++;
            i++;
        }
    }
    if (last == 0x13) {
        mName[0x13] = 0;
    }
    mName[0x14] = 0;
}
#endif

// The screen edges a point was outside (loaded from memory).
extern const u16 sEdgeTop;
extern const u16 sEdgeBottom;
extern const u16 sEdgeLeft;
extern const u16 sEdgeRight;

// Keeps a balloon's point on screen: which edges it was past. A point off
// screen is moved along the line from the centre (and is not visible).
extern "C" u16 fn_3_B714(f32* x, f32* y, u8* visible) {
    u16 edges = 0;
    if (*y < 38.0f) {
        edges = 1;
    } else if (*y > 440.0f) {
        edges = 2;
    }
    if (*x < 16.0f) {
        edges |= sEdgeLeft;
    } else if (*x > 624.0f) {
        edges |= sEdgeRight;
    }
    if (edges) {
        f32 dx = *x - 320.0f;
        f32 dy = *y - 239.0f;
        f32 ax = dx;
        f32 ay = dy;
        if (0.0f == dx) {
            *y = (edges & 1) ? 38.0f : 440.0f;
        } else if (0.0f == dy) {
            *x = (edges & 4) ? 16.0f : 624.0f;
        } else {
            if (edges & 1) {
                ax = dx / dy * -201.0f;
            }
            if (edges & 2) {
                ax = dx / dy * 201.0f;
            }
            if (ax < -304.0f) {
                edges |= sEdgeLeft;
            } else if (ax + 0.0f > 304.0f) {
                edges |= sEdgeRight;
            } else {
                *x = ax + 320.0f;
                if (edges & 1) {
                    *y = 38.0f;
                }
                if (edges & 2) {
                    *y = 440.0f;
                }
                edges ^= 0xC;
            }
            if (edges & 4) {
                ay = dy / dx * -304.0f;
            }
            if (edges & 8) {
                ay = dy / dx * 304.0f;
            }
            if (ay < -201.0f) {
                edges |= sEdgeTop;
            } else if (ay > 201.0f) {
                edges |= sEdgeBottom;
            } else {
                *y = ay + 239.0f;
                if (edges & 4) {
                    *x = 16.0f;
                }
                if (edges & 8) {
                    *x = 624.0f;
                }
                edges ^= 3;
            }
            if (*y < 38.0f) {
                *y = 38.0f;
                *visible = 0;
            } else if (*y + 0.0f > 440.0f) {
                *y = 440.0f;
                *visible = 0;
            }
            if (*x < 16.0f) {
                *x = 16.0f;
                *visible = 0;
            } else if (*x + 0.0f > 624.0f) {
                *x = 624.0f;
                *visible = 0;
            }
        }
    }
    return edges;
}

// The lines in use.
extern "C" u32 fn_3_B9C0(Balloon* b) {
    int i;
    for (i = 0; i < 3; i++) {
        if (!b->Line(i)[0]) {
            break;
        }
    }
    return i;
}

// A line's length.
extern "C" int fn_3_BA28(Balloon* b, int line) {
    char* s = b->Line(line);
    int max = b->mWidth + 1;
    int n = 0;
    for (int k = max; k > 0; k--) {
        if (!*s) {
            break;
        }
        n++;
        s++;
    }
    if (n == max) {
        while (true) {
        }
    }
    return n;
}

// Hides an empty balloon.
extern "C" void fn_3_BA9C(Balloon* b) {
    if (fn_3_B9C0(b) == 0) {
        b->unk104 = 0;
        b->unk100 = 0;
    }
}

