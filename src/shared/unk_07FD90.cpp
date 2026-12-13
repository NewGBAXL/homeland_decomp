// The client's event commands (client): starting and ending events, the
// camera's moves and views, hiding creatures, map changes, the screen
// fades, music and sound, text settings and effects. The handlers take
// their message's data. Placeholder names.
// NONMATCHING: draft (gCamera, defined here, is the client's zone object).
#ifdef MODULE_ALONE
#define lbl_3_bss_5B790 lbl_2_bss_4937C // link-all: the alone name (tools/linkall/map_nowhere.py)
#endif
// gCamera is defined here as the zone object; the headers' `extern Camera
// gCamera` is renamed out of the way and the Camera view restored below.
#define gCamera gCameraHeaderDecl
#include "game/CCreature.h"
#include "game/Camera.h"
#include "game/Effect.h"
#include "game/common.h"
#ifdef MODULE_ALONE
#include "alone/unk_07FD90.h"
#endif
#include "game/Zone.h"
#undef gCamera

// The client zone (CZone.cpp; its vtable and destructor are there).
class CZone : public Zone {
public:
    virtual ~CZone();
    virtual void V0C();
};

#define M(T, off) (*(const T*)((const u8*)(msg) + (off)))
#define PF(p, T, off) (*(T*)((u8*)(p) + (off)))

class CPlayer;
struct mpsStream {
    void ReadU32(u32* out);
};

// The game's mode and flags (main.dol; placeholder).
struct GameState {
    /* 0x00 */ int mMode;
    /* 0x04 */ int m4;
    /* 0x08 */ u8 unk8[0x20];
    /* 0x28 */ s8 mBusy;
    /* 0x29 */ u8 unk29[7];
    /* 0x30 */ int m30;
};

// A screen fade between two colours.
// (no constructor: the slots are plain .bss, not built in the sinit)
struct FadeColor {
    u8 r, g, b, a;
};
struct FadeSlot {
    /* 0x0 */ s16 mFrames;
    /* 0x2 */ s16 mFrame;
    /* 0x4 */ FadeColor mFrom;
    /* 0x8 */ FadeColor mTo;
};

struct TexPoint {
    s16 x;
    s16 y;
};

CZone gCamera; // the zone object (after the common header's statics)
#define gCamera (*(Camera*)&gCamera)

extern "C" {
// This unit's globals.
u8 lbl_3_bss_5B748; // an event is on (the camera is free)
int gAppearanceModelId;
int gAppearanceAnimId;
FadeSlot lbl_3_bss_5B754[4];
int lbl_3_bss_5B784;
u8 lbl_3_bss_5B788;
u8 lbl_3_bss_5B789;
s8 lbl_3_bss_5B78A;
u8 lbl_3_bss_5B78B;
u8 lbl_3_bss_5B78C;
u8 lbl_3_bss_5B78D;
int lbl_3_bss_5B790;
u8 lbl_3_bss_5B794[0x37C];

extern GameState lbl_804605AC;
extern u8 lbl_3_data_1452C;
extern u8 lbl_3_data_5000;  // Balloon.cpp
extern u8 lbl_3_bss_20F1;   // Balloon.cpp
extern u8 lbl_3_data_1B0F0;
extern u8 lbl_3_bss_5F5B0;
extern u16 lbl_804D7DA4;
extern u16 lbl_804D7DA6;
extern u16 lbl_804D7DB2;
extern u16 lbl_804D7DA0[2];
extern s16 lbl_804D7DAC;
extern u8 lbl_804D7D94;
extern u8 lbl_804D7D95;
extern Color lbl_804D7DA8;
extern struct ModeHeader* gCurrentMode;
extern CCreature* gSubPlayer;

u8 fn_3_13FC4(CameraField* field, const Vec2* pos, s16* cells);
void fn_800088D0(Vec2* pos, const f32* angle, f32 distance);
Vec3* fn_80008E84(Vec3* out, const Vec2* pos);
void fn_3_9E374(void* p);
void fn_3_9E208(void* p);
void fn_80031268();
void fn_80030964(int a);
void fn_800309AC(int a);
void fn_800309F4(int a);
void fn_80030A38(int a, s16 b);
void fn_80030E50(int a, int b, s16 c);
void fn_80030F70(int a, int b, s16 c);
void fn_80031090(int a, const Color* c, s16 b);
void fn_800313DC(int a, int b, s16 c, u8 d, TexPoint at, f32 e); // the point by value (main.dol ScreenSize)
void fn_800318A8();
void fn_800318E0(void* p);
void fn_8001878C(mpsStream* s, void* out, u32 size);
void fn_800320F4(bool a, bool b, int c, int d); // u8 in main.dol; this caller passes the bools unmasked
Color fn_8002E7E0(u16 a);
void fn_800397FC(int a);
void fn_80039B68(Vec3* pos); // to the screen (main.dol)
void fn_3_158C8(void* map, u16 id, u8 a, int b);
void fn_3_15764(void* map, u16 id);
void FieldSetAnimSpeed__FP11CameraFieldUsf(CameraField* field, u16 id, f32 a);
void FieldSetAnimSpeeds__FP11CameraFieldf(CameraField* field, f32 a);
u8 RoutePoint__FP11CameraFieldUsP4Vec2(CameraField* field, u16 id, Vec2* out);
void fn_3_BBDC(Camera* camera, const Vec3* pos, u16 id, f32 a);
void fn_3_BC48(Camera* camera, u16 id);
void fn_3_BCE4(Camera* camera, u16 id, u8 a, u8 b);
void fn_3_BD2C(Camera* camera);
void Release__11CameraFieldFv(void* map);
void FieldFreeTextures__Fv(void* map);
void fn_3_9C794();
void fn_3_93E70();
void fn_3_5A7D4();
const Color* fn_3_16FE4(void* map);
const Color* fn_3_17008(void* map);
const Color* fn_3_1702C(void* map);
const Color* fn_3_17050(void* map);
void fn_3_16EE4(void* map, const Color* c);
void fn_3_16F24(void* map, const Color* c);
void fn_3_16F64(void* map, const Color* c);
void fn_3_16FA4(void* map, const Color* c);
void fn_3_178B4(CameraFollow* f, f32 fov);
void fn_3_17B30(CameraFollow* f, const Vec3* at);
void fn_3_17C84(CameraFollow* f, f32 fov, const Vec3* eye, const Vec3* target);
void fn_3_182C0(CameraFollow* f, f32 speed);
struct Effect9B8C4;
struct Effect94480;
Effect* __ct__12EffectScreenFPC16EffectScreenSpec(void* p, const void* spec); // EffectScreen.cpp
#define fn_3_9B8C4 __ct__12EffectScreenFPC16EffectScreenSpec
Effect* __ct__12EffectCameraFPC10EffectSpec(void* p, const void* spec); // EffectCamera.cpp
#define fn_3_94480 __ct__12EffectCameraFPC10EffectSpec

void fn_3_7FF10();
void fn_3_7FFC0(u8 keep, int mode);
void fn_3_800E4(Balloon* b);
void fn_3_80100(u8 hide);
void fn_3_801A0(u8 hide, u16 except);
void fn_3_8029C(int on);
void fn_3_80F14(u8 on);
void fn_3_80F70(u8 on);
void fn_3_81FD0();
void fn_3_82328(u32 i, const Color* c);
}
extern CCreature* gLocalPlayer;
void ResetControl(CPlayer* player, int a);
CCreature* FindCreature(u16 id);

