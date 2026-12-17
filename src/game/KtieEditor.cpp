// The phone-keypad text entry (KtieEditor) of main.dol: the editor state
// (static), the input of text a reel at a time, its drawing, and the
// quick-chat words. See include/game/main/KtieEditor.h. The editor object
// lives in a 4-byte static slot (operator new). Placeholder names.
// NONMATCHING (.text 96%): mostly register allocation; the data sections
// are still extern by their lbl_ names. MWCC merges a chain like
// c == 0x8149 || c == 0x8148 into a range check when c is a u16 read
// straight from memory; the original doesn't: its checks take a u32 and are
// passed a named u16 local (IsSentenceEnd in fn_8001C5B0 and fn_8001E178).
// Dead ends: the KPadPressed/KPadRepeat pad address (base + port * 0x28)
// colours its two registers the other way round in fn_8001CCF4, fn_8001D22C
// and fn_8001D470 (typed KPad indexing and a pad-pointer parameter change
// nothing). fn_8001C8E0/fn_800200D4 merge the 0xFD/0xFE checks into a range
// that the original keeps as two compares (a u32 helper doesn't help there).
// fn_8001EB9C: the original keeps &t.e[0].v in a saved register (frame 112,
// three saved GPRs); a float[4][2] table and other pragmas didn't do it.
// fn_800201F8 only lacks a clrlwi on the final return c ((u16)c gives it).
#include "types.h"
#include "game/common.h"
#include "game/main/KtieEditor.h"

struct KTexRect {
    f32 u0, v0, u1, v1;
};
typedef struct KEd KEd;
typedef struct KHira KHira;
typedef struct KVt KVt;
struct KEd {
    /* 0x0 */ KVt *vtable0;   /* inferred */
};
struct KHira {
    /* 0x00 */ void *unk0;                          /* inferred */
    /* 0x04 */ s32 unk4;                            /* inferred */
    /* 0x08 */ f32 unk8;                            /* inferred */
    /* 0x0C */ f32 unkC;                            /* inferred */
    /* 0x10 */ char pad10[0x50];                    /* maybe part of unkC[0x15]s32 */
    /* 0x60 */ f32 unk60;                           /* inferred */
    /* 0x64 */ f32 unk64;                           /* inferred */
    /* 0x68 */ s32 unk68;                           /* inferred */
    /* 0x6C */ f32 unk6C;                           /* inferred */
    /* 0x70 */ f32 unk70;                           /* inferred */
    /* 0x74 */ f32 unk74;                           /* inferred */
    /* 0x78 */ s32 unk78;                           /* inferred */
    /* 0x7C */ f32 unk7C;                           /* inferred */
    /* 0x80 */ f32 unk80;                           /* inferred */
    /* 0x84 */ f32 unk84;                           /* inferred */
    /* 0x88 */ s32 unk88;                           /* inferred */
    /* 0x8C */ f32 unk8C;                           /* inferred */
    /* 0x90 */ f32 unk90;                           /* inferred */
    /* 0x94 */ s32 unk94;                           /* inferred */
    /* 0x98 */ s32 unk98;                           /* inferred */
    /* 0x9C */ s32 unk9C;                           /* inferred */
    /* 0xA0 */ f32 unkA0;                           /* inferred */
    /* 0xA4 */ s32 unkA4;                           /* inferred */
    /* 0xA8 */ s32 unkA8;                           /* inferred */
    /* 0xAC */ s32 unkAC;                           /* inferred */
    /* 0xB0 */ f32 unkB0;                           /* inferred */
    /* 0xB4 */ s32 unkB4;                           /* inferred */
    /* 0xB8 */ s32 unkB8;                           /* inferred */
    /* 0xBC */ s32 unkBC;                           /* inferred */
};
struct KVt {
    /* 0x00 */ s32 *lbl_804D58BC;
    /* 0x04 */ s32 unk4;                            /* inferred */
    /* 0x08 */ s32 (*IsReady)(KEd *);
    /* 0x0C */ u16 (*unkC)();                       /* inferred */
    /* 0x10 */ void (*ComposeChar)(KEd *, s8, s8, s8);
    /* 0x14 */ s32 (*GetString)(KEd *, s8, s8, s8);
    /* 0x18 */ s32 unk18;                           /* inferred */
    /* 0x1C */ s32 unk1C;                           /* inferred */
};
class mpsStream;
extern "C" {
// prototypes of the m2c drafts
void fn_8001BCF0();
void fn_8001C1D4();
u16 fn_8001C37C(u16 arg0, u16 arg1);
void fn_8001F4D4(void* ctx);
void fn_800202E0();
s32 fn_80021F5C(u8 *);
s32 fn_8002D59C(s16, s16, s32, u16);
s32 fn_8002D9D8(s16, s16, s32, const char*);
s32 fn_8002E0D4(s32);
s32 fn_8002F36C();
struct KGXColor;
s32 fn_8002F5A4(s16 x, s16 y, s32 z, s32 w, s32 h, const KGXColor* color); // a filled box
s32 fn_8002FFD4();
// prototypes of the written functions (build/scratch/kproto.py)
void fn_8001BCF4(int maxLen, u8 port, s32 (*change)(u16*), s32 (*done)(s32), int kana, u8* text, int mode, int e);
int fn_8001BF20(u8* msg);
void fn_8001BF98(void);
void fn_8001BFB8(void);
void fn_8001BFF0(u8* msg);
int fn_8001C018(u8* msg);
void fn_8001C124(void);
void fn_8001C1C0(s16 a, u8 b, void (*cancel)());
void fn_8001C1EC(u8 on);
void fn_8001C254(void);
const char* fn_8001C28C(void);
void fn_8001C2A8(u16* c);
void fn_8001C2DC(u16* c, int n);
s32 fn_8001C40C(u16 c);
u16 fn_8001C478(u16 c);
u8 fn_8001C508(u8* s);
u8 fn_8001C54C(void);
u8 fn_8001C574(u8* s);
void fn_8001C5B0(u16* s);
void fn_8001C794(void);
void fn_8001C840(u8* text);
void fn_8001C8E0(u16* s);
u16* fn_8001C9F4(u16* p, u8* out);
void fn_8001CA6C(u16 c, u16 n);
void fn_8001CAD8(void);
void fn_8001CB2C(void* ctx);
void fn_8001CC48(void* ctx);
void fn_8001CCF4(void* ctx);
void fn_8001D22C(void* ctx);
void fn_8001D470(void* ctx);
void fn_8001D998(void* ctx);
u8 fn_8001DA78(void* ctx, u16 c);
void fn_8001DB24(void* ctx, u16 c, u8 flag);
void fn_8001DBC8(void* ctx, u8* s, u8 flag);
void fn_8001DCA4(void* ctx);
void fn_8001DCD0(void* ctx);
void fn_8001DD4C(void* ctx);
void fn_8001DE04(void* ctx);
void fn_8001DE58(void* ctx);
u16 fn_8001DEEC(void* ctx);
void fn_8001DF18(void* ctx, int mode);
void fn_8001DFDC(void* ctx);
void fn_8001E0C0(void* ctx);
void fn_8001E0EC(void);
void fn_8001E118(void);
void fn_8001E144(void);
u16* fn_8001E178(void* ctx);
void fn_8001E218(void* ctx, u16* s);
int fn_8001E3A0(void* ctx, u16* out);
void fn_8001E4C0(void* ctx);
void fn_8001E4FC(void* ctx);
void fn_8001E550(void* ctx);
void fn_8001E61C(void);
void fn_8001E628(void* ctx);
int fn_8001E634(KtieEditor* ed);
void fn_8001E708(void* ctx);
void fn_8001E83C(void* ctx);
void fn_8001EB9C(void* ctx);
void fn_8001EDC8(void* ctx);
s16 fn_8001EEBC(void* ctx);
s16 fn_8001EED0(void* ctx);
void fn_8001EEE4(void* ctx, s16* x, s16* y);
void fn_8001EF98(void* ctx, s16* x, s16* y);
void fn_8001F010(void* ctx, s16* x, s16* y);
void fn_8001F158(void* ctx);
void fn_8001F310(void* ctx);
void fn_8001F6AC(void* ctx);
void fn_8001F8D0(void* ctx);
void fn_8001FA4C(void* ctx);
void fn_8001FB54(void* ctx);
void fn_8001FC88(void* ctx, s16* x, s16* y);
void fn_8001FD24(void* ctx, s16* x, s16* y);
void fn_8001FDFC(void* ctx, u16 c);
void fn_8001FE3C(int a, u16* text);
void fn_8001FE70(void);
void fn_8001FF90(void* ctx);
void fn_8001FFB8(void* ctx, s16 x, s16 y);
void fn_800200D4(u8* dst, int size, u16* src);
u16 fn_800201F8(u16 c);
void* __ct__16KtieEditorNumberFv(void* mem); // KtieEditorNumber (ktie_editor_digits.cpp)
void fn_80021EEC(int a, u8* pad);
void fn_80022D50(u8* pad);
void fn_80022D90(u8* pad);
u8 fn_80022DE0(u8* pad);
void fn_80029D18(int sound);
int fn_8002D8B0(int n);
void fn_8002F108(void);
void fn_8002FBA4(int a, Color color);
void fn_8002FC08(int a);
void fn_8002FC38(void);
void fn_8002FC3C(const KTexRect* uv, s16 x0, s16 y0, s16 x1, s16 y1, s16 z);
void fn_8002FF78(void);
extern u8 lbl_804D7610[4]; // the editor's storage
extern KHira* lbl_804D7614;
extern s16 lbl_804D7636;
extern u16 lbl_80304B4C[];
extern int lbl_804D7620;
extern s32 (*lbl_804D7618)(u16*);
extern s32 (*lbl_804D761C)(s32);
extern u8 lbl_8030A138[];
// The screen layers (fades.cpp's ScreenLayer[4]); only layer 0's type is read here.
struct KScreenLayer { int mType; u8 mRest[0x2C - 4]; };
extern KScreenLayer lbl_804605AC[4];
extern s32 lbl_804D75F0;
extern Color lbl_804D75F8;
extern Color lbl_804D75FC;
extern Color lbl_804D7600;
extern Color lbl_804D7604;
extern Color lbl_804D7608;
extern Color lbl_804D760C;
extern s32 lbl_804D7628;
extern s16 lbl_804D7630;
extern s8 lbl_804D7634;
extern s8 lbl_804D7635;
extern s8 lbl_804D7638;
extern s8 lbl_804D7639;
extern s16 lbl_804D763A;
extern s16 lbl_804D763C;
extern s16 lbl_804D763E;
extern s16 lbl_804D7640;
extern s16 lbl_804D7642;
extern s16 lbl_804D7644;
extern s16 lbl_804D7646;
extern s16 lbl_804D7648;
extern s8 lbl_804D764A;
extern u32 lbl_804D764C;
extern u16 lbl_804D7650[4];
extern u16 lbl_804D7658[4];
extern s8 lbl_804D7660;
extern s8 lbl_804D7661;
// A colour held as one word (copied from a Color with a word copy).
struct KColorWord {
    u8 r, g, b, a;
    KColorWord(const Color& c) { *(u32*)this = *(const u32*)&c; }
};
extern KColorWord lbl_804D7664;
#define sTextColor (*(Color*)&lbl_804D7664)
extern s16 lbl_804D7CDC;
extern s16 lbl_804D7CE6;
extern s32 lbl_804DA768;
extern s32 lbl_800F7688;
extern s32 gap_07_800F7691_data;
extern s32 lbl_800F7694;
extern s32 lbl_800F76A0;
extern s32 gap_07_800F76AD_data;
extern s32 lbl_800F76B0;
extern s32 gap_07_800F76BB_data;
extern s32 lbl_800F76BC;
extern s32 gap_07_800F76C7_data;
extern s32 lbl_800F76C8;
extern s32 gap_07_800F76D4_data;
extern s32 lbl_800F76DC;
extern s32 lbl_800F76EC;
extern s32 lbl_800F76F8;
extern s32 lbl_800F7704;
extern s32 gap_07_800F770F_data;
extern s32 lbl_800F7714;
extern s32 lbl_800F7720;
extern s32 lbl_800F772C;
extern s32 lbl_800F773C;
extern s32 lbl_800F7748;
extern s32 lbl_800F7758;
extern s32 lbl_800F7768;
extern s32 lbl_800F7774;
extern s32 lbl_800F7780;
extern s32 lbl_800F778C;
extern s32 lbl_800F7798;
extern s32 lbl_800F77A4;
extern s32 lbl_800F77B4;
extern s32 lbl_800F77C0;
extern s32 lbl_800F77CC;
extern s32 lbl_800F77D8;
extern s32 lbl_800F77E4;
extern s32 lbl_800F77F0;
extern s32 lbl_800F77FC;
extern s32 lbl_800F780C;
extern s32 lbl_800F7818;
extern s32 lbl_800F7828;
extern s32 lbl_800F7834;
extern s32 lbl_800F7840;
extern s32 lbl_800F7850;
extern s32 lbl_800F785C;
extern s32 lbl_800F7868;
extern s32 lbl_800F7874;
extern s32 gap_07_800F787B_data;
extern s32 lbl_800F7880;
extern s32 lbl_800F788C;
extern s32 gap_07_800F7892_data;
extern s32 lbl_800F7898;
extern s32 lbl_800F78A4;
extern s32 lbl_800F78B4;
extern s32 lbl_800F78C0;
extern s32 lbl_800F78CC;
extern s32 lbl_800F78D8;
extern s32 lbl_800F78E4;
extern s32 lbl_800F78F0;
extern s32 lbl_800F7900;
extern s32 lbl_800F7910;
extern s32 lbl_800F791C;
extern s32 lbl_800F7928;
extern s32 lbl_800F7934;
extern s32 lbl_800F7940;
extern s32 lbl_800F794C;
extern s32 lbl_800F7958;
extern s32 lbl_800F7964;
extern s32 lbl_800F7974;
extern s32 lbl_800F7980;
extern s32 lbl_800F798C;
extern s32 lbl_800F7998;
extern s32 lbl_800F79A4;
extern s32 lbl_800F79B0;
extern s32 lbl_800F79BC;
extern s32 lbl_800F79C8;
extern s32 lbl_800F79D4;
extern s32 lbl_800F79E0;
extern s32 lbl_800F79F0;
extern s32 lbl_800F79FC;
extern s32 lbl_800F7A08;
extern s32 lbl_800F7A14;
extern s32 lbl_800F7A24;
extern s32 lbl_800F7A30;
extern s32 lbl_800F7A3C;
extern s32 lbl_800F7A48;
extern s32 lbl_800F7A54;
extern s32 lbl_800F7A60;
extern s32 lbl_800F7A6C;
extern s32 lbl_800F7A78;
extern s32 lbl_800F7A84;
extern s32 lbl_800F7A90;
extern s32 lbl_800F7A9C;
extern s32 lbl_800F7AA8;
extern s32 lbl_800F7AB4;
extern s32 lbl_800F7AC0;
extern s32 lbl_800F7AD0;
extern s32 lbl_800F7ADC;
extern s32 lbl_800F7AEC;
extern s32 lbl_800F7AF8;
extern s32 lbl_800F7B04;
extern s32 lbl_800F7B10;
extern s32 lbl_800F7B1C;
extern s32 lbl_800F7B28;
extern s32 lbl_800F7B34;
extern s32 lbl_800F7B44;
extern s32 gap_07_800F7B4A_data;
extern s32 lbl_800F7B50;
extern s32 lbl_800F7B5C;
extern s32 lbl_800F7B68;
extern s32 lbl_800F7B78;
extern s32 lbl_800F7B84;
extern s32 lbl_800F7B90;
extern s32 lbl_800F7B9C;
extern s32 lbl_800F7BA8;
extern s32 lbl_800F7BB4;
extern s32 lbl_800F7BC0;
extern s32 lbl_800F7BD4;
extern s32 lbl_800F7BE0;
extern s32 lbl_800F7BEC;
extern s32 lbl_800F7BF8;
extern s32 lbl_800F7C04;
extern s32 lbl_800F7C10;
extern s32 lbl_800F7C20;
extern s32 gap_07_800F7C28_data;
extern s32 lbl_800F7C2C;
extern s32 lbl_800F7C3C;
extern s32 lbl_800F7C48;
extern s32 lbl_800F7C60;
extern s32 lbl_800F7C6C;
extern s32 lbl_800F7C78;
extern s32 lbl_800F7C84;
extern s32 lbl_800F7C90;
extern s32 lbl_800F7C9C;
extern s32 lbl_800F7CAC;
extern s32 lbl_800F7CBC;
extern s32 lbl_800F7CC8;
extern s32 lbl_800F7CD4;
extern s32 lbl_800F7CE4;
extern s32 lbl_800F7CF0;
extern s32 lbl_800F7D04;
extern s32 lbl_800F7D10;
extern s32 lbl_800F7D1C;
extern s32 lbl_800F7D28;
extern s32 lbl_800F7D34;
extern s32 lbl_800F7D40;
extern s32 lbl_800F7D4C;
extern s32 lbl_800F7D58;
extern s32 lbl_800F7D64;
extern s32 lbl_800F7D70;
extern s32 lbl_800F7D7C;
extern s32 lbl_800F7D8C;
extern u16* lbl_800F7D98[0xAF];
extern u16 lbl_800F8054[0x158];
extern s16 lbl_800F8310[6];
extern s32 lbl_800F831C;
extern s32 gap_07_800F8327_data;
extern KVt __vt__10KtieEditor;
extern s32 lbl_80304B40;
extern u16 lbl_80304D50[0x2710];
extern u16 lbl_80309B70[300];
extern u8 lbl_80309DC8[0x208];
extern s32 lbl_804D5788;
extern s32 lbl_804D5790;
extern s32 lbl_804D5798;
extern s32 gap_09_804D579B_sdata;
extern s32 lbl_804D57A0;
extern s32 lbl_804D57A8;
extern s32 gap_09_804D57AE_sdata;
extern s32 lbl_804D57B0;
extern s32 lbl_804D57B8;
extern s32 lbl_804D57C0;
extern s32 lbl_804D57C8;
extern s32 lbl_804D57D0;
extern s32 lbl_804D57D8;
extern s32 lbl_804D57E0;
extern s32 gap_09_804D57E6_sdata;
extern s32 lbl_804D57E8;
extern s32 lbl_804D57F0;
extern s32 lbl_804D57F8;
extern s32 lbl_804D5800;
extern s32 lbl_804D5808;
extern s32 lbl_804D5810;
extern s32 lbl_804D5818;
extern s32 lbl_804D5820;
extern s32 lbl_804D5828;
extern s32 lbl_804D5830;
extern s32 lbl_804D5838;
extern s32 lbl_804D5840;
extern s32 lbl_804D5848;
extern s32 lbl_804D5850;
extern s32 lbl_804D5858;
extern s32 lbl_804D5860;
extern s32 lbl_804D5868;
extern s32 lbl_804D5870;
extern s32 lbl_804D5878;
extern s32 lbl_804D5880;
extern s32 lbl_804D5888;
extern s32 lbl_804D5890;
extern s32 lbl_804D5898;
extern s32 lbl_804D58A0;
extern s16 lbl_804D58A8;
extern s16 lbl_804D58AA;
extern s16 lbl_804D58AC;
extern s16 lbl_804D58AE;
extern s8 lbl_804D58B0;
extern s8 lbl_804D58B1;
extern s8 lbl_804D58B2;
extern s8 lbl_804D58B3;
extern u8 lbl_804D58B4[8];
extern s32 lbl_804D58BC;
extern s32 lbl_800E2808;
extern KHira lbl_800E2888;
struct KUV {
    f32 u, v;
};
struct KUVTable {
    KUV e[4];
};
extern const KUVTable lbl_800E2898; // the mode panel's texture origins
extern const KTexRect lbl_800E28D8;
extern const KTexRect lbl_800E2948;
extern s32 lbl_800E2958;
extern u16 *lbl_804D9458;
extern u8 lbl_804D945C;
extern u8 lbl_804D945D;
extern s32 lbl_804D94A0;
struct KGXColor {
    u8 r, g, b, a;
};
void GXSetChanMatColor(int chan, KGXColor color);
s32 ReadU16s__9mpsStreamFPUsUl(mpsStream *self, u16 *arg0, u32 arg1);
s32 ReadU32__9mpsStreamFPUl(mpsStream *self, u32 *arg0);
s32 WriteData__9mpsStreamFPvUl(mpsStream *self, void *arg0, u32 arg1);
s32 WriteU32__9mpsStreamFUl(mpsStream *self, u32 arg0);
s32 memcpy(void *, u8 *, s32);
s32 strcpy(u8 *, u8 *);
u32 strlen(u8 *);



}

