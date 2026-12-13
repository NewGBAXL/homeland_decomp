// Host-side script API on the current zone (alone unk_132450, server unk_0C6868).
// Generated from the assembly: simple call chains only; the callees are
// reached through game/ScriptBuiltinCallees.h by their alone address.
// Function names are placeholders (their alone address).
// NONMATCHING: the other functions of this unit are not written yet.
// Zone13553C/Zone135684 (99.1%/97.3%): the original keeps `point` raw (mr r27,r5)
// and narrows it at the MoveMaps call, so the parameter is int (rename ...Us... ->
// ...i... in symbols.txt and ScriptBuiltinCallees.h); that leaves the call's two
// clrlwi scheduled in the other order (97.2%), so it was not kept.
#include "types.h"
#include "game/MaxPlayers.h"
#define SBD_DECLARE
#include "game/ScriptBuiltinCallees.h"

struct VT0 {
    virtual int v8();
    virtual int vC();
    virtual int v10(int);
    virtual int v14();
    virtual int v18();
    virtual int v1C();
    virtual int v20();
    virtual int v24();
    virtual int v28(int);
};

void* Zone132CF8(f32 fp0, f32 fp1, f32 fp2) {
    return SBC_132B74(SBC_80006BD0(), fp0, fp1, fp2);
}

int Zone133230() {
#ifdef MODULE_SERVER
    return SBC_B5C4(*(int*)((u8*)SBC_11AA58() + 0x104));
#else
    return SBC_B5C4(*(int*)((u8*)SBC_11AA58() + 0xC0));
#endif
}

int Zone133310() {
    return (s16)SBC_20CF4(SBC_11AA58());
}

int Zone13363C() {
#ifdef MODULE_SERVER
    return *(int*)((u8*)SBC_11AA58() + 0x104);
#else
    return *(int*)((u8*)SBC_11AA58() + 0xC0);
#endif
}

int Zone133660(int p0) {
    return SBC_105F00(SBC_11AA58(), (u16)p0, 0, 0, 0);
}

int Zone1336A0(int p0, int p1) {
    return SBC_105F00(SBC_11AA58(), (u16)p0, 1, (u8)(p1 != 0), 0);
}

int Zone1336F4(int p0) {
    return SBC_10621C(SBC_11AA58(), (u16)p0);
}

int Zone133728(int p0) {
    return SBC_1062B0(SBC_11AA58(), (u16)p0);
}

int Zone13375C(int p0, int p1) {
    return SBC_106324(SBC_11AA58(), (u16)p0, (u16)p1);
}

int Zone13384C(int p0, f32 fp0) {
    return SBC_106474(SBC_11AA58(), (u16)p0, fp0);
}

int Zone133890() {
    return *(int*)((u8*)SBC_B1AC(SBC_11AA58()) + 0x4);
}

int Zone133D00(int p0, int p1, int p2) {
    return SBC_1044B8(SBC_11AA58(), (u16)p0, (u8)(p1 != 0), p2);
}

int Zone133D54() {
    return SBC_104550(SBC_11AA58());
}

int Zone133D78(int p0, int p1, int p2) {
    return SBC_103B2C(SBC_11AA58(), (u16)p0, p1, p2);
}

int Zone133DC4(int p0, int p1, int p2, int p3) {
#ifdef MODULE_SERVER
    int t0 = SBC_11AA58();
    int t1 = SBC_119FB0((int)((u8*)t0 + 0x580), p1);
    return SBC_103BC8(t0, (u16)p0, t1, p2, p3);
#else
    int t0 = SBC_11AA58();
    int t1 = SBC_119FB0((int)((u8*)t0 + 0x540), p1);
    return SBC_103BC8(t0, (u16)p0, t1, p2, p3);
#endif
}

int Zone133E30(int p0, int p1) {
    return SBC_103C40(SBC_11AA58(), (u16)p0, p1);
}