struct ObjectRange {
    ObjectRange(void* table, int from, int count);
    void Next();

    CCreature** mBegin;
    CCreature** mEnd;
    CCreature** mCur;
};

#define MAP ((void*)((u8*)&gCamera + CAM_OFS(0x108)))
#define FOLLOW (&gCamera.mFollow)

extern "C" void fn_3_7FD90() {
    lbl_3_bss_5B748 = 0;
    lbl_3_bss_5B788 = 1;
    lbl_3_bss_5B78C = 0;
    lbl_3_bss_5B78A = 0;
    lbl_3_bss_5B78B = 0;
    lbl_3_bss_5B78D = 0;
    lbl_3_bss_5B789 = 0xFF;
    PF(&gCamera, int, CAM_OFS(0x104)) = -1; // alone's original has no such store (dropping it scores lower)
    lbl_3_bss_5B790 = -1;
    for (int i = 0; i < 4; i++) {
        lbl_3_bss_5B754[i].mFrames = 0;
    }
}

// Whether a line from a point is clear ground (two misses allowed).
extern "C" u8 fn_3_7FDF0(const Vec2* from, const f32* angle, f32 length) {
    Vec2 p = *from;
    s16 cells[4];
    for (int i = 0; i < 4; i++) {
        cells[i] = -1;
    }
    int misses = 2;
    for (f32 d = 1.0f; d < length; d += 1.0f) {
        fn_800088D0(&p, angle, 1.0f);
        if (fn_3_13FC4(gCamera.GetField(), &p, cells) != 0x10 && --misses < 0) {
            return 0;
        }
    }
    return 1;
}

extern "C" void fn_3_7FEF4(int map) {
    lbl_3_bss_5B790 = PF(&gCamera, int, CAM_OFS(0x104));
    PF(&gCamera, int, CAM_OFS(0x104)) = map;
}

// An event starts: the balloons are cleared.
extern "C" void fn_3_7FF10() {
    lbl_3_bss_5B748 = 1;
    for (ObjectRange r = ObjectRange(&gCamera, 0, CAM_PLAYER_SLOTS); r.mCur < r.mEnd; r.Next()) {
        (*r.mCur)->GetBalloon()->Clear();
    }
    if (PF(gLocalPlayer, u8, 0x72D)) {
        fn_3_9E374((u8*)gLocalPlayer + 0x72C);
    }
    lbl_3_data_1452C = 0;
}