#define sStorage lbl_804D7610
#define sEditor (*(KtieEditor**)&lbl_804D7614)

KtieEditor::KtieEditor() {
    sEditor = (KtieEditor*)sStorage;
    lbl_804D7618 = 0;
    lbl_804D761C = 0;
    fn_8001C1C0(0, 0, 0);
}

KtieEditor::~KtieEditor() {
    sEditor = 0;
}

void* KtieEditor::operator new(unsigned long size) {
    if (size > 4) {
        while (true) {
        }
    }
    if (sEditor) {
        delete sEditor;
    }
    return sStorage;
}

void KtieEditor::operator delete(void* p) {}

#define KTIE_METHODS_HERE


extern "C" {
#if 0 // hand-written below
KEd *__ct__10KtieEditorFv(KEd *this) {
    this->vtable0 = &__vt__10KtieEditor;
    lbl_804D7614 = &lbl_804D7610;
    lbl_804D7618 = NULL;
    lbl_804D761C = NULL;
    fn_8001C1C0(0, 0U, NULL);
    return this;
}
#endif
#if 0 // hand-written below
KHira *__nw__10KtieEditorFUl(KEd *this, u32 arg0) {
    if (this > 4U) {
loop_1:
        goto loop_1;
    }
    if ((KHira *) lbl_804D7614 != NULL) {
        __dt__10KtieEditorFv((KVt **)1);
    }
    return &lbl_804D7610;
}
#endif
void fn_8001BCF4(int maxLen, u8 port, s32 (*change)(u16*), s32 (*done)(s32), int kana, u8* text, int mode, int e) {
    gKtieCol = 2;
    gKtieRow = 1;
    lbl_804D7634 = 0;
    lbl_804D7635 = 0;
    lbl_804D7638 = 0;
    lbl_804D58B0 = 1;
    lbl_804D58B1 = 1;
    lbl_804D58B2 = 1;
    lbl_804D58B3 = 1;
    lbl_804D7639 = 0;
    lbl_804D763A = 0;
    lbl_804D763C = 0;
    lbl_804D763E = 0;
    lbl_804D7640 = 0;
    lbl_804D7642 = 0;
    lbl_804D58A8 = lbl_804D58AC;
    lbl_804D58AA = lbl_804D58AE;
    if (kana >= 5 || kana < 0) {
        while (true) {
        }
    }
    gKtieKana = kana;
    if (mode != -1) {
        lbl_804D58A0 = mode;
    }
    gKtieOptions[0] = 1;
    switch (kana) {
    case 0:
    case 3:
    case 4:
        gKtieOptions[1] = 1;
        gKtieOptions[2] = 1;
        gKtieOptions[3] = 1;
        if (-1 == lbl_804D58A0 || !gKtieOptions[lbl_804D58A0]) {
            lbl_804D58A0 = 1;
        }
        break;
    case 1:
        gKtieOptions[1] = 1;
        gKtieOptions[2] = 1;
        gKtieOptions[3] = 0;
        if (-1 == lbl_804D58A0 || !gKtieOptions[lbl_804D58A0]) {
            lbl_804D58A0 = 1;
        }
        lbl_804D58B3 = 0;
        break;
    case 2:
        gKtieOptions[3] = 1;
        gKtieOptions[1] = 0;
        gKtieOptions[2] = 0;
        if (-1 == lbl_804D58A0 || !gKtieOptions[lbl_804D58A0]) {
            lbl_804D58A0 = 3;
        }
        lbl_804D58B2 = 0;
        lbl_804D58B3 = 0;
        break;
    default:
        while (true) {
        }
    }
    lbl_804D7644 = 0;
    fn_8001C1C0(0, 0, 0);
    if (maxLen <= 0 || maxLen > 0x100) {
        while (true) {
        }
    }
    lbl_804D7630 = maxLen;
    lbl_804D58B4[0] = port;
    *(int*)(lbl_804D58B4 + 4) = e;
    fn_80022D50(lbl_804D58B4);
    fn_8001C840(text);
    fn_8001E0EC();
    fn_8001E118();
    fn_8001E144();
    lbl_804D7628 = 1;
    fn_8001C794();
    lbl_804D7618 = change;
    lbl_804D761C = done;
    if (lbl_804D58B3) {
        fn_8001E4C0(lbl_804D7614);
    }
}
int fn_8001BF20(u8* msg) {
    if (*(int*)(msg + 0x204) != -1) {
        fn_8001BCF4(*(int*)(msg + 0x214), msg[0x210], *(s32 (**)(u16*))(msg + 0x208), *(s32 (**)(s32))(msg + 0x20C),
                    *(int*)(msg + 0x218), 0, *(int*)(msg + 0x204), 3);
        fn_8001DBC8(lbl_804D7614, msg, 1);
        fn_8001BFF0(msg);
        return 1;
    }
    return 0;
}
void fn_8001BF98(void) {
    fn_8001BFB8();
}
void fn_8001BFB8(void) {
    if (lbl_804D7628 != 0) {
        lbl_804D7628 = 0;
        fn_80022D90(lbl_804D58B4);
    }
}
void fn_8001BFF0(u8* msg) {
    *(u16*)msg = 0;
    *(int*)(msg + 0x204) = -1;
    *(int*)(msg + 0x208) = 0;
    *(int*)(msg + 0x20C) = 0;
    msg[0x210] = 0;
    *(int*)(msg + 0x214) = 0;
    *(int*)(msg + 0x218) = 0;
}
int fn_8001C018(u8* msg) {
    if (lbl_804D7628 == 1) {
        const char* text = fn_8001C28C();
        int len = strlen((u8*)text);
        memcpy(msg, (u8*)text, len);
        ((u16*)msg)[len / 2] = 0;
        *(int*)(msg + 0x204) = lbl_804D58A0;
        msg[0x210] = lbl_804D58B4[0];
        *(s32 (**)(u16*))(msg + 0x208) = lbl_804D7618;
        *(s32 (**)(s32))(msg + 0x20C) = lbl_804D761C;
        *(int*)(msg + 0x214) = lbl_804D7630;
        *(int*)(msg + 0x218) = gKtieKana;
        lbl_804D7628 = 0;
        fn_80022D90(lbl_804D58B4);
        return 1;
    }
    return 0;
}
void fn_8001C0D4(void) {
    s32 var_ctr;
    s32 var_r3;

    for (var_r3 = 0; var_r3 < 0x2710; var_r3++) {
        lbl_80304D50[var_r3] = 0xFFFF;
    }
    lbl_804D764C = 0;
    gKtieKana = 0;
    lbl_804D58AC = 0x44;
    lbl_804D58A8 = 0x44;
    lbl_804D58AE = 0xA4;
    lbl_804D58AA = 0xA4;
}
void fn_8001C124(void) {
    if (lbl_804D7614) {
        if (lbl_804D7628 == 1) {
            if (lbl_804D7644 > 0) {
                lbl_804D7644--;
            }
            if (lbl_804D763E > 0) {
                lbl_804D763E--;
            }
            fn_8001F010(lbl_804D7614, &lbl_804D763A, &lbl_804D763C);
            fn_8001CB2C(lbl_804D7614);
            if (lbl_804D58B1) {
                fn_8001FE70();
            }
        } else if (lbl_804D7628 == 2 || lbl_804D7628 == 3) {
            lbl_804D7628 = 0;
        }
    }
}
void fn_8001C1C0(s16 a, u8 b, void (*cancel)()) {
    lbl_804D7646 = a;
    lbl_804D7648 = a;
    lbl_804D764A = b;
    lbl_804D7620 = (int)cancel;
}
void fn_8001C1D4(void) {
    if ((s8) lbl_804D764A == 0) {
        lbl_804D7648 = lbl_804D7646;
    }
}
void fn_8001C1EC(u8 on) {
    KHira* ed = lbl_804D7614;
    if (ed == 0) {
        while (true) {
        }
    }
    if (lbl_804D58B3 != on) {
        lbl_804D58B3 = on;
        if (lbl_804D58B3) {
            fn_8001E4C0(ed);
        } else {
            fn_8001E0EC();
            fn_8001E118();
            fn_8001DE04(lbl_804D7614);
        }
    }
}
void fn_8001C254(void) {
    if (lbl_804D7614 && lbl_804D7628 == 1) {
        fn_8001E708(lbl_804D7614);
    }
}
const char* fn_8001C28C(void) {
    const char* text = (const char*)lbl_80304B4C;
    if (lbl_804D7628 == 0) {
        text = 0;
    }
    return text;
}
void fn_8001C2A8(u16* c) {
    u16 v = *c;
    for (u16* p = lbl_804D9458; *p != 0x8140; p++) {
        if (v == *p) {
            *c = p[1];
            return;
        }
    }
}
void fn_8001C2DC(u16* c, int n) {
    for (int i = 0; i < n; i++) {
        fn_8001C2A8(c);
    }
}
// Katakana to hiragana (SJIS); other characters are returned as they are.
int fn_8001C32C(int c) {
    if ((u16)c >= 0x8340 && (u16)c <= 0x837E) {
        return c - 0xA1;
    }
    if ((u16)c >= 0x8380 && (u16)c <= 0x8393) {
        return c - 0xA2;
    }
    if ((u16)c == 0x8394) {
        return 0x82A4;
    }
    return c;
}
// A character with a mark applied (0x814A dakuten, 0x814B handakuten,
// 0x81A0 the plain form): the matching member of its group in the form
// table; the character itself if it has no such form.
u16 fn_8001C37C(u16 c, u16 mark) {
    u16* p;
    u16* group = 0;
    for (p = lbl_804D9458; *p != 0x8140; p++) {
        if (*p == 0xFFFF) {
            group = p;
        } else if (c == *p) {
            switch (mark) {
            case 0x814A:
                return group[2];
            case 0x814B:
                return group[3];
            case 0x81A0:
                return group[1];
            }
            return c;
        }
    }
    return c;
}
// The number of forms of a character: its group in the form table (groups
// start with 0xFFFF, the table ends with 0x8140) less one; 1 if it has none.
s32 fn_8001C40C(u16 c) {
    u16* p;
    u16* group = 0;
    for (p = lbl_804D9458; *p != 0x8140; p++) {
        if (*p == 0xFFFF) {
            group = p;
        }
        if (c == *p) {
            u16* q;
            int n = 0;
            for (q = group + 1; *q != 0xFFFF && *q != 0x8140; q++) {
                n++;
            }
            return n - 1;
        }
    }
    return 1;
}
// The mark a character carries (its position in its group of the form
// table): 0x81A0 plain, 0x814A dakuten, 0x814B handakuten.
u16 fn_8001C478(u16 c) {
    u16* p;
    int k = 0;
    for (p = lbl_804D9458; *p != 0x8140; k++, p++) {
        if (*p == 0xFFFF) {
            k = 0;
        } else if (c == *p) {
            switch (k) {
            case 1:
                return 0x81A0;
            case 2:
                return 0x814A;
            case 3:
                return 0x814B;
            }
        }
    }
    return 0x81A0;
}
u8 fn_8001C508(u8* s) {
    if ((s8)*s == 0) {
        return 1;
    }
    return fn_8001C574(s) != 0;
}
u8 fn_8001C54C(void) {
    return fn_8001C508((u8*)lbl_80304B4C);
}
u8 fn_8001C574(u8 *arg0) {
    u16 temp_r4;
    u8 *var_r3;

    var_r3 = arg0;
    if ((s8) *var_r3 == 0) {
        return 1U;
    }
loop_2:
    temp_r4 = *(u16*)var_r3;
    var_r3 += 2;
    if ((u8) temp_r4 != 0) {
        if (temp_r4 != 0x8140) {
            return 0U;
        }
        goto loop_2;
    }
    return 1U;
}
static inline u8 IsSentenceEnd(u32 c) {
    u8 end = 0;
    if (c == 0x8149 || c == 0x8148 || c == 0x8142) {
        end = 1;
    }
    return end;
}
void fn_8001C5B0(u16* s) {
    u16 sentence[0x108];
    if (s == 0) {
        while (true) {
        }
    }
    if (strlen((u8*)s) > 0x200) {
        while (true) {
        }
    }
    u16* out = sentence;
    u16* p = s;
    u16 c;
    while (true) {
        c = *p++;
        if (!(c & 0xFF) || IsSentenceEnd(c)) {
            if (IsSentenceEnd(c)) {
                *out++ = c;
                do {
                    c = *p++;
                } while (IsSentenceEnd(c));
                p--;
            }
            if (out != sentence) {
                *out = 0;
                if (strlen((u8*)sentence) > 2) {
                    u16 second = sentence[1];
                    if (!IsSentenceEnd(second)) {
                        fn_8001C8E0(sentence);
                    }
                }
            }
            if (!(c & 0xFF)) {
                break;
            }
            out = sentence;
        } else {
            *out++ = c;
        }
    }
}
void fn_8001C70C(mpsStream *arg0) {
    ReadU32__9mpsStreamFPUl(arg0, &lbl_804D764C);
    ReadU16s__9mpsStreamFPUsUl(arg0, lbl_80304D50, 0x2710U);
}
void fn_8001C750(mpsStream *arg0) {
    WriteU32__9mpsStreamFUl(arg0, lbl_804D764C);
    WriteData__9mpsStreamFPvUl(arg0, lbl_80304D50, 0x4E20U);
}
void fn_8001C794(void) {
    switch (lbl_804D58A0) {
    case 1:
        new KtieEditorHiragana();
        break;
    case 2:
        new KtieEditorKatakana();
        break;
    case 3:
        new KtieEditorAlphabetL();
        break;
    case 0: {
        void* p = KtieEditor::operator new(4);
        if (p) {
            __ct__16KtieEditorNumberFv(p);
        }
        break;
    }
    default:
        while (true) {
        }
    }
}
void fn_8001C840(u8* text) {
    for (int i = 0; i < 0x101; i++) {
        lbl_80304B4C[i] = 0;
    }
    lbl_804D7636 = 0;
    if (text) {
        u32 len = strlen(text);
        if (len & 1) {
            while (true) {
            }
        }
        u32 n = len / 2;
        if (n > lbl_804D7630) {
            while (true) {
            }
        }
        strcpy((u8*)lbl_80304B4C, text);
        lbl_804D7636 = n;
    }
}
void fn_8001C8E0(u16* s) {
    u32 n = strlen((u8*)s) / 2;
    if (lbl_804D764C + (n + 2) >= 0x2710) {
        lbl_804D764C = 0;
    }
    u16* p = &lbl_80304D50[lbl_804D764C++];
    *p++ = 0xFFF0;
    u16 c;
    while ((c = *s) & 0xFF00) {
        u8 ok = 0;
        if ((c >= 0x81 && c <= 0x9F) || (c >= 0xE0 && c <= 0xEF) || c == 0xFD || c == 0xFE || c >= 0x100) {
            ok = 1;
        }
        if (!ok) {
            while (true) {
            }
        }
        *p++ = *s++;
        if (++lbl_804D764C >= 0x2710) {
            while (true) {
            }
        }
    }
    *p = 0;
    lbl_804D764C++;
}
u16* fn_8001C9F4(u16* p, u8* out) {
    u16* end = lbl_80304D50 + 0x2710;
    u16 c;
    while ((c = *p) != 0xFFF0) {
        if (c == 0xFFFF) {
            return 0;
        }
        p++;
        if (p >= end) {
            return 0;
        }
    }
    strcpy(out, (u8*)(p + 1));
    return p + 1;
}
// One entry of the next-character scores: a character and its score.
struct KScore {
    u16 c;
    u16 score;
};

// Adds n to c's score (taking the first free entry if it has none; the
// score saturates at 0xFFFF).
void fn_8001CA6C(u16 c, u16 n) {
    KScore* scores = (KScore*)lbl_80309B70;
    for (int i = 0; i < 0x96; i++) {
        u16 v = scores[i].c;
        if (v == 0 || c == v) {
            u16* score = &((KScore*)lbl_80309B70)[i].score;
            u32 sum = n + *score;
            if (sum > 0xFFFF) {
                sum = 0xFFFF;
            }
            *score = sum;
            scores[i].c = c;
            return;
        }
    }
}
void fn_8001CAD8(void) {
    for (int i = 0; i < 0xAF; i++) {
        fn_8001C8E0(lbl_800F7D98[i]);
    }
}
// Whether a screen layer type is in 4..5 (and so on: each level adds one
// type; the original nests them like this).
static inline u8 KLayerType4to5(int state) {
    u8 r = 1;
    if (!((u32)(state - 4) <= 1)) {
        r = 0;
    }
    return r;
}
static inline u8 KLayerType4to6(int state) {
    u8 r = 1;
    if (!KLayerType4to5(state) && state != 6) {
        r = 0;
    }
    return r;
}
static inline u8 KLayerType4to7(int state) {
    u8 r = 1;
    if (!KLayerType4to6(state) && state != 7) {
        r = 0;
    }
    return r;
}
static inline u8 KLayerType4to8(int state) {
    u8 r = 1;
    if (!KLayerType4to7(state) && state != 8) {
        r = 0;
    }
    return r;
}
void fn_8001CB2C(void* ctx) {
    if (fn_80022DE0(lbl_804D58B4)) {
        if (!KLayerType4to8(lbl_804605AC[0].mType)) {
            fn_80021EEC(2, lbl_804D58B4);
            if (lbl_804D7638) {
                fn_8001D470(ctx);
            } else {
                fn_8001CCF4(ctx);
            }
            if (lbl_804D7646 > 0) {
                if (--lbl_804D7648 <= 0) {
                    void (*cancel)() = (void (*)())lbl_804D7620;
                    lbl_804D7646 = 0;
                    if (cancel) {
                        cancel();
                    }
                }
            }
        }
    }
}
void fn_8001CC48(void* ctx) {
    fn_8001E628(ctx);
    if (fn_8001C54C()) {
        lbl_804D7628 = 3;
        lbl_80304B4C[0] = 0;
    } else {
        lbl_804D7628 = 2;
        fn_8001DD4C(ctx);
        if (lbl_804D58B2) {
            fn_8001C5B0(lbl_80304B4C);
        }
    }
    if (lbl_804D761C) {
        lbl_804D761C(lbl_804D7628);
    }
    if (lbl_804D7639 == 0) {
        lbl_804D58AC = lbl_804D58A8;
        lbl_804D58AE = lbl_804D58AA;
    }
}
// One pad's state in main.dol's table (0x28 bytes each).
struct KPad {
    /* 0x00 */ u8 unk0[0x10];
    /* 0x10 */ u32 mPressed;
    /* 0x14 */ u32 mRepeat; // pressed, with key repeat
    /* 0x18 */ u8 unk18[0x10];
};
#define KPADS ((KPad*)lbl_8030A138)

// Whether the editor's pad has the button at bit (from the top) repeating.
static inline u8 KPadRepeat(int shift) {
    return fn_80022DE0(lbl_804D58B4) ? (((KPad*)&lbl_8030A138[lbl_804D58B4[0] * 0x28])->mRepeat >> shift) & 1 : 0;
}

// Whether the editor's pad's button at the given bit was just pressed.
static inline u8 KPadPressed(int shift) {
    return fn_80022DE0(lbl_804D58B4) ? (((KPad*)&lbl_8030A138[lbl_804D58B4[0] * 0x28])->mPressed >> shift) & 1 : 0;
}

// Whether the cursor is on the given cell.
static inline u8 KAt(int col, int row) {
    u8 at = 0;
    if (gKtieCol == col && gKtieRow == row) {
        at = 1;
    }
    return at;
}

// The input while entering text: A picks (the word list's word, the
// selected reel's character, or opens the reel), the corner cells switch
// mode or close, and the other buttons delete, change the character's
// form, switch mode or close; otherwise the D-pad moves the cursor.
#pragma push
#pragma opt_common_subs off
void fn_8001CCF4(void* ctx) {
    if (KPadPressed(8)) {
        fn_8001C1D4();
        if (((KtieEditor*)ctx)->IsReady()) {
            fn_800202E0();
            return;
        }
        if (KAt(3, 3)) {
            fn_80029D18(0x10);
            fn_8001CC48(ctx);
            return;
        }
        if (KAt(0, 3)) {
            fn_80029D18(0x10);
            fn_8001DF18(ctx, gKtieModeConfig[1]);
            return;
        }
        if (KAt(1, 3)) {
            fn_80029D18(0x10);
            fn_8001DF18(ctx, gKtieModeConfig[2]);
            return;
        }
        if (gKtieCol == 4) {
            if (lbl_804D7644 == 0) {
                if (lbl_804D7636 < lbl_804D7630) {
                    if (lbl_804D7661 == 0) {
                        fn_8001DB24(ctx, lbl_804D7650[gKtieRow], 1);
                        gKtieCol = lbl_804D945C;
                        gKtieRow = lbl_804D945D;
                        fn_8001FF90(ctx);
                    } else {
                        fn_8001DB24(ctx, lbl_804D7650[gKtieRow], 1);
                    }
                    lbl_804D7644 = 3;
                    return;
                }
                fn_800202E0();
            }
        } else {
            lbl_804D7634 = 0;
            lbl_804D7635 = 0;
            switch (fn_8001E634((KtieEditor*)ctx)) {
            case 0:
                break;
            case 1:
                if (lbl_804D7644 == 0) {
                    if (lbl_804D7636 < lbl_804D7630) {
                        fn_8001D998(ctx);
                        lbl_804D7644 = 3;
                        return;
                    }
                    fn_800202E0();
                }
                break;
            default:
                if (lbl_804D7636 < lbl_804D7630) {
                    fn_8001E61C();
                    return;
                }
                fn_800202E0();
                break;
            }
        }
    } else if (KPadPressed(5)) {
        fn_8001C1D4();
        if (lbl_804D7644 == 0) {
            if (lbl_804D7636 < lbl_804D7630) {
                lbl_804D7644 = 3;
                return;
            }
            fn_800202E0();
        }
    } else if (KPadPressed(9)) {
        fn_8001C1D4();
        if (lbl_804D7644 == 0) {
            if (lbl_804D7636 == 0 && lbl_804D58B0) {
                fn_80029D18(3);
                fn_8001CC48(ctx);
                return;
            }
            fn_8001DCD0(ctx);
            lbl_804D7644 = 3;
        }
    } else if (KPadRepeat(9)) {
        fn_8001C1D4();
        fn_8001DCD0(ctx);
        lbl_804D7644 = 3;
    } else if (KPadPressed(10)) {
        fn_8001C1D4();
        if (lbl_804D7644 == 0) {
            if (lbl_804D7636 == 0 || fn_8001C40C(lbl_80304B4C[lbl_804D7636 - 1]) < 2) {
                fn_800202E0();
            } else {
                fn_8001DE58(ctx);
                fn_80029D18(0x10);
            }
            lbl_804D7644 = 3;
        }
    } else if (KPadPressed(6)) {
        fn_8001C1D4();
        fn_8001DF18(ctx, gKtieModeConfig[0]);
        fn_80029D18(0x10);
    } else if (KPadPressed(12)) {
        fn_80029D18(0x10);
        fn_8001C1D4();
        fn_8001CC48(ctx);
    } else {
        fn_8001D22C(ctx);
    }
}
#pragma pop
bool KtieEditor::IsReady() {
    return 0;
}
#if 0 // hand-written above
s32 IsReady__10KtieEditorFv(KEd *this) {
    return 0;
}
#endif
// Moves the cursor on the reel grid with the D-pad (column 4, the word list,
// only while it has words); the word list is refreshed on entering it or
// moving in it.
#pragma push
#pragma optimization_level 1
void fn_8001D22C(void* ctx) {
    int row0 = gKtieRow;
    int col0 = gKtieCol;
    int row = row0;
    int col = col0;
    int lim = (lbl_804D7660 > 0) + 3;
    if (KPadRepeat(25)) {
        fn_8001C1D4();
        col++;
        if (col > lim) {
            col = lim;
        }
        if (col == 4 && col0 != 4) {
            row = 0;
        }
    } else if (KPadRepeat(24)) {
        fn_8001C1D4();
        if (--col < 0) {
            col = 0;
        }
    }
    lim = 3;
    if (col == 4) {
        lim = lbl_804D7660 - 1;
    }
    if (KPadRepeat(26)) {
        fn_8001C1D4();
        row++;
        if (row > lim) {
            row = lim;
        }
    } else if (KPadRepeat(27)) {
        fn_8001C1D4();
        if (--row < 0) {
            row = 0;
        }
    }
    gKtieCol = col;
    gKtieRow = row;
    if ((s8)col != col0 || (s8)row != row0) {
        lbl_804D7644 = 3;
        fn_80029D18(4);
    }
    if (((col == 4 && (col0 != 4 || row != row0)) || (col != 4 && col0 == 4)) && lbl_804D58B3) {
        fn_8001E550(ctx);
    }
}
#pragma pop
// The input while a reel is open: A picks the character, the other buttons
// close the reel, delete or change the character's form, and the D-pad picks
// the character (up/down, wrapping) and its alternative (left/right).
void fn_8001D470(void* ctx) {
    s8 index0 = lbl_804D7634;
    s8 alt0 = lbl_804D7635;
    if (KPadPressed(8) && lbl_804D7644 == 0) {
        fn_8001C1D4();
        fn_8001D998(ctx);
        lbl_804D7644 = 3;
    }
    if (KPadPressed(12)) {
        fn_8001C1D4();
        fn_80029D18(0x10);
        fn_8001CC48(ctx);
    } else if (KPadPressed(9)) {
        fn_8001C1D4();
        lbl_804D7644 = 3;
        fn_8001E628(ctx);
        fn_80021F5C(lbl_804D58B4);
        fn_80029D18(3);
    } else if (KPadPressed(5)) {
        fn_8001C1D4();
        if (lbl_804D7644 == 0) {
            fn_8001DCA4(ctx);
            lbl_804D7644 = 3;
        }
    } else if (KPadPressed(10)) {
        fn_8001C1D4();
        if (lbl_804D7644 == 0) {
            fn_8001D998(ctx);
            fn_8001DE58(ctx);
            lbl_804D7644 = 3;
        }
    } else if (KPadPressed(6)) {
        fn_8001C1D4();
        fn_8001E0C0(ctx);
        fn_80029D18(0x10);
    } else if (KPadRepeat(26)) {
        fn_8001C1D4();
        int n = fn_8001E634((KtieEditor*)ctx);
        if (++lbl_804D7634 >= n) {
            lbl_804D7634 = 0;
        }
    } else if (KPadRepeat(27)) {
        fn_8001C1D4();
        if (--lbl_804D7634 < 0) {
            lbl_804D7634 = fn_8001E634((KtieEditor*)ctx) - 1;
        }
    } else if (KPadRepeat(24)) {
        lbl_804D7635--;
    } else if (KPadRepeat(25)) {
        lbl_804D7635++;
    }
    if (lbl_804D7635 != alt0) {
        fn_8001C1D4();
        if (((KtieEditor*)ctx)->GetReelWidth() == 1) {
            if (lbl_804D7635 < 0) {
                lbl_804D7635 = fn_8001C40C(((KtieEditor*)ctx)->GetChar(gKtieCol, gKtieRow, lbl_804D7634)) - 1;
            } else if (lbl_804D7635 >= fn_8001C40C(((KtieEditor*)ctx)->GetChar(gKtieCol, gKtieRow, lbl_804D7634))) {
                lbl_804D7635 = 0;
            }
        } else {
            lbl_804D7635 = alt0;
        }
        if (lbl_804D7635 != alt0) {
            lbl_804D7644 = 3;
            fn_80029D18(4);
        }
    }
    if (lbl_804D7634 != index0) {
        if (lbl_804D7635 >= fn_8001C40C(((KtieEditor*)ctx)->GetChar(gKtieCol, gKtieRow, lbl_804D7634))) {
            lbl_804D7635 = fn_8001C40C(((KtieEditor*)ctx)->GetChar(gKtieCol, gKtieRow, lbl_804D7634)) - 1;
        }
        lbl_804D7644 = 3;
        fn_80029D18(4);
    }
}
void fn_8001D998(void* ctx) {
    KtieEditor* ed = (KtieEditor*)ctx;
    if (ed->GetReelWidth() == 1) {
        u16 c = ed->GetChar(gKtieCol, gKtieRow, lbl_804D7634);
        fn_8001C2DC(&c, lbl_804D7635);
        fn_8001DB24(ctx, c, 1);
    } else {
        fn_8001DBC8(ctx, (u8*)ed->GetString(gKtieCol, gKtieRow, lbl_804D7634), 1);
    }
    fn_8001E628(ctx);
    gKtieCol = lbl_804D945C;
    gKtieRow = lbl_804D945D;
    fn_8001FF90(ctx);
}
const char* KtieEditor::GetString(s8 col, s8 row, s8 index) {
    return 0;
}
#if 0 // hand-written above
s32 GetString__10KtieEditorFScScSc(KEd *this, s8 arg0, s8 arg1, s8 arg2) {
    return 0;
}
#endif
u8 fn_8001DA78(void* ctx, u16 c) {
    if ((u32)c == 0x814A || (u32)c == 0x814B || (u32)c == 0x81A0) {
        if (lbl_804D7636 <= 0) {
            while (true) {
            }
        }
        u16* buf = lbl_80304B4C - 1;
        buf[lbl_804D7636] = fn_8001C37C(buf[lbl_804D7636], c);
    } else {
        if (lbl_804D7636 >= lbl_804D7630) {
            return 0;
        }
        lbl_80304B4C[lbl_804D7636] = c;
        lbl_804D7636++;
    }
    return 1;
}
void fn_8001DB24(void* ctx, u16 c, u8 flag) {
    if (lbl_804D7636 == 0 && c == 0x8140) {
        if (flag) {
            fn_800202E0();
        }
    } else if (fn_8001DA78(ctx, c)) {
        if (flag) {
            fn_80029D18(0x10);
        }
        fn_8001FDFC(ctx, c);
        if (lbl_804D58B3) {
            fn_8001E4C0(ctx);
        }
    }
}
void fn_8001DBC8(void* ctx, u8* s, u8 flag) {
    u16 buf[0x100];
    if (s == 0) {
        while (true) {
        }
    }
    if (strlen(s) > 0x200) {
        while (true) {
        }
    }
    int n = strlen(s) / 2;
    int i;
    for (i = 0; i < n; i++) {
        u16 c = ((u16*)s)[i];
        if (!fn_8001DA78(ctx, c)) {
            break;
        }
        buf[i] = c;
    }
    buf[i] = 0;
    if (flag) {
        fn_80029D18(0x10);
    }
    fn_8001FE3C((int)ctx, buf);
    if (lbl_804D58B3) {
        fn_8001E4C0(ctx);
    }
}
void fn_8001DCA4(void* ctx) {
    fn_8001DB24(ctx, 0x8140, 1);
}
void fn_8001DCD0(void* ctx) {
    if (lbl_804D7636 > 0) {
        lbl_80304B4C[--lbl_804D7636] = 0;
        fn_8001FDFC(ctx, 0xFFFF);
        if (lbl_804D58B3) {
            fn_8001E4C0(ctx);
        }
        fn_80029D18(3);
    }
}
void fn_8001DD4C(void* ctx) {
    u16 spaces[0x100];
    int n = 0;
    while (lbl_804D7636 > 0) {
        if (fn_8001DEEC(ctx) != 0x8140) {
            break;
        }
        spaces[n++] = 0xFFFF;
        lbl_804D7636--;
        lbl_80304B4C[lbl_804D7636] = 0;
    }
    spaces[n] = 0;
    if (n > 0) {
        fn_8001FE3C((int)ctx, spaces);
    }
}
void fn_8001DE04(void* ctx) {
    if (gKtieCol == 4) {
        if (lbl_804D7660 == 0) {
            gKtieCol = lbl_804D945C;
            gKtieRow = lbl_804D945D;
            fn_8001FF90(ctx);
        } else {
            gKtieRow = 0;
        }
    }
}
void fn_8001DE58(void* ctx) {
    if (fn_8001C40C(fn_8001DEEC(ctx)) > 1) {
        fn_8001C2A8(&lbl_80304B4C[lbl_804D7636 - 1]);
        u16 m = fn_8001C478(lbl_80304B4C[lbl_804D7636 - 1]);
        fn_8001FDFC(ctx, m);
        if (lbl_804D58B3) {
            fn_8001E4C0(ctx);
        }
    }
}
u16 fn_8001DEEC(void* ctx) {
    if (lbl_804D7636 > 0) {
        return lbl_80304B4C[lbl_804D7636 - 1];
    }
    return 0;
}
#pragma push
#pragma optimize_for_size off
void fn_8001DF18(void* ctx, int mode) {
    if (mode == -1 || mode == 4 || mode == lbl_804D58A0) {
        return;
    }
    lbl_804D58A0 = mode;
    if (mode == 1 || mode == 2) {
        gKtieDefaultMode = mode;
    }
    s32 (*change)(u16*) = lbl_804D7618;
    s32 (*done)(s32) = lbl_804D761C;
    s16 a = lbl_804D7646;
    s16 b = lbl_804D7648;
    u8 keep = lbl_804D764A != 0;
    void (*cancel)() = (void (*)())lbl_804D7620;
    fn_8001C794();
    lbl_804D7618 = change;
    lbl_804D761C = done;
    fn_8001C1C0(a, keep, cancel);
    if (keep) {
        lbl_804D7648 = b;
    }
    fn_8001DFDC(ctx);
}
#pragma pop
void fn_8001DFDC(void* ctx) {
    KtieEditor* ed = (KtieEditor*)ctx;
    if (lbl_804D7638) {
        if (fn_8001E634(ed) <= 1) {
            fn_8001E628(ctx);
        } else {
            if (lbl_804D7634 >= fn_8001E634(ed)) {
                lbl_804D7634 = fn_8001E634(ed) - 1;
            }
            int n = fn_8001C40C(ed->GetChar(gKtieCol, gKtieRow, lbl_804D7634));
            if (ed->GetReelWidth() == 1) {
                if (lbl_804D7635 >= n) {
                    lbl_804D7635 = n - 1;
                }
            } else {
                lbl_804D7635 = 0;
            }
        }
    }
}
void fn_8001E0C0(void* ctx) {
    fn_8001DF18(ctx, gKtieModeConfig[0]);
}
void fn_8001E0EC(void) {
    for (int i = 0; i < 4; i++) {
        lbl_804D7650[i] = 0;
    }
    lbl_804D7660 = 0;
}
void fn_8001E118(void) {
    for (int i = 0; i < 4; i++) {
        lbl_804D7658[i] = 0;
    }
    lbl_804D7661 = 0;
}
void fn_8001E144(void) {
    for (int i = 0; i < 0x96; i++) {
        lbl_80309B70[i * 2] = 0;
        lbl_80309B70[i * 2 + 1] = 0;
    }
}
u16* fn_8001E178(void* ctx) {
    if (lbl_804D7636 == 0) {
        return 0;
    }
    u8 any = 0;
    int i = lbl_804D7636;
    for (int k = 0; k < 5; k++) {
        i--;
        u16 c = lbl_80304B4C[i];
        if (IsSentenceEnd(c)) {
            if (!any) {
                return 0;
            }
            i++;
            break;
        }
        any = 1;
        if (i == 0) {
            break;
        }
    }
    return &lbl_80304B4C[i];
}
// Scores the next characters: for each word of the dictionary that ends
// like the text typed so far, the character after the match gets the weight
// of the match's length (and a bonus when the whole text matches the word's
// start). With no text, each word's first character gets a fixed score.
#pragma push
#pragma opt_common_subs off
void fn_8001E218(void* ctx, u16* text) {
    fn_8001E144();
    int len = 0;
    u16* last = 0;
    if (text != 0) {
        u32 n = strlen((u8*)text);
        len = n >> 1;
        last = (u16*)((u8*)text + (n & ~1) - 2);
    }
    u16* p = lbl_80304D50;
    while (true) {
        p = fn_8001C9F4(p, lbl_80309DC8);
        if (p == 0) {
            break;
        }
        u32 wlen = (u32)strlen(lbl_80309DC8) >> 1;
        if (last == 0) {
            fn_8001CA6C(*(u16*)lbl_80309DC8, 50);
            continue;
        }
        for (int i = 0, io = 0; i < (int)(wlen - 1); i++, io += 2) {
            u16* w = (u16*)(lbl_80309DC8 + io);
            if (*last == *w) {
                u16* word = (u16*)lbl_80309DC8;
                u16 next = w[1];
                int matched = 0;
                for (int j = 0, jo = 0; j < 5; j++, jo += 2) {
                    if (i - j < 0 || *(u16*)((u8*)last - jo) != word[i - j]) {
                        break;
                    }
                    matched++;
                    if (i == j && len == i + 1) {
                        fn_8001CA6C(next, 50);
                    }
                }
                if (matched > 5) {
                    while (true) {
                    }
                }
                fn_8001CA6C(next, lbl_800F8310[matched]);
            }
        }
    }
}
#pragma pop
int fn_8001E3A0(void* ctx, u16* out) {
    u16 counts[4];
    u16 chars[4];
    for (int i = 0; i < 4; i++) {
        chars[i] = 0;
        counts[i] = 0;
    }
    for (int i = 0; i < 0x96; i++) {
        KScore* e = &((KScore*)lbl_80309B70)[i];
        u16 n = e->score;
        for (int j = 0; j < 4; j++) {
            if (n > counts[j]) {
                for (int k = 3; k > j; k--) {
                    counts[k] = counts[k - 1];
                    chars[k] = chars[k - 1];
                }
                counts[j] = n;
                chars[j] = e->c;
                break;
            }
        }
    }
    int found = 0;
    for (int j = 0; j < 4; j++) {
        *out++ = chars[j];
        if (chars[j] != 0) {
            found++;
        }
    }
    return found;
}
void fn_8001E4C0(void* ctx) {
    fn_8001E4FC(ctx);
    fn_8001DE04(ctx);
    fn_8001E550(ctx);
}
void fn_8001E4FC(void* ctx) {
    fn_8001E0EC();
    u16* s = fn_8001E178(ctx);
    fn_8001E218(ctx, s);
    lbl_804D7660 = fn_8001E3A0(ctx, lbl_804D7650);
}
#pragma push
#pragma opt_common_subs off
void fn_8001E550(void* ctx) {
    u16 buf[0x100];
    fn_8001E118();
    if (lbl_804D7660) {
        u16* word = fn_8001E178(ctx);
        u32 n = 0;
        if (word) {
            n = strlen((u8*)word) / 2;
            strcpy((u8*)buf, (u8*)word);
        }
        buf[n + 1] = 0;
        u16 c = lbl_804D7650[gKtieCol == 4 ? gKtieRow : 0];
        if (c) {
            buf[n] = c;
            fn_8001E218(ctx, buf);
            lbl_804D7661 = fn_8001E3A0(ctx, lbl_804D7658);
        }
    }
}
#pragma pop
void fn_8001E61C(void) {
    lbl_804D7638 = 1;
}
void fn_8001E628(void* ctx) {
    lbl_804D7638 = 0;
}
int fn_8001E634(KtieEditor* ed) {
    if (ed->IsReady()) {
        return 0;
    }
    return ed->GetReelLength();
}
u16 KtieEditor::ComposeChar(s8 col, s8 row, s8 index) {
    u16 c = GetChar(col, row, index);
    if ((u32)c == 0x814A || (u32)c == 0x814B || (u32)c == 0x81A0) {
        if (lbl_804D7636 > 0) {
            return fn_8001C37C(lbl_80304B4C[lbl_804D7636 - 1], c);
        }
        while (true) {
        }
    }
    return c;
}
#if 0 // hand-written above
void ComposeChar__10KtieEditorFScScSc(KEd *this, s8 arg0, s8 arg1, s8 arg2) {
    u16 temp_r3;

    temp_r3 = this->vtable0->unkC();
    if ((temp_r3 == -0x7EB6U) || (temp_r3 == -0x7EB5U) || (temp_r3 == -0x7E60U)) {
        if ((s16) lbl_804D7636 > 0) {
            fn_8001C37C((lbl_80304B4C + (lbl_804D7636 * 2))->unk-2);
            return;
        }
loop_5:
        goto loop_5;
    }
}
#endif
void fn_8001E708(void* ctx) {
    fn_8002FF78();
    fn_8002F108();
    fn_8002FBA4(4, Color(0xFF, 0xFF, 0xFF, 0xFF));
    lbl_804D7CDC = 0x180;
    lbl_804D7CE6 = 2;
    fn_8001E83C(ctx);
    if (!lbl_804D7638) {
        fn_8001F6AC(ctx);
    }
    if (!lbl_804D7638) {
        fn_8001EDC8(ctx);
    }
    fn_8001EB9C(ctx);
    if (!lbl_804D7638) {
        fn_8001FB54(ctx);
    }
    fn_8002F108();
    fn_8002FBA4(4, Color(0xFF, 0xFF, 0xFF, 0xFF));
    if (lbl_804D7638) {
        if (((KtieEditor*)ctx)->GetReelWidth() == 1) {
            fn_8001F158(ctx);
            fn_8001F8D0(ctx);
        } else {
            fn_8001F310(ctx);
            fn_8001FA4C(ctx);
        }
    }
}
// Draws the editor's frame: the face, sides and corner boxes in the current
// mode's colours, then the top and bottom strips.
void fn_8001E83C(void* ctx) {
    u32 face[4];
    u32 side[4];
    u32 corner[4];
    Color c0(0xFF, 0xFF, 0xFF, 0xFF);
    face[0] = *(u32*)&c0;
    Color c1(0xFF, 0xD7, 0xFF, 0xFF);
    face[1] = *(u32*)&c1;
    Color c2(0xF0, 0xFF, 0xBE, 0xFF);
    face[2] = *(u32*)&c2;
    Color c3(0xFF, 0xFF, 0xFF, 0xFF);
    face[3] = *(u32*)&c3;
    Color c4(0xFF, 0xE9, 0xF1, 0xFF);
    side[0] = *(u32*)&c4;
    Color c5(0xFF, 0xF1, 0xFF, 0xFF);
    side[1] = *(u32*)&c5;
    Color c6(0xFA, 0xFF, 0xE8, 0xFF);
    side[2] = *(u32*)&c6;
    Color c7(0xFF, 0xE9, 0xF1, 0xFF);
    side[3] = *(u32*)&c7;
    Color c8(0xFF, 0xE9, 0x9E, 0xFF);
    corner[0] = *(u32*)&c8;
    Color c9(0xFF, 0xE9, 0x9E, 0xFF);
    corner[1] = *(u32*)&c9;
    Color c10(0xFF, 0xE9, 0x9E, 0xFF);
    corner[2] = *(u32*)&c10;
    Color c11(0xFF, 0xE9, 0x9E, 0xFF);
    corner[3] = *(u32*)&c11;
    fn_8002F36C();
    fn_8002F5A4(lbl_804D58A8 + 0xA, lbl_804D58AA + 0xA, 0, 0x62, 0x62, (const KGXColor*)&face[lbl_804D58A0]);
    fn_8002F5A4(lbl_804D58A8 + 0xA, lbl_804D58AA + 0x22, 0, 0x62, 0x18, (const KGXColor*)&side[lbl_804D58A0]);
    fn_8002F5A4(lbl_804D58A8 + 0x3A, lbl_804D58AA + 0xA, 0, 0x18, 0x62, (const KGXColor*)&side[lbl_804D58A0]);
    fn_8002F5A4(lbl_804D58A8 + 0x3A, lbl_804D58AA + 0x22, 0, 0x18, 0x18, (const KGXColor*)&corner[lbl_804D58A0]);
    fn_8002F108();
    fn_8002FBA4(4, sTextColor);
    fn_8002FC08(2);
    KTexRect uv = *(const KTexRect*)&lbl_800E2888;
    fn_8002FC3C(&uv, lbl_804D58A8, lbl_804D58AA, lbl_804D58A8 + 0x78, lbl_804D58AA + 0x40, 0);
    uv.u0 = 0.46875f;
    uv.u1 = 0.9375f;
    uv.v1 = 0.21875f;
    fn_8002FC3C(&uv, lbl_804D58A8, lbl_804D58AA + 0x3E, lbl_804D58A8 + 0x78, lbl_804D58AA + 0x76, 0);
    fn_8002FC38();
    fn_8002FBA4(4, Color(0xFF, 0xFF, 0xFF, 0xFF));
}
// Draws the mode panel: its face for the current layout, the lower right
// part, and the marks of the two configured modes.
#pragma push
#pragma peephole off
void fn_8001EB9C(void* ctx) {
    KUVTable t = lbl_800E2898;
    KTexRect face;
    KTexRect lower;
    int y = lbl_804D58AA + 0xB;
    int x = lbl_804D58A8 + 0xB;
    KTexRect mark;
    fn_8002FC08(2);
    face.u0 = t.e[lbl_804D58A0].u;
    face.v0 = t.e[lbl_804D58A0].v;
    face.u1 = 0.375f + face.u0;
    face.v1 = 0.28125f + face.v0;
    fn_8002FC3C(&face, x, y, x + 0x60, y + 0x48, 0);
    lower.u0 = 0.1875f + face.u0;
    lower.v0 = 0.28125f + face.v0;
    lower.u1 = 0.1875f + lower.u0;
    lower.v1 = 0.09375f + lower.v0;
    fn_8002FC3C(&lower, x + 0x30, y + 0x48, x + 0x60, y + 0x60, 0);
    fn_8002FC38();
    if (gKtieModeConfig[1] != -1) {
        mark.u0 = t.e[gKtieModeConfig[1]].u;
        mark.v0 = 0.28125f + t.e[gKtieModeConfig[1]].v;
        mark.u1 = 0.09375f + mark.u0;
        mark.v1 = 0.09375f + mark.v0;
        fn_8002FC08(1);
        fn_8002FC3C(&mark, x, y + 0x48, x + 0x18, y + 0x60, 0);
        fn_8002FC38();
    }
    if (gKtieModeConfig[2] != -1) {
        mark.u0 = t.e[gKtieModeConfig[2]].u;
        mark.v0 = 0.28125f + t.e[gKtieModeConfig[2]].v;
        mark.u1 = 0.09375f + mark.u0;
        mark.v1 = 0.09375f + mark.v0;
        fn_8002FC08(1);
        fn_8002FC3C(&mark, x + 0x18, y + 0x48, x + 0x30, y + 0x60, 0);
        fn_8002FC38();
    }
}
#pragma pop
void fn_8001EDC8(void* ctx) {
    KTexRect uv = {0.75f, 0.8125f, 0.875f, 0.9375f};
    s16 x;
    s16 y;
    fn_8001EEE4(ctx, &x, &y);
    x += fn_8001EEBC(ctx) + lbl_804D58A8;
    y += fn_8001EED0(ctx) + lbl_804D58AA;
    fn_8002F108();
    fn_8002FBA4(4, Color(0xFF, 0xFF, 0xFF, 0xFF));
    fn_8002FC08(1);
    fn_8002FC3C(&uv, x, y, x + 0x20, y + 0x20, 0);
    fn_8002FC38();
}
s16 fn_8001EEBC(void* ctx) {
    return lbl_804D7640 * lbl_804D763E;
}
s16 fn_8001EED0(void* ctx) {
    return lbl_804D7642 * lbl_804D763E;
}
void fn_8001EEE4(void* ctx, s16* x, s16* y) {
    u8 corner = 0;
    if (gKtieCol == 3 && gKtieRow == 3) {
        corner = 1;
    }
    if (corner) {
        *x = 0x51;
        *y = 0x50;
        return;
    }
    corner = 0;
    if (gKtieCol == 0 && gKtieRow == 3) {
        corner = 1;
    }
    if (corner) {
        *x = 5;
        *y = 0x50;
        return;
    }
    if (gKtieCol == 4) {
        *x = gKtieCol * 0x18 + 0xF;
    } else {
        *x = gKtieCol * 0x18 + 7;
    }
    *y = gKtieRow * 0x18 + 7;
}
void fn_8001EF98(void* ctx, s16* x, s16* y) {
    fn_8001FC88(ctx, x, y);
    *y -= lbl_804D58AA - lbl_804D7634 * 0x18;
    *x -= lbl_804D58A8 - lbl_804D7635 * 0x18;
}
void fn_8001F010(void* ctx, s16* x, s16* y) {
    if (lbl_804D7638) {
        fn_8001EF98(ctx, x, y);
    } else {
        fn_8001EEE4(ctx, x, y);
    }
}
// Draws the cursor mark over the selected reel.
void fn_8001F044(void* ctx) {
    KTexRect uv = {0.75f, 0.8125f, 0.875f, 0.9375f};
    s16 x;
    s16 y;
    fn_8001FC88(ctx, &x, &y);
    y += lbl_804D7634 * 0x18;
    x += lbl_804D7635 * 0x18;
    x += fn_8001EEBC(ctx);
    y += fn_8001EED0(ctx);
    fn_8002F108();
    fn_8002FBA4(4, Color(0xFF, 0xFF, 0xFF, 0xFF));
    fn_8002FC08(1);
    fn_8002FC3C(&uv, x, y, x + 0x20, y + 0x20, 0);
    fn_8002FC38();
}
// Draws the selected reel's cells (the first one highlighted), then the
// cells of the selected character's alternatives, then the cursor.
void fn_8001F158(void* ctx) {
    int n = fn_8001E634((KtieEditor*)ctx);
    fn_8002F108();
    fn_8002FBA4(4, sTextColor);
    KTexRect uv = lbl_800E28D8;
    s16 x;
    s16 y;
    fn_8001FC88(ctx, &x, &y);
    fn_8002FC08(n);
    for (int i = 0, dy = 0; i < n; i++, dy += 0x18) {
        int top = y + dy;
        if (i == 0) {
            uv.v0 = 0.25f;
            uv.v1 = 0.375f;
        } else {
            uv.v0 = 0.375f;
            uv.v1 = 0.5f;
        }
        fn_8002FC3C(&uv, x, top, x + 0x20, top + 0x20, 0);
    }
    fn_8002FC38();
    n = fn_8001C40C(((KtieEditor*)ctx)->GetChar(gKtieCol, gKtieRow, lbl_804D7634));
    if (n > 1) {
        uv.v0 = 0.25f;
        uv.v1 = 0.375f;
        fn_8002FC08(n - 1);
        int top = y + lbl_804D7634 * 0x18;
        int bottom = top + 0x20;
        for (int i = 1, dx = 0x18; i < n; i++, dx += 0x18) {
            s16 left = x + dx;
            fn_8002FC3C(&uv, left, top, left + 0x20, bottom, 0);
        }
        fn_8002FC38();
    }
    fn_8001F044(ctx);
}
// Draws the word list's rows: each a left cap, a middle stretched to the
// reel width and a right cap (the first row highlighted), then the words.
void fn_8001F310(void* ctx) {
    const KTexRect* rects = (const KTexRect*)((u8*)&lbl_800E2888 + 0x60);
    int n = fn_8001E634((KtieEditor*)ctx);
    int width = fn_8002D8B0(((KtieEditor*)ctx)->GetReelWidth());
    KTexRect left = rects[0];
    KTexRect mid = rects[1];
    KTexRect right = rects[2];
    fn_8002F108();
    fn_8002FBA4(4, sTextColor);
    fn_8002FC08(n * 3);
    s16 x;
    s16 y;
    fn_8001FD24(ctx, &x, &y);
    for (int i = 0; i < n; i++) {
        fn_8002FC3C(&left, x, y, x + 0xF, y + 0x20, 0);
        fn_8002FC3C(&mid, x + 0xF, y, width - 7 + x, y + 0x20, 0);
        fn_8002FC3C(&right, width + x - 7, y, width + x + 8, y + 0x20, 0);
        if (i == 0) {
            left.v0 = mid.v0 = right.v0 = 0.375f;
            left.v1 = mid.v1 = right.v1 = 0.5f;
        }
        y += 0x18;
    }
    fn_8002FC38();
    fn_8001F4D4(ctx);
}
// Draws the frame over the selected word (left cap, middle, right cap).
void fn_8001F4D4(void* ctx) {
    const KTexRect* rects = (const KTexRect*)((u8*)&lbl_800E2888 + 0x90);
    KTexRect left = rects[0];
    KTexRect mid = rects[1];
    KTexRect right = rects[2];
    int width = fn_8002D8B0(((KtieEditor*)ctx)->GetReelWidth());
    s16 x;
    s16 y;
    fn_8001FD24(ctx, &x, &y);
    y += lbl_804D7634 * 0x18;
    x += lbl_804D7635 * 0x18;
    x += fn_8001EEBC(ctx);
    y += fn_8001EED0(ctx);
    fn_8002F108();
    fn_8002FBA4(4, Color(0xFF, 0xFF, 0xFF, 0xFF));
    fn_8002FC08(3);
    fn_8002FC3C(&left, x, y, x + 0xF, y + 0x20, 0);
    fn_8002FC3C(&mid, x + 0xF, y, width - 7 + x, y + 0x20, 0);
    fn_8002FC3C(&right, width + x - 7, y, width + x + 8, y + 0x20, 0);
    fn_8002FC38();
}
// Draws the backgrounds of the history column (beside the selected row while
// it has the cursor) and of the frequency column, one cell per word.
void fn_8001F6AC(void* ctx) {
    fn_8002F108();
    fn_8002FBA4(4, sTextColor);
    s16 x = lbl_804D58A8;
    s16 y = lbl_804D58AA;
    if (gKtieCol == 4) {
        y += gKtieRow * 0x18;
    }
    int right = x + 0xAF;
    int left0 = x + 0x87;
    int left1 = x + 0x8F;
    int i = 0;
    int k = 0;
    KTexRect uv = lbl_800E2948;
    do {
        if (lbl_804D7658[k] == 0) {
            break;
        }
        fn_8002FC08(1);
        if (i == 0) {
            fn_8002FC3C(&uv, left0, y + 3, right, y + 0x2B, 0);
            y += 0x1B;
            uv.u1 = 0.875f;
            uv.v0 = 0.6875f;
            uv.v1 = 0.8125f;
        } else {
            fn_8002FC3C(&uv, left1, y + 3, right, y + 0x23, 0);
            y += 0x18;
        }
        fn_8002FC38();
        i++;
        k++;
    } while (i < 4);
    int left2 = x + 0x70;
    int right2 = x + 0x90;
    i = 0;
    k = 0;
    uv.u0 = 0.75f;
    s16 y2 = lbl_804D58AA;
    uv.v0 = 0.25f;
    uv.u1 = 0.875f;
    uv.v1 = 0.40625f;
    do {
        if (lbl_804D7650[k] == 0) {
            break;
        }
        fn_8002FC08(1);
        if (i == 0) {
            fn_8002FC3C(&uv, left2, y2 + 3, right2, y2 + 0x2B, 0);
            y2 += 0x1B;
            uv.v0 = 0.40625f;
            uv.v1 = 0.53125f;
        } else {
            fn_8002FC3C(&uv, left2, y2 + 3, right2, y2 + 0x23, 0);
            y2 += 0x18;
        }
        fn_8002FC38();
        i++;
        k++;
    } while (i < 4);
}
// Draws the selected reel's characters, then the selected character's
// alternatives to its right.
void fn_8001F8D0(void* ctx) {
    int n = fn_8001E634((KtieEditor*)ctx);
    fn_8002FFD4();
    fn_8002E0D4(1);
    KGXColor black = (const KGXColor&)Color(0, 0, 0, 0xFF);
    GXSetChanMatColor(4, black);
    s16 x;
    s16 y;
    u16 c;
    fn_8001FC88(ctx, &x, &y);
    x += 4;
    y += 4;
    for (int i = 0, dy = 0; i < n; i++, dy += 0x18) {
        fn_8002D59C(x, y + dy, 0, ((KtieEditor*)ctx)->GetChar(gKtieCol, gKtieRow, i));
    }
    n = fn_8001C40C(c = ((KtieEditor*)ctx)->GetChar(gKtieCol, gKtieRow, lbl_804D7634));
    if (n > 1) {
        for (int i = 1, dx = 0x18; i < n; i++, dx += 0x18) {
            fn_8001C2A8(&c);
            fn_8002D59C(x + dx, y + lbl_804D7634 * 0x18, 0, c);
        }
    }
}
// Draws the selected reel's words.
void fn_8001FA4C(void* ctx) {
    int n = fn_8001E634((KtieEditor*)ctx);
    ((KtieEditor*)ctx)->GetReelWidth();
    fn_8002FFD4();
    fn_8002E0D4(1);
    KGXColor black = (const KGXColor&)Color(0, 0, 0, 0xFF);
    GXSetChanMatColor(4, black);
    s16 x;
    s16 y;
    fn_8001FD24(ctx, &x, &y);
    x += 4;
    y += 4;
    for (int i = 0; i < n; i++) {
        const char* s = ((KtieEditor*)ctx)->GetString(gKtieCol, gKtieRow, i);
        fn_8002D9D8(x, y, 0, s);
        y += 0x18;
    }
}
// Draws the history and frequency columns' characters.
void fn_8001FB54(void* ctx) {
    fn_8002FFD4();
    fn_8002E0D4(1);
    KGXColor black = (const KGXColor&)Color(0, 0, 0, 0xFF);
    GXSetChanMatColor(4, black);
    s16 y = lbl_804D58AA + 0xB;
    s16 x = lbl_804D58A8 + 0x92;
    if (gKtieCol == 4) {
        y += gKtieRow * 0x18;
    }
    int i = 0;
    do {
        u16 c = lbl_804D7658[i];
        if (c == 0) {
            break;
        }
        fn_8002D59C(x, y, 0, c);
        i++;
        y += 0x18;
    } while (i < 4);
    i = 0;
    s16 x2 = lbl_804D58A8 + 0x74;
    s16 y2 = lbl_804D58AA + 0xB;
    do {
        u16 c = lbl_804D7650[i];
        if (c == 0) {
            break;
        }
        fn_8002D59C(x2, y2, 0, c);
        i++;
        y2 += 0x18;
    } while (i < 4);
}
void fn_8001FC88(void* ctx, s16* x, s16* y) {
    s16 px = gKtieCol * 0x18 + 7 + lbl_804D58A8;
    s16 py = gKtieRow * 0x18 + 7 + lbl_804D58AA;
    s16 h = (fn_8001E634((KtieEditor*)ctx) - 1) * 0x18 + 0x20;
    if (py + h > 0x1B8) {
        py = 0x1B8 - h;
    }
    *x = px;
    *y = py;
}
void fn_8001FD24(void* ctx, s16* x, s16* y) {
    s16 px = gKtieCol * 0x18 + 7 + lbl_804D58A8;
    s16 py = gKtieRow * 0x18 + 7 + lbl_804D58AA;
    int len = fn_8001E634((KtieEditor*)ctx);
    int width = fn_8002D8B0(((KtieEditor*)ctx)->GetReelWidth());
    s16 w = width + 8;
    s16 h = (len - 1) * 0x18 + 0x20;
    if (px + w > 0x280) {
        px = 0x280 - w;
    }
    if (py + h > 0x1B8) {
        py = 0x1B8 - h;
    }
    *x = px;
    *y = py;
}
void fn_8001FDFC(void* ctx, u16 c) {
    u16 buf[2] = {c, 0};
    if (lbl_804D7618) {
        lbl_804D7618(buf);
    }
}
void fn_8001FE3C(int a, u16* text) {
    if (lbl_804D7618) {
        lbl_804D7618(text);
    }
}
void fn_8001FE70(void) {
    s8 sx = fn_80022DE0(lbl_804D58B4) ? lbl_8030A138[lbl_804D58B4[0] * 0x28 + 4] : 0;
    s16 x = lbl_804D58A8 + (s16)(sx / 16);
    s8 sy = fn_80022DE0(lbl_804D58B4) ? lbl_8030A138[lbl_804D58B4[0] * 0x28 + 5] : 0;
    s16 y = lbl_804D58AA - (s16)(sy / 16);
    if (x < 0x20) {
        x = 0x20;
    } else if (x > 0x1C0) {
        x = 0x1C0;
    }
    if (y < 0x20) {
        y = 0x20;
    } else if (y > 0x140) {
        y = 0x140;
    }
    if (lbl_804D58A8 != x || lbl_804D58AA != y) {
        lbl_804D7639 = 0;
    }
    lbl_804D58A8 = x;
    lbl_804D58AA = y;
}
void fn_8001FF90(void* ctx) {
    fn_8001FFB8(ctx, lbl_804D763A, lbl_804D763C);
}
#pragma push
#pragma opt_propagation off
void fn_8001FFB8(void* ctx, s16 x, s16 y) {
    s16 cx;
    s16 cy;
    lbl_804D763E = 3;
    fn_8001F010(ctx, &cx, &cy);
    lbl_804D7640 = x - cx;
    s16 dy = y - cy;
    lbl_804D7642 = dy;
    if (dy > 0x61 || dy < -0x61) {
        f32 scale = 97.0f / (dy >= 0 ? dy : -dy);
        lbl_804D7640 = lbl_804D7640 * scale;
        lbl_804D7642 = lbl_804D7642 * scale;
    }
    lbl_804D7640 = lbl_804D7640 / 3;
    lbl_804D7642 = lbl_804D7642 / 3;
}
#pragma pop
void fn_800200D4(u8* dst, int size, u16* src) {
    if (dst == 0) {
        while (true) {
        }
    }
    if (src == 0) {
        while (true) {
        }
    }
    if (size <= 0) {
        while (true) {
        }
    }
    u8* p = dst;
    int n = 0;
    u16 c;
    while ((c = *src++) != 0) {
        u16 h = fn_800201F8(c);
        u8 wide = 0;
        if ((h >= 0x81 && h <= 0x9F) || (h >= 0xE0 && h <= 0xEF) || h == 0xFD || h == 0xFE || h >= 0x100) {
            wide = 1;
        }
        if (wide) {
            if (n >= size - 1) {
                while (true) {
                }
            }
            n += 2;
            p[0] = h >> 8;
            p[1] = h;
            p += 2;
        } else {
            if (n >= size) {
                while (true) {
                }
            }
            *p = h;
            n++;
            p++;
        }
    }
    if (n >= size) {
        while (true) {
        }
    }
    dst[n] = 0;
}
struct HalfWidth {
    u16 mFull;
    s8 mHalf;
};
u16 fn_800201F8(u16 c) {
    if (c >= 0x824F && c <= 0x8259) {
        return c - 0x821F;
    }
    if (c >= 0x8260 && c <= 0x827A) {
        return c - 0x821F;
    }
    if (c >= 0x8281 && c <= 0x829B) {
        return c - 0x8220;
    }
    HalfWidth table[35] = {
        {0x8149, '!'}, {0x8168, '"'}, {0x8194, '#'}, {0x8190, '$'}, {0x8193, '%'}, {0x8195, '&'},
        {0x8166, '\''}, {0x8169, '('}, {0x816A, ')'}, {0x8196, '*'}, {0x817B, '+'}, {0x8143, ','},
        {0x817C, '-'}, {0x8144, '.'}, {0x815E, '/'}, {0x8146, ':'}, {0x8147, ';'}, {0x8183, '<'},
        {0x8181, '='}, {0x8184, '>'}, {0x8148, '?'}, {0x8197, '@'}, {0x816D, '['}, {0x818F, '\\'},
        {0x816E, ']'}, {0x814F, '^'}, {0x8151, '_'}, {0x8165, '`'}, {0x8140, ' '}, {0x8162, '|'},
        {0x8160, '~'}, {0x816F, '{'}, {0x8170, '}'}, {0x816D, '['}, {0x816E, ']'},
    };
    for (int i = 0; i < 0x23; i++) {
        if (c == table[i].mFull) {
            return table[i].mHalf;
        }
    }
    return c;
}
void fn_800202E0(void) {
    fn_80029D18(0x12);
}
KColorWord lbl_804D7664 = Color(0xFF, 0xC3, 0xAF, 0xFF);
}