int Zone133E74(int p0, int p1) {
    return SBC_103DDC(SBC_11AA58(), (u16)p0, p1);
}

int Zone133EB8() {
    return (u8)SBC_103EC4(SBC_11AA58());
}

int Zone133FC4(int p0) {
    return SBC_101B6C(p0, 1);
}

int Zone1340A8() {
    return SBC_104744(SBC_11AA58(), 1, SBD_A8FBC);
}

int Zone1340DC() {
    return SBC_104744(SBC_11AA58(), 2, SBD_A8FBC);
}

int Zone134110() {
    return SBC_104768(SBC_11AA58(), SBD_A8FBC, 1);
}

int Zone134144() {
    return SBC_104768(SBC_11AA58(), SBD_A8FBC, 0);
}

int Zone134178() {
#ifdef MODULE_SERVER
    return (u8)(*(int*)((u8*)SBC_11AA58() + 0x524) != 0);
#else
    return (u8)(*(int*)((u8*)SBC_11AA58() + 0x4E4) != 0);
#endif
}

int Zone1341A8(int p0, int p1) {
#ifdef MODULE_SERVER
    return SBC_106DB4((int)((u8*)SBC_11AA58() + 0x520), p0, p1);
#else
    return SBC_106DB4((int)((u8*)SBC_11AA58() + 0x4E0), p0, p1);
#endif
}

int Zone13424C(int p0) {
    return SBC_104850(SBC_11AA58(), (u16)p0);
}

int Zone134280() {
    return SBC_104910(SBC_11AA58(), 1);
}

int Zone1342A8(int p0) {
    int t0 = SBC_11AA58();
    return SBC_1049FC(t0, 1, SBC_BD92C(SBC_11EA74(p0)));
}

int Zone1342F8() {
    return SBC_104910(SBC_11AA58(), 0);
}

void Zone134400() {
    SBC_A341C(SBC_11AA58());
    if ((u8)SBC_A35EC(693)) {
        SBC_A3668();
    }
}

void Zone134438() {
    SBC_A341C(SBC_11AA58());
    if ((u8)SBC_A35EC(691)) {
        SBC_A3668();
    }
}

void Zone134470() {
    SBC_A341C(SBC_11AA58());
    if ((u8)SBC_A35EC(692)) {
        SBC_A3668();
    }
}

void Zone1344A8(int p0) {
#ifdef MODULE_SERVER
    SBC_A341C(SBC_11AA58());
    if ((u8)SBC_A35EC(676)) {
        ((VT0*)SBD_4ACB8)->v28(p0);
        SBC_A3668();
    }
#else
    SBC_A341C(SBC_11AA58());
    if ((u8)SBC_A35EC(676)) {
        SBC_80018ACC(SBD_4ACB8, p0);
        SBC_A3668();
    }
#endif
}

void Zone134E74() {
    SBC_A341C(SBC_11AA58());
    if ((u8)SBC_A35EC(667)) {
        SBC_A3668();
    }
}

void Zone134EAC(int p0, int p1) {
#ifdef MODULE_SERVER
    SBC_A341C(SBC_11AA58());
    if ((u8)SBC_A35EC(668)) {
        ((VT0*)SBD_4ACB8)->v28(p0);
        ((VT0*)SBD_4ACB8)->v28(p1);
        SBC_A3668();
    }
#else
    SBC_A341C(SBC_11AA58());
    if ((u8)SBC_A35EC(668)) {
        SBC_80018ACC(SBD_4ACB8, p0);
        SBC_80018ACC(SBD_4ACB8, p1);
        SBC_A3668();
    }
#endif
}

void Zone134F24(int p0) {
#ifdef MODULE_SERVER
    SBC_A341C(SBC_11AA58());
    if ((u8)SBC_A35EC(669)) {
        ((VT0*)SBD_4ACB8)->v28(p0);
        SBC_A3668();
    }
#else
    SBC_A341C(SBC_11AA58());
    if ((u8)SBC_A35EC(669)) {
        SBC_80018ACC(SBD_4ACB8, p0);
        SBC_A3668();
    }
#endif
}