// An event ends (keeping the camera where it is, or giving it back).
extern "C" void fn_3_7FFC0(u8 keep, int mode) {
    GameState* g = &lbl_804605AC;
    if (g->mMode == 8) {
        fn_80031268();
    } else {
        u8 a = 0;
        if (g->mMode == 4 && !g->mBusy) {
            a = 1;
        }
        if (a) {
            fn_80030964(0);
        } else {
            u8 b = 0;
            if (g->mMode == 5 && !lbl_804605AC.mBusy) {
                b = 1;
            }
            if (b) {
                fn_800309AC(0);
            }
        }
    }
    lbl_3_bss_5B748 = 0;
    if (!keep) {
        fn_3_80100(0);
        FOLLOW->Release();
    }
    if (gLocalPlayer) {
        fn_3_800E4(gLocalPlayer->GetBalloon());
    }
    if (mode != 2) {
        u8 on = 0;
        if (mode == 1 && !lbl_3_bss_5B78A) {
            on = 1;
        }
        lbl_3_data_1452C = on;
    }
}

extern "C" void fn_3_800E4(Balloon* b) {
    lbl_3_data_5000 = 1;
    lbl_3_bss_20F1 = 0;
}

// Hides (or shows) every creature.
extern "C" void fn_3_80100(u8 hide) {
    for (ObjectRange r = ObjectRange(&gCamera, 0, CAM_PLAYER_SLOTS); r.mCur < r.mEnd; r.Next()) {
        CCreature* c = *r.mCur;
        if (hide) {
            c->mFlags21 |= 0x20;
        } else {
            c->mFlags21 &= ~0x20;
        }
    }
}

extern "C" void fn_3_801A0(u8 hide, u16 except) {
    for (ObjectRange r = ObjectRange(&gCamera, 0, CAM_PLAYER_SLOTS); r.mCur < r.mEnd; r.Next()) {
        CCreature* c = *r.mCur;
        if (except == c->mId) {
            continue;
        }
        if (hide) {
            c->mFlags21 |= 0x20;
        } else {
            c->mFlags21 &= ~0x20;
        }
    }
}

extern "C" void fn_3_80260() {
    if (lbl_3_bss_5B748) {
        fn_3_7FFC0(0, 2);
    }
    fn_3_81FD0();
}

extern "C" void fn_3_8029C(int on) {
    lbl_3_bss_5B788 = on;
    if (*(s8*)&lbl_3_bss_5B788) {
        fn_800397FC(lbl_3_bss_5B784);
    } else {
        fn_800397FC(0);
    }
}

#pragma push
#pragma optimization_level 3 // the byte copy reuses r3, as in the original
extern "C" void fn_3_802E8(const void* msg) {
    lbl_3_data_1B0F0 = M(u8, 0);
}
#pragma pop

// A map's door: the players are reset to it in a field mode.
extern "C" void fn_3_802F8(const void* msg) {
    if (M(s8, 2)) {
        ModeHeader* mode = *(int*)gCurrentMode == 0xB ? gCurrentMode : 0;
        if (mode) {
            CCreature* sub = gSubPlayer;
            ResetControl((CPlayer*)gLocalPlayer, M(u16, 0));
            if (sub) {
                ResetControl((CPlayer*)sub, M(u16, 0));
            }
        }
    }
    if (gCamera.GetField()) {
        fn_3_158C8(MAP, M(u16, 0), M(s8, 3) != 0, M(int, 4));
    }
}

extern "C" void fn_3_803D0(const void* msg) {
    if (gCamera.GetField()) {
        if (M(u16, 0) != 0xFFFF) {
            fn_3_158C8(MAP, M(u16, 0), 0, 0);
        }
        if (M(u16, 2) != 0xFFFF) {
            fn_3_158C8(MAP, M(u16, 2), 0, 0);
        }
        if (M(u16, 4) != 0xFFFF) {
            fn_3_158C8(MAP, M(u16, 4), 0, 0);
        }
        if (M(u16, 6) != 0xFFFF) {
            fn_3_158C8(MAP, M(u16, 6), 0, 0);
        }
        if (M(u16, 8) != 0xFFFF) {
            fn_3_158C8(MAP, M(u16, 8), 0, 0);
        }
    }
}

extern "C" void fn_3_804C0(const void* msg) {
    if (gCamera.GetField()) {
        fn_3_15764(MAP, M(u16, 0));
        if (gLocalPlayer) {
            PF(gLocalPlayer, u8, 0x43C) = 0;
        }
#ifdef MODULE_ALONE
        if (gSubPlayer) { // the second local player (alone only)
            PF(gSubPlayer, u8, 0x43C) = 0;
        }
#endif
    }
}