// ---- The unit's data (defined here so the full-source build links: see
// docs/full_source_build.md). Types follow the declarations above; initial
// values are the original's. The matching build still uses the asm's data.
extern "C" {
// .sdata
s32 lbl_804D58A0 = -1;
s16 lbl_804D58A8 = 0x44;
s16 lbl_804D58AA = 0xA4;
s16 lbl_804D58AC = 0x44;
s16 lbl_804D58AE = 0xA4;
s8 lbl_804D58B0 = 1;
s8 lbl_804D58B1 = 1;
s8 lbl_804D58B2 = 1;
s8 lbl_804D58B3 = 1;
u8 lbl_804D58B4[8] = {0, 0, 0, 0, 0, 0, 0, 3};
// .sbss
u8 lbl_804D7610[4];
KHira* lbl_804D7614;
s32 (*lbl_804D7618)(u16*);
s32 (*lbl_804D761C)(s32);
int lbl_804D7620;
s32 lbl_804D7628;
s16 lbl_804D7630;
s8 lbl_804D7634;
s8 lbl_804D7635;
s16 lbl_804D7636;
s8 lbl_804D7638;
s8 lbl_804D7639;
s16 lbl_804D763A;
s16 lbl_804D763C;
s16 lbl_804D763E;
s16 lbl_804D7640;
s16 lbl_804D7642;
s16 lbl_804D7644;
s16 lbl_804D7646;
s16 lbl_804D7648;
s8 lbl_804D764A;
u32 lbl_804D764C;
u16 lbl_804D7650[4];
u16 lbl_804D7658[4];
s8 lbl_804D7660;
s8 lbl_804D7661;
// .bss
u16 lbl_80304B4C[0x102];
u16 lbl_80304D50[0x2710];
u16 lbl_80309B70[300];
// .data: the kana table lbl_804D9458 points at
u16 lbl_800F8054[0x158] = {
    0xFFFF, 0x82A0, 0x829F, 0x82A0, 0xFFFF, 0x82A2, 0x82A1, 0x82A2, 0xFFFF, 0x82A4, 0x82A3, 0x82A4,
    0xFFFF, 0x82A6, 0x82A5, 0x82A6, 0xFFFF, 0x82A8, 0x82A7, 0x82A8, 0xFFFF, 0x82A9, 0x82AA, 0x82A9,
    0xFFFF, 0x82AB, 0x82AC, 0x82AB, 0xFFFF, 0x82AD, 0x82AE, 0x82AD, 0xFFFF, 0x82AF, 0x82B0, 0x82AF,
    0xFFFF, 0x82B1, 0x82B2, 0x82B1, 0xFFFF, 0x82B3, 0x82B4, 0x82B3, 0xFFFF, 0x82B5, 0x82B6, 0x82B5,
    0xFFFF, 0x82B7, 0x82B8, 0x82B7, 0xFFFF, 0x82B9, 0x82BA, 0x82B9, 0xFFFF, 0x82BB, 0x82BC, 0x82BB,
    0xFFFF, 0x82BD, 0x82BE, 0x82BD, 0xFFFF, 0x82BF, 0x82C0, 0x82BF, 0xFFFF, 0x82C2, 0x82C3, 0x82C1,
    0x82C2, 0xFFFF, 0x82C4, 0x82C5, 0x82C4, 0xFFFF, 0x82C6, 0x82C7, 0x82C6, 0xFFFF, 0x82CD, 0x82CE,
    0x82CF, 0x82CD, 0xFFFF, 0x82D0, 0x82D1, 0x82D2, 0x82D0, 0xFFFF, 0x82D3, 0x82D4, 0x82D5, 0x82D3,
    0xFFFF, 0x82D6, 0x82D7, 0x82D8, 0x82D6, 0xFFFF, 0x82D9, 0x82DA, 0x82DB, 0x82D9, 0xFFFF, 0x82E2,
    0x82E1, 0x82E2, 0xFFFF, 0x82E4, 0x82E3, 0x82E4, 0xFFFF, 0x82E6, 0x82E5, 0x82E6, 0xFFFF, 0x8341,
    0x8340, 0x8341, 0xFFFF, 0x8343, 0x8342, 0x8343, 0xFFFF, 0x8345, 0x8394, 0x8344, 0x8345, 0xFFFF,
    0x8347, 0x8346, 0x8347, 0xFFFF, 0x8349, 0x8348, 0x8349, 0xFFFF, 0x834A, 0x834B, 0x834A, 0xFFFF,
    0x834C, 0x834D, 0x834C, 0xFFFF, 0x834E, 0x834F, 0x834E, 0xFFFF, 0x8350, 0x8351, 0x8350, 0xFFFF,
    0x8352, 0x8353, 0x8352, 0xFFFF, 0x8354, 0x8355, 0x8354, 0xFFFF, 0x8356, 0x8357, 0x8356, 0xFFFF,
    0x8358, 0x8359, 0x8358, 0xFFFF, 0x835A, 0x835B, 0x835A, 0xFFFF, 0x835C, 0x835D, 0x835C, 0xFFFF,
    0x835E, 0x835F, 0x835E, 0xFFFF, 0x8360, 0x8361, 0x8360, 0xFFFF, 0x8363, 0x8364, 0x8362, 0x8363,
    0xFFFF, 0x8365, 0x8366, 0x8365, 0xFFFF, 0x8367, 0x8368, 0x8367, 0xFFFF, 0x836E, 0x836F, 0x8370,
    0x836E, 0xFFFF, 0x8371, 0x8372, 0x8373, 0x8371, 0xFFFF, 0x8374, 0x8375, 0x8376, 0x8374, 0xFFFF,
    0x8377, 0x8378, 0x8379, 0x8377, 0xFFFF, 0x837A, 0x837B, 0x837C, 0x837A, 0xFFFF, 0x8384, 0x8383,
    0x8384, 0xFFFF, 0x8386, 0x8385, 0x8386, 0xFFFF, 0x8388, 0x8387, 0x8388, 0xFFFF, 0x8260, 0x8281,
    0x8260, 0xFFFF, 0x8261, 0x8282, 0x8261, 0xFFFF, 0x8262, 0x8283, 0x8262, 0xFFFF, 0x8263, 0x8284,
    0x8263, 0xFFFF, 0x8264, 0x8285, 0x8264, 0xFFFF, 0x8265, 0x8286, 0x8265, 0xFFFF, 0x8266, 0x8287,
    0x8266, 0xFFFF, 0x8267, 0x8288, 0x8267, 0xFFFF, 0x8268, 0x8289, 0x8268, 0xFFFF, 0x8269, 0x828A,
    0x8269, 0xFFFF, 0x826A, 0x828B, 0x826A, 0xFFFF, 0x826B, 0x828C, 0x826B, 0xFFFF, 0x826C, 0x828D,
    0x826C, 0xFFFF, 0x826D, 0x828E, 0x826D, 0xFFFF, 0x826E, 0x828F, 0x826E, 0xFFFF, 0x826F, 0x8290,
    0x826F, 0xFFFF, 0x8270, 0x8291, 0x8270, 0xFFFF, 0x8271, 0x8292, 0x8271, 0xFFFF, 0x8272, 0x8293,
    0x8272, 0xFFFF, 0x8273, 0x8294, 0x8273, 0xFFFF, 0x8274, 0x8295, 0x8274, 0xFFFF, 0x8275, 0x8296,
    0x8275, 0xFFFF, 0x8276, 0x8297, 0x8276, 0xFFFF, 0x8277, 0x8298, 0x8277, 0xFFFF, 0x8278, 0x8299,
    0x8278, 0xFFFF, 0x8279, 0x829A, 0x8279, 0x8140, 0x0000, 0x0000
};
// (.sdata2 in the original)
u16* lbl_804D9458 = lbl_800F8054;
}
// The editor's globals (KtieEditor.h)
s8 gKtieCol;
s8 gKtieRow;
int gKtieKana;
s8 gKtieOptions[4];
int gKtieModeConfig[3] = {-1, -1, -1};