void Zone134F7C(int p0, int p1, int p2, int p3) {
#ifdef MODULE_SERVER
    SBC_A341C(SBC_11AA58());
    if ((u8)SBC_A35EC(670)) {
        ((VT0*)SBD_4ACB8)->v28(p0);
        ((VT0*)SBD_4ACB8)->v28(p1);
        ((VT0*)SBD_4ACB8)->v28(p2);
        ((VT0*)SBD_4ACB8)->v28(p3);
        SBC_A3668();
    }
#else
    SBC_A341C(SBC_11AA58());
    if ((u8)SBC_A35EC(670)) {
        SBC_80018ACC(SBD_4ACB8, p0);
        SBC_80018ACC(SBD_4ACB8, p1);
        SBC_80018ACC(SBD_4ACB8, p2);
        SBC_80018ACC(SBD_4ACB8, p3);
        SBC_A3668();
    }
#endif
}

void Zone135024(int p0) {
#ifdef MODULE_SERVER
    SBC_A341C(SBC_11AA58());
    if ((u8)SBC_A35EC(671)) {
        ((VT0*)SBD_4ACB8)->v10((u16)p0);
        SBC_A3668();
    }
#else
    SBC_A341C(SBC_11AA58());
    if ((u8)SBC_A35EC(671)) {
        SBC_80018A94(SBD_4ACB8, (s16)(u16)p0);
        SBC_A3668();
    }
#endif
}

void Zone135080(int p0) {
#ifdef MODULE_SERVER
    SBC_A341C(SBC_11AA58());
    if ((u8)SBC_A35EC(672)) {
        ((VT0*)SBD_4ACB8)->v28(p0);
        SBC_A3668();
    }
#else
    SBC_A341C(SBC_11AA58());
    if ((u8)SBC_A35EC(672)) {
        SBC_80018ACC(SBD_4ACB8, p0);
        SBC_A3668();
    }
#endif
}

void Zone1350D8(int p0, int p1) {
#ifdef MODULE_SERVER
    SBC_A341C(SBC_11AA58());
    if ((u8)SBC_A35EC(673)) {
        ((VT0*)SBD_4ACB8)->v28(p0);
        ((VT0*)SBD_4ACB8)->v28(p1);
        SBC_A3668();
    }
#else
    SBC_A341C(SBC_11AA58());
    if ((u8)SBC_A35EC(673)) {
        SBC_80018ACC(SBD_4ACB8, p0);
        SBC_80018ACC(SBD_4ACB8, p1);
        SBC_A3668();
    }
#endif
}

void Zone135150(int p0) {
#ifdef MODULE_SERVER
    SBC_A341C(SBC_11AA58());
    if ((u8)SBC_A35EC(674)) {
        ((VT0*)SBD_4ACB8)->v28(p0);
        SBC_A3668();
    }
#else
    SBC_A341C(SBC_11AA58());
    if ((u8)SBC_A35EC(674)) {
        SBC_80018ACC(SBD_4ACB8, p0);
        SBC_A3668();
    }
#endif
}

int Zone135228() {
#ifdef MODULE_SERVER
    return SBC_1091D4(*(int*)((u8*)SBC_11AA58() + 0x104), 0, 0, 4);
#else
    return SBC_1091D4(*(int*)((u8*)SBC_11AA58() + 0xC0), 0, 0, 4);
#endif
}

int Zone13525C() {
#ifdef MODULE_SERVER
    return SBC_1091D4(*(int*)((u8*)SBC_11AA58() + 0x104), 0, 0, 3);
#else
    return SBC_1091D4(*(int*)((u8*)SBC_11AA58() + 0xC0), 0, 0, 3);
#endif
}

int Zone135290(int p0) {
    SBC_11AA58();
    return SBC_1091D4(p0, 0, 0, 4);
}