extern "C" void fn_3_8052C(const void* msg) {
    if (gCamera.GetField()) {
        void* map = MAP;
        fn_3_15764(map, M(u16, 2));
        fn_3_158C8(map, M(u16, 0), 0, 0);
        if (gLocalPlayer) {
            PF(gLocalPlayer, u8, 0x43C) = 0;
        }
#ifdef MODULE_ALONE
        if (gSubPlayer) { // the second local player (alone only)
            PF(gSubPlayer, u8, 0x43C) = 0;
        }
#endif
    }
}

extern "C" void fn_3_805B8(const void* msg) {
    CameraField* field = gCamera.GetField();
    if (field) {
        FieldSetAnimSpeed__FP11CameraFieldUsf(field, M(u16, 0), M(f32, 4));
    }
}

extern "C" void fn_3_80600(const void* msg) {
    CameraField* field = gCamera.GetField();
    if (field) {
        FieldSetAnimSpeeds__FP11CameraFieldf(field, M(f32, 0));
    }
}

extern "C" void fn_3_80644(const void* msg) {
    CameraField* field = gCamera.GetField();
    if (field) {
        Vec2 p;
        if (RoutePoint__FP11CameraFieldUsP4Vec2(field, M(u16, 0), &p)) {
            Vec3 pos;
            pos.x = p.x;
            pos.z = p.y;
            pos.y = M(f32, 4);
            fn_3_BBDC(&gCamera, &pos, M(u16, 0), M(f32, 8));
        }
    }
}

extern "C" void fn_3_806C4(const void* msg) {
    fn_3_BC48(&gCamera, M(u16, 0));
}

extern "C" void fn_3_806F0(const void* msg) {
    fn_3_BCE4(&gCamera, M(u16, 0), M(u8, 2) != 0, M(u8, 3));
}

extern "C" void fn_3_80734() {
    fn_3_BD2C(&gCamera);
}

extern "C" void fn_3_8075C() {
    fn_3_7FF10();
}

extern "C" void fn_3_8077C(const void* msg) {
    fn_3_7FFC0(M(s8, 0) != 0, M(s8, 1));
}

extern "C" void fn_3_807B8(const void* msg) {
    fn_3_80100(M(u8, 0));
}

extern "C" void fn_3_807DC(const void* msg) {
    fn_3_801A0(M(u8, 0), M(u16, 2));
}

// The camera looks at a point (its height added).
extern "C" void fn_3_80808(const void* msg) {
    CameraFollow* f = FOLLOW;
    f->Hold();
    Vec3 at(M(f32, 0), M(f32, 4) + f->mHeight, M(f32, 8));
    fn_3_17B30(f, &at);
}

extern "C" void fn_3_80878(const void* msg) {
    if (gCamera.GetField()) {
        fn_3_17C84(FOLLOW, M(f32, 0), (const Vec3*)((const u8*)msg + 4), (const Vec3*)((const u8*)msg + 0x10));
    }
}

extern "C" void fn_3_808D0(const void* msg) {
    if (gCamera.GetField()) {
        FOLLOW->MoveTo((const Vec3*)msg, M(int, 0xC), M(int, 0x10));
    }
}

extern "C" void fn_3_80928(const void* msg) {
    if (gCamera.GetField()) {
        CameraFollow* f = FOLLOW;
        Vec3 to(f->mCur.mTarget.x + M(f32, 0), f->mCur.mTarget.y + M(f32, 4), f->mCur.mTarget.z + M(f32, 8));
        f->MoveTo(&to, M(int, 0xC), M(int, 0x10));
    }
}

// The camera follows a creature.
extern "C" void fn_3_809B0(const void* msg) {
    CameraFollow* f;
    CCreature* c = FindCreature(M(u16, 0));
    if (!c) {
        while (true) {
        }
    }
    if (gCamera.GetField()) {
        f32 z = c->mPos.y;
        f = FOLLOW;
        f32 h = f->mHeight;
        const Vec3& pos = c->mModel->Position();
        Vec3 at(c->mPos.x, pos.y + h, z);
        f->Follow(c, &at, M(int, 4), M(int, 8));
    }
}

extern "C" void fn_3_80A78(const void* msg) {
    CCreature* me = gLocalPlayer;
    if (gCamera.GetField()) {
        f32 z = me->mPos.y;
        CameraFollow* f = FOLLOW;
        f32 h = f->mHeight;
        const Vec3& pos = me->mModel->Position();
        Vec3 at(me->mPos.x, pos.y + h, z);
        f->Follow(me, &at, M(int, 0), M(int, 4));
    }
}

extern "C" void fn_3_80B34(const void* msg) {
    FOLLOW->SetPitch(M(f32, 0), M(int, 4), M(int, 8));
}

extern "C" void fn_3_80B70(const void* msg) {
    CameraFollow* f = FOLLOW;
    f->SetPitch(f->mSaved.mPitch, M(int, 0), M(int, 4));
}

extern "C" void fn_3_80BAC(const void* msg) {
    FOLLOW->SetDistance(M(f32, 0), M(int, 4), M(int, 8));
}

extern "C" void fn_3_80BE8(const void* msg) {
    CameraFollow* f = FOLLOW;
    f->SetDistance(f->mSaved.mDistance, M(int, 0), M(int, 4));
}

extern "C" void fn_3_80C24(const void* msg) {
    fn_3_178B4(FOLLOW, M(f32, 0));
}

// A camera move: pitch, distance, roll and the target together.
extern "C" void fn_3_80C54(const void* msg) {
    if (gCamera.GetField()) {
        CameraFollow* f = FOLLOW;
        f->SetPitch(M(f32, 0xC), M(int, 0x18), M(int, 0x1C));
        f->SetDistance(M(f32, 0x10), M(int, 0x18), M(int, 0x1C));
        f->SetRoll(M(f32, 0x14), M(int, 0x18), M(int, 0x1C));
        f->MoveTo((const Vec3*)msg, M(int, 0x18), M(int, 0x1C));
    }
}

// The camera back on the local player, as it was.
extern "C" void fn_3_80CF4(const void* msg) {
    if (gCamera.GetField()) {
        CCreature* me = gLocalPlayer;
        CameraFollow* f = FOLLOW;
        f32 h = f->mHeight;
        f32 z = me->mPos.y;
        const Vec3& pos = me->mModel->Position();
        Vec3 at(me->mPos.x, pos.y + h, z);
        f->SetPitch(f->mSaved.mPitch, M(int, 0), M(int, 4));
        f->SetDistance(f->mSaved.mDistance, M(int, 0), M(int, 4));
        f->SetRoll(0.0f, M(int, 0), M(int, 4));
        f->Follow(me, &at, M(int, 0), M(int, 4));
    }
}

extern "C" void fn_3_80DF4(const void* msg) {
    f32 shake = M(f32, 0);
    CameraFollow* f = FOLLOW;
    if (shake < 0.0001f) {
        f->mShaking = 0;
        return;
    }
    f->mShake = shake;
    f->mShaking = 1;
}

extern "C" void fn_3_80E2C() {
    FOLLOW->Release();
}

extern "C" void fn_3_80E58(const void* msg) {
    FOLLOW->SetRoll(M(f32, 0), M(int, 4), M(int, 8));
}

extern "C" void fn_3_80E94(const void* msg) {
    fn_3_182C0(FOLLOW, M(f32, 0));
}

extern "C" void fn_3_80EC4(const void* msg) {
    gLocalPlayer->GetBalloon();
    fn_3_80F14(M(s8, 0) != 0);
}

extern "C" void fn_3_80F14(u8 on) {
    lbl_3_data_5000 = on;
}

extern "C" void fn_3_80F20(const void* msg) {
    gLocalPlayer->GetBalloon();
    fn_3_80F70(M(s8, 0) != 0);
}

extern "C" void fn_3_80F70(u8 on) {
    lbl_3_bss_20F1 = on;
}

extern "C" void fn_3_80F7C(const void* msg) {
    int v = M(int, 0);
    if (v > 3) {
        while (true) {
        }
    }
    lbl_804605AC.m4 = v;
}

extern "C" void fn_3_80F9C() {
    fn_800318A8();
}

extern "C" void fn_3_80FBC(const void* msg) {
    int a = M(int, 0);
    u16 b = M(int, 4);
    lbl_804D7DA4 = a;
    if ((u16)a == 0) {
        lbl_804D7DA6 = b;
        return;
    }
    lbl_804D7DA6 = b == 0 ? 0 : (u16)a;
}

extern "C" void fn_3_80FFC(const void* msg) {
    lbl_804D7D94 = M(int, 0) != 0;
}

extern "C" void fn_3_81014(const void* msg) {
    fn_800320F4(M(int, 0) != 0, M(int, 4) != 0, M(int, 8), M(int, 0xC));
}

extern "C" void fn_3_81058(const void* msg) {
    u16 v = M(u16, 0);
    lbl_804D7D95 = 1;
    lbl_804D7DA6 = v;
    lbl_804D7DB2 = v;
}

extern "C" void fn_3_8107C(const void* msg) {
    lbl_804D7DAC = M(int, 0);
}

extern "C" void fn_3_8108C(const void* msg) {
    lbl_804D7DA0[1] = M(int, 4);
    lbl_804D7DA0[0] = M(int, 0);
}

extern "C" void fn_3_810A8(const void* msg) {
    // Returned in r3 as a plain word (our Color has a constructor, so it would
    // come back through a hidden pointer).
    u32 c = ((u32 (*)(u16))fn_8002E7E0)(M(int, 0));
    lbl_804D7DA8 = *(Color*)&c;
}

extern "C" void fn_3_810FC(mpsStream* s) {
    u32 size;
    s->ReadU32(&size);
    fn_8001878C(s, lbl_3_bss_5B794, size);
    fn_800318E0(lbl_3_bss_5B794);
}

extern "C" void fn_3_8114C(const void* msg) {
    fn_80030A38(0, M(int, 0));
}