int Zone135320() {
#ifdef MODULE_SERVER
    int t0 = SBC_11AA58();
    SBC_1091D4(*(int*)((u8*)t0 + 0x104), 0, 0, 4);
    return SBC_106D88((int)((u8*)t0 + 0x520));
#else
    int t0 = SBC_11AA58();
    SBC_1091D4(*(int*)((u8*)t0 + 0xC0), 0, 0, 4);
    return SBC_106D88((int)((u8*)t0 + 0x4E0));
#endif
}

void Zone1354AC(int p0, int p1, int p2, int p3) {
#ifdef MODULE_SERVER
    SBC_135504(*(int*)((u8*)SBC_11AA58() + 0x104), p0, p1, p2, p3);
#else
    SBC_135504(*(int*)((u8*)SBC_11AA58() + 0xC0), p0, p1, p2, p3);
#endif
}

int Zone135504(int p0, int p1, int p2, int p3, int p4) {
    return SBC_1094D4(p0, p1, 0, p3, (u8)(p4 != 0), (u16)p2);
}

int Zone1359B0(int p0, int p1) {
    return SBC_109C58(p0, 0, 0, (u16)p1);
}

int Zone1359E0(int p0) {
    return SBC_1091D4(p0, 0, 0, 3);
}

int Zone135C18(int p0, int p1, int p2) {
    int t0 = SBC_11AA58();
    int t2 = SBC_11EA74(SBC_11EAB0(p0));
    return SBC_104E80(t0, t2, p1, p2);
}

int Zone135C80(int p0, int p1) {
    return SBC_104F20(SBC_11AA58(), p0, p1);
}

int Zone135D34(int p0, int p1) {
    return SBC_105170(SBC_11AA58(), p0, p1);
}

int Zone135D78(int p0, int p1, f32 fp0) {
    return SBC_104FA4(SBC_11AA58(), p0, p1, fp0);
}

int Zone135DCC(int p0, int p1) {
    return SBC_105048(SBC_11AA58(), p0, p1);
}

int Zone135E10(int p0, int p1, f32 fp0) {
    return SBC_105434(SBC_11AA58(), p0, p1, fp0);
}

int Zone135EB4(f32 fp0) {
    return SBC_1051F4(SBC_11AA58(), fp0);
}

int Zone135F70(int p0, int p1) {
    return SBC_1053C0(SBC_11AA58(), p0, p1);
}

int Zone13601C(f32 fp0) {
    return SBC_1055A0(SBC_11AA58(), fp0);
}

int Zone136050() {
    return SBC_105614(SBC_11AA58(), 0, 0);
}

int Zone13607C(f32 fp0) {
    return SBC_105434(SBC_11AA58(), 0, 0, fp0);
}

int Zone1360B8(f32 fp0) {
    return SBC_105688(SBC_11AA58(), fp0);
}

int Zone1360EC(int p0) {
    return SBC_1056EC(SBC_11AA58(), p0);
}

int Zone136120(int p0) {
    return SBC_1059E0(SBC_11AA58(), (u8)(p0 != 0));
}

int Zone13615C(int p0) {
    return SBC_105A58(SBC_11AA58(), (u8)(p0 != 0));
}

int Zone1362A8(int p0) {
    return SBC_105D30(SBC_11AA58(), p0);
}

int Zone1362DC(int p0) {
    return SBC_105D5C(SBC_11AA58(), p0);
}

void Zone1366C0() {
    SBC_A341C(SBC_11AA58());
    if ((u8)SBC_A35EC(702)) {
        SBC_A3668();
    }
}

void Zone1366F8() {
    SBC_A341C(SBC_11AA58());
    if ((u8)SBC_A35EC(703)) {
        SBC_A3668();
    }
}

#include "shared/ZoneApi132450.hand.inc"

#include "shared/ZoneApi132450.m2c.inc"
#include "shared/ZoneApi132450.hand2.inc"
#include "shared/ZoneApi132450.hand3.inc"