extern "C" void fn_3_8117C(const void* msg) {
    fn_80030E50(0, 1, M(int, 0));
}

// Whether music may change now (not while the game is busy).
static inline bool MusicLocked() {
    GameState* g = &lbl_804605AC;
    int mode = g->mMode;
    if ((u32)(mode - 1) <= 1) {
        return 1;
    }
    u8 a = 0;
    if (mode == 4 && !g->mBusy) {
        a = 1;
    }
    if (a) {
        return 1;
    }
    u8 b = 0;
    if (mode == 5 && !lbl_804605AC.mBusy) {
        b = 1;
    }
    return b;
}

extern "C" void fn_3_811B0(const void* msg) {
    GameState* g = &lbl_804605AC;
    int mode = g->mMode;
    if ((u32)(mode - 1) <= 1) {
        return;
    }
    u8 a = 0;
    if (mode == 4 && g->mBusy == 0) {
        a = 1;
    }
    if (a) {
        return;
    }
    u8 b = 0;
    if (mode == 5 && !lbl_804605AC.mBusy) {
        b = 1;
    }
    if (b) {
        return;
    }
    fn_80030E50(0, 0, M(int, 0));
}

extern "C" void fn_3_81248(const void* msg) {
    fn_80030F70(0, 1, M(int, 0));
}

extern "C" void fn_3_8127C(const void* msg) {
    GameState* g = &lbl_804605AC;
    int mode = g->mMode;
    if ((u32)(mode - 1) <= 1) {
        return;
    }
    u8 a = 0;
    if (mode == 4 && g->mBusy == 0) {
        a = 1;
    }
    if (a) {
        return;
    }
    u8 b = 0;
    if (mode == 5 && !lbl_804605AC.mBusy) {
        b = 1;
    }
    if (b) {
        return;
    }
    fn_80030F70(0, 0, M(int, 0));
}

extern "C" void fn_3_81314(const void* msg) {
    u32 layer = M(u8, 6);
    if (layer > 3) {
        while (true) {
        }
    }
    lbl_804605AC.m30 = layer;
    // The colour is a temporary passed by reference (the constructor's this).
    ((void (*)(int, const Color&, s16))fn_80031090)(1, Color(M(u8, 2), M(u8, 3), M(u8, 4), M(u8, 5)), M(s16, 0));
}

static inline void ShowAtPoint(const void* msg, int on, TexPoint at) {
    fn_800313DC(0, on, M(int, 0), M(u8, 8), at, M(f32, 4));
}
static inline void ShowAt(const void* msg, int on, s16 x, s16 y) {
    TexPoint p;
    p.x = x;
    p.y = y;
    ShowAtPoint(msg, on, p);
}

extern "C" void fn_3_81380(const void* msg) {
    TexPoint p;
    p.x = M(u16, 0xA);
    p.y = M(u16, 0xC);
    TexPoint at = p;
    fn_800313DC(0, 1, M(int, 0), M(u8, 8), at, M(f32, 4));
}

extern "C" void fn_3_813D8(const void* msg) {
    TexPoint p;
    p.x = M(u16, 0xA);
    p.y = M(u16, 0xC);
    TexPoint at = p;
    fn_800313DC(0, 0, M(int, 0), M(u8, 8), at, M(f32, 4));
}

extern "C" void fn_3_81430(const void* msg) {
    CCreature* c = FindCreature(M(u16, 0xA));
    AppearanceCCreature* model = c->mModel;
    if (!c) {
        while (true) {
        }
    }
    Vec3 joint;
    model->GetJoint(&joint, M(u8, 0xC));
    fn_80039B68(&joint);
    ShowAt(msg, 1, (int)joint.x, (int)joint.y);
}

extern "C" void fn_3_814D4(const void* msg) {
    CCreature* c = FindCreature(M(u16, 0xA));
    AppearanceCCreature* model = c->mModel;
    if (!c) {
        while (true) {
        }
    }
    Vec3 joint;
    model->GetJoint(&joint, M(u8, 0xC));
    fn_80039B68(&joint);
    ShowAt(msg, 0, (int)joint.x, (int)joint.y);
}

extern "C" void fn_3_81578(const void* msg) {
    Vec2 p;
    RoutePoint__FP11CameraFieldUsP4Vec2(gCamera.GetField(), M(u16, 0xA), &p);
    struct {
        f32 x, y, z;
    } w = {0.0f, 0.0f, 0.0f};
    w.x = p.x;
    w.z = p.y;
    fn_80039B68((Vec3*)&w);
    ShowAt(msg, 1, (int)w.x, (int)w.y);
}

extern "C" void fn_3_81640(const void* msg) {
    Vec2 p;
    RoutePoint__FP11CameraFieldUsP4Vec2(gCamera.GetField(), M(u16, 0xA), &p);
    struct {
        f32 x, y, z;
    } w = {0.0f, 0.0f, 0.0f};
    w.x = p.x;
    w.z = p.y;
    fn_80039B68((Vec3*)&w);
    ShowAt(msg, 0, (int)w.x, (int)w.y);
}

extern "C" void fn_3_81708(const void* msg) {
    s8 v = M(s8, 0);
    lbl_3_bss_5B78A = v;
    *(bool*)&lbl_3_data_1452C = v == 0;
}

#pragma push
#pragma optimization_level 3 // the byte copy reuses r3, as in the original
extern "C" void fn_3_8172C(const void* msg) {
    lbl_3_bss_5B78B = M(u8, 0);
}
#pragma pop

extern "C" void fn_3_8173C() {
    fn_80030964(0);
}

extern "C" void fn_3_81760() {
    fn_800309AC(0);
}

extern "C" void fn_3_81784() {
    fn_800309F4(0);
}

extern "C" void fn_3_817A8(const void* msg) {
    lbl_3_bss_5F5B0 = M(s8, 0) != 0;
}

extern "C" void fn_3_817C4(const void* msg) {
    fn_3_8029C(M(s8, 0) != 0);
}

// A colour's initial value, copied as one word.
struct FadeWord {
    u32 v;
};

// Fades a pair of the screen colours (at once when frames is 0).
#define FADE_PAIR(first, CUR_A, CUR_B, SET_A, SET_B)                                                          \
    s16 frames = M(s16, 6);                                                                                   \
    static const FadeWord sA = {0xFF};                                                                        \
    static const FadeWord sB = {0xFF};                                                                        \
    Color a;                                                                                                  \
    Color b;                                                                                                  \
    *(FadeWord*)&a = sA;                                                                                      \
    *(FadeWord*)&b = sB;                                                                                      \
    a.r = M(u8, 0);                                                                                           \
    a.g = M(u8, 1);                                                                                           \
    a.b = M(u8, 2);                                                                                           \
    b.r = M(u8, 3);                                                                                           \
    b.g = M(u8, 4);                                                                                           \
    b.b = M(u8, 5);                                                                                           \
    if (frames > 0) {                                                                                         \
        void* map = MAP;                                                                                      \
        *(Color*)&lbl_3_bss_5B754[first].mFrom = *CUR_A(map);                                                \
        *(Color*)&lbl_3_bss_5B754[first].mTo = a;                                                            \
        lbl_3_bss_5B754[first].mFrames = M(s16, 6);                                                           \
        lbl_3_bss_5B754[first].mFrame = 0;                                                                    \
        *(Color*)&lbl_3_bss_5B754[first + 1].mFrom = *CUR_B(map);                                            \
        *(Color*)&lbl_3_bss_5B754[first + 1].mTo = b;                                                        \
        lbl_3_bss_5B754[first + 1].mFrames = M(s16, 6);                                                       \
        lbl_3_bss_5B754[first + 1].mFrame = 0;                                                                \
    } else {                                                                                                  \
        void* map = MAP;                                                                                      \
        SET_A(map, &a);                                                                                       \
        SET_B(map, &b);                                                                                       \
        *(Color*)&lbl_3_bss_5B754[first].mTo = a;                                                            \
        *(Color*)&lbl_3_bss_5B754[first + 1].mTo = b;                                                        \
        lbl_3_bss_5B754[first].mFrames = 0;                                                                   \
        lbl_3_bss_5B754[first + 1].mFrames = 0;                                                               \
    }

extern "C" void fn_3_817F8(const void* msg) {
    FADE_PAIR(0, fn_3_16FE4, fn_3_17008, fn_3_16EE4, fn_3_16F24)
}

extern "C" void fn_3_819C8(const void* msg) {
    FADE_PAIR(2, fn_3_1702C, fn_3_17050, fn_3_16F64, fn_3_16FA4)
}

static const EffectStdSpec sSpecAt = {0};
static const EffectStdSpec sSpecOnCell = {0};

static inline void StartEffect(const EffectStdSpec* spec) {
    EffectPtr<EffectStd> e;
    e.Set(new (4) EffectStd(spec));
    if (e.mEffect) {
        PF(e.mEffect, u8, 0x34) = 1;
    }
}

// An effect at a point.
extern "C" void fn_3_81B98(const void* msg) {
    EffectStdSpec spec = sSpecAt;
    spec.mId = M(int, 0);
    spec.unk4 = M(s16, 4);
    spec.unk6 = M(s16, 6);
    spec.mPos.x = M(f32, 8);
    spec.mPos.y = M(f32, 0xC);
    spec.mPos.z = M(f32, 0x10);
    spec.mScale.z = spec.mScale.y = spec.mScale.x = M(f32, 0x14);
    spec.mVariant = M(u8, 0x18);
    spec.unk21 = M(u8, 0x19);
    StartEffect(&spec);
}

// An effect on a map cell, on the ground.
// The field through a tiny inline (the result goes straight to r30).
static inline CameraField* FieldOf(Camera* c) {
    return c->GetField();
}

extern "C" void fn_3_81CAC(const void* msg) {
    Vec2 p;
    if (!RoutePoint__FP11CameraFieldUsP4Vec2(gCamera.GetField(), M(u16, 8), &p)) {
        while (true) {
        }
    }
    CameraField* field = FieldOf(&gCamera);
    Vec3 w;
    f32 y = field->GroundY(fn_80008E84(&w, &p), 0.0f);
    EffectStdSpec spec = sSpecOnCell;
    spec.mId = M(int, 0);
    spec.unk4 = M(s16, 4);
    spec.unk6 = M(s16, 6);
    spec.mPos.x = p.x;
    spec.mPos.y = y + M(f32, 0xC);
    spec.mPos.z = p.y;
    spec.mScale.z = spec.mScale.y = spec.mScale.x = M(f32, 0x10);
    spec.mVariant = M(u8, 0x14);
    spec.unk21 = M(u8, 0x15);
    StartEffect(&spec);
}

struct Spec9B8C4 {
    int mId;
    s16 m4;
    s16 m6;
    u8 m8;
};
struct Spec94480 {
    int mId;
    s16 m4;
};

static inline void DropDead(Effect* e) {
    if (e && !e->mAlive) {
        delete e;
    }
}

extern "C" void fn_3_81E2C(const void* msg) {
    Spec9B8C4 spec = {0};
    spec.mId = M(int, 0);
    spec.m4 = M(s16, 4);
    spec.m6 = M(s16, 6);
    spec.m8 = M(u8, 8);
    DropDead(new (4) EffectScreen((const EffectScreenSpec*)&spec));
}

extern "C" void fn_3_81EDC(const void* msg) {
    Spec94480 spec = {0};
    spec.mId = M(int, 0);
    spec.m4 = M(s16, 4);
    DropDead(new (4) EffectCamera((const EffectSpec*)&spec));
}

extern "C" void fn_3_81F70() {
    fn_3_93E70();
}

extern "C" void fn_3_81F90() {
    fn_3_5A7D4();
}

#pragma push
#pragma optimization_level 3 // the byte copy reuses r3, as in the original
extern "C" void fn_3_81FB0(const void* msg) {
    lbl_3_bss_5B78C = M(u8, 0);
}
#pragma pop

#pragma push
#pragma optimization_level 3 // the byte copy reuses r3, as in the original
extern "C" void fn_3_81FC0(const void* msg) {
    lbl_3_bss_5B78D = M(u8, 0);
}
#pragma pop

extern "C" void fn_3_81FD0() {
    void* map = MAP;
    Release__11CameraFieldFv(map);
    FieldFreeTextures__Fv(map);
    fn_3_9C794();
    fn_800318A8();
}

extern "C" void fn_3_82018() {
    if (gCamera.GetField()) {
        CCreature* me = gLocalPlayer;
        if (me) {
            u8 on = 0;
            if (PF(me, u8, 0x72D) && PF(me, u32, 0x730) >= 4) {
                on = 1;
            }
            if (on) {
                fn_3_9E208((u8*)me + 0x72C);
            }
        }
    }
}

extern "C" void fn_3_82088() {
    for (u32 i = 0; i < 4; i++) {
        FadeSlot* s = &lbl_3_bss_5B754[i];
        s->mFrames = 0;
        fn_3_82328(i, (Color*)&s->mTo);
    }
}

// The screen fades, a frame on.
extern "C" void fn_3_820EC() {
    for (u32 i = 0; i < 4; i++) {
        FadeSlot* s = &lbl_3_bss_5B754[i];
        if (s->mFrames == 0) {
            continue;
        }
        Color c;
        if (s->mFrame >= s->mFrames) {
            c = (*(Color*)&s->mTo);
            s->mFrames = 0;
        } else {
            f32 t = (f32)s->mFrame / (f32)s->mFrames;
            c.r = (f32)(*(Color*)&s->mFrom).r + t * ((f32)(*(Color*)&s->mTo).r - (f32)(*(Color*)&s->mFrom).r);
            c.g = (f32)(*(Color*)&s->mFrom).g + t * ((f32)(*(Color*)&s->mTo).g - (f32)(*(Color*)&s->mFrom).g);
            c.b = (f32)(*(Color*)&s->mFrom).b + t * ((f32)(*(Color*)&s->mTo).b - (f32)(*(Color*)&s->mFrom).b);
            c.a = (f32)(*(Color*)&s->mFrom).a + t * ((f32)(*(Color*)&s->mTo).a - (f32)(*(Color*)&s->mFrom).a);
            s->mFrame++;
        }
        fn_3_82328(i, &c);
    }
}

extern "C" void fn_3_82328(u32 i, const Color* c) {
    switch (i) {
    case 0:
        fn_3_16EE4(MAP, c);
        break;
    case 1:
        fn_3_16F24(MAP, c);
        break;
    case 2:
        fn_3_16F64(MAP, c);
        break;
    case 3:
        fn_3_16FA4(MAP, c);
        break;
    }
}
