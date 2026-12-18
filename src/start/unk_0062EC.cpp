// The movie player (start.rel): plays an HVQM4 movie through the HVQM4
// player (hvqm4/HVQM4PlayerEx.c), converting each decoded YUV frame into an I8 (Y)
// and an IA8 (UV) texture drawn full screen with a YUV->RGB TEV setup, and
// streaming its sound through two MusyX streams (left, right). Used by
// MModeMovie. Names are placeholders.
#include "types.h"
#include "game/common.h"
#include <dolphin/gx.h>

extern "C" {
void* memset(void* dst, int c, unsigned long n);
void DCFlushRange(void* addr, u32 n);
void DCFlushRangeNoSync(void* addr, u32 n);
void DCStoreRange(void* addr, u32 n);
int OSDisableInterrupts(void);
int OSRestoreInterrupts(int level);
void VIWaitForRetrace(void);
void AIInit(u8* stack);
typedef u32 SND_STREAMID;
#define SND_STREAM_MANUALARAMUPD 0x00020000
SND_STREAMID sndStreamAllocEx(u8 prio, void* buffer, u32 samples, u32 frq, u8 vol, u8 pan, u8 span, u8 auxa,
                              u8 auxb, u8 studio, u32 flags,
                              u32 (*updateFunction)(void* buffer1, u32 len1, void* buffer2, u32 len2, u32 user),
                              u32 user, void* adpcmInfo);
void sndStreamFree(SND_STREAMID stid);
void sndStreamMixParameterEx(SND_STREAMID stid, u8 vol, u8 pan, u8 span, u8 auxa, u8 auxb);
void sndStreamDeactivate(SND_STREAMID stid);
void sndStreamARAMUpdate(SND_STREAMID stid, u32 off1, u32 len1, u32 off2, u32 len2);
void sndStreamMixParameterVolume(SND_STREAMID stid, u8 vol, u8 auxa, u8 auxb);

void* fn_800182A8(int heap, u32 size); // allocates from a heap (main.dol)
void fn_80018378(void* p);             // frees to the game heap
void fn_80023C10(s32 status);          // reports the drive status
void fn_800307AC(Color color);         // sets the clear colour
void fn_800309F4(int a);
void fn_8002FF78();
void fn_8002FC3C(const u8* texture, s16 x0, s16 y0, s16 x1, s16 y1, int flags); // a screen quad
void fn_8002FC38();
extern int lbl_804D7B6C;     // the music volume
extern u8 lbl_800F4508[];

// The HVQM4 player (hvqm4/HVQM4PlayerEx.c).
typedef struct HVQM4PlayerEx HVQM4PlayerEx;
typedef struct HVQM4BufvNode HVQM4BufvNode;
typedef struct HVQM4BufaNode HVQM4BufaNode;
HVQM4PlayerEx* HVQM4PlayerExCreate(const char* filename, s32 buffers, s32 priority, u32 stackSize, s32 field,
                         void (*callback)(HVQM4PlayerEx*, s32, s32), s32 callbackArgument,
                         s32* error);
void HVQM4PlayerExSetRepeatMode(HVQM4PlayerEx* player, u8 loop);         // sets looping
s32 HVQM4PlayerExClose(HVQM4PlayerEx* player, s32* error);
s32 HVQM4PlayerExStart(HVQM4PlayerEx* player);
s32 HVQM4PlayerExCheckExecute(HVQM4PlayerEx* player);
u32 HVQM4PlayerExGetWidth(HVQM4PlayerEx* player);
u32 HVQM4PlayerExGetHeight(HVQM4PlayerEx* player);
void* HVQM4PlayerExBufvGetBuff(HVQM4BufvNode* node);
void HVQM4PlayerExBufvSetBusyFlag(HVQM4BufvNode* node, s32 busy);
HVQM4BufvNode* HVQM4PlayerExBufvGetDisp(HVQM4PlayerEx* player);
u16* HVQM4PlayerExBufaGetBuff(HVQM4BufaNode* node);
u32 HVQM4PlayerExBufaGetSize(HVQM4BufaNode* node);
void HVQM4PlayerExBufaSetFree(HVQM4PlayerEx* player, HVQM4BufaNode* node);
HVQM4BufaNode* HVQM4PlayerExBufaGetSend(HVQM4PlayerEx* player);
s32 HVQM4PlayerExControlCheckNormal(HVQM4PlayerEx* player);
void HVQM4PlayerExControlExit(HVQM4PlayerEx* player);
s32 HVQM4PlayerExViRetrace(HVQM4PlayerEx* player);
void HVQM4PlayerExSetShutdown();
s32 HVQM4PlayerExCheckShutdown();

void fn_1_62EC(u8* src, u8* dst, u32 width, u32 height);
void fn_1_65A0();
u8 fn_1_696C();
void fn_1_6A48();
void fn_1_6C70();
u32 fn_1_6D90(void* buffer, u32 length, void* buffer2, u32 length2, u32 user);
u32 fn_1_6EC0(void* buffer, u32 length, void* buffer2, u32 length2, u32 user);
void fn_1_6FD0();
void fn_1_7180();
void fn_1_7238(s16 frames);
void fn_1_724C();
s8 fn_1_737C(const char* path, int loop);
void fn_1_74A0(HVQM4PlayerEx* player, s32 user, s32 status);
void fn_1_74C4();
void fn_1_74F0();
bool fn_1_7550();
void fn_1_7594();
bool fn_1_75B4();
}

#define AUDIO_RING 0x2000

static HVQM4PlayerEx* sPlayer;
static s8 sStarted; // the first frame has been shown
static s16 sFadeFrames;
static s16 sFadeLeft;
static u8* sTexBuf;  // the frame textures (64-byte aligned)
static void* sTexRaw;
static GXTexObj sTexY;
static GXTexObj sTexUV;
static u32 sAudioWrite;
static u32 sAudioReadL;
static u32 sAudioReadR;
static u16 sAudio[2][AUDIO_RING];
static u32 sUnused[2]; // never used
static void* sStreamBufL;
static void* sStreamBufR;
static SND_STREAMID sStreamL = -1;
static SND_STREAMID sStreamR = -1;

// Converts a decoded frame (Y, then U and V planes) into GX textures: Y as
// I8 tiles (8x4) and UV interleaved as IA8 tiles (4x4).
void fn_1_62EC(u8* src, u8* dst, u32 width, u32 height) {
    u32* d;
    int x;
    int y;
    u32* s0;
    u32* s1;
    u32* s2;
    u32* s3;
    s0 = (u32*)src;
    s1 = s0 + (width >> 2);
    s2 = s1 + (width >> 2);
    s3 = s2 + (width >> 2);
    d = (u32*)dst;
    for (y = height; y > 0; y -= 4) {
        for (x = width; x > 0; x -= 8) {
            d[0] = s0[0];
            d[1] = s0[1];
            s0 += 2;
            d[2] = s1[0];
            d[3] = s1[1];
            s1 += 2;
            d[4] = s2[0];
            d[5] = s2[1];
            s2 += 2;
            d[6] = s3[0];
            d[7] = s3[1];
            s3 += 2;
            d += 8;
        }
        s0 = s3;
        s1 = s0 + (width >> 2);
        s2 = s1 + (width >> 2);
        s3 = s2 + (width >> 2);
    }

    u32 size = width * height;
    y = height >> 1;
    width >>= 1;
    u32 uvWidth = width;
    u32* uv = (u32*)(dst + size);
    u8* u0 = src + size;
    u32 uvSize = uvWidth * y;
    u8* u1 = u0 + uvWidth;
    u8* u2 = u1 + uvWidth;
    u8* v0 = u0 + uvSize;
    u8* u3 = u2 + uvWidth;
    u8* v1 = v0 + uvWidth;
    u8* v2 = v1 + uvWidth;
    u8* v3 = v2 + uvWidth;
    for (; y > 0; y -= 4) {
        for (x = uvWidth; x > 0; x -= 4) {
            uv[0] = (u0[0] << 24) | (v0[0] << 16) | (u0[1] << 8) | v0[1];
            uv[1] = (u0[2] << 24) | (v0[2] << 16) | (u0[3] << 8) | v0[3];
            v0 += 4;
            u0 += 4;
            uv[2] = (u1[0] << 24) | (v1[0] << 16) | (u1[1] << 8) | v1[1];
            uv[3] = (u1[2] << 24) | (v1[2] << 16) | (u1[3] << 8) | v1[3];
            v1 += 4;
            u1 += 4;
            uv[4] = (u2[0] << 24) | (v2[0] << 16) | (u2[1] << 8) | v2[1];
            uv[5] = (u2[2] << 24) | (v2[2] << 16) | (u2[3] << 8) | v2[3];
            v2 += 4;
            u2 += 4;
            uv[6] = (u3[0] << 24) | (v3[0] << 16) | (u3[1] << 8) | v3[1];
            uv[7] = (u3[2] << 24) | (v3[2] << 16) | (u3[3] << 8) | v3[3];
            v3 += 4;
            u3 += 4;
            uv += 8;
        }
        u1 = u3 + uvWidth;
        v1 = v3 + uvWidth;
        u2 = u1 + uvWidth;
        u0 = u3;
        v2 = v1 + uvWidth;
        v0 = v3;
        u3 = u2 + uvWidth;
        v3 = v2 + uvWidth;
    }
    DCFlushRange(dst, size + uvSize * 2);
}

static const GXColorS10 sTevColor = {-111, 0, -138, 68};
static const GXColor sKColor0 = {0x66, 0x00, 0xFF, 0x32};
static const GXColor sKColor1 = {0x94, 0x00, 0x94, 0x94};
static const GXColor sKColor2 = {0xCB, 0x00, 0x05, 0xCF};
static const GXColor sKColor3 = {0x00, 0xFF, 0x00, 0x00};

// The YUV->RGB TEV setup: texture 1 is Y, texture 0 is UV.
void fn_1_65A0() {
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
    GXSetTexCoordGen2(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
    GXInvalidateTexAll();

    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR_NULL);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_TEXC, GX_CC_KONST, GX_CC_C0);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_KONST, GX_CA_A0);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_SUB, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
    GXSetTevKColorSel(GX_TEVSTAGE0, GX_TEV_KCSEL_K0);
    GXSetTevKAlphaSel(GX_TEVSTAGE0, GX_TEV_KASEL_K0_A);
    GXSetTevSwapMode(GX_TEVSTAGE0, GX_TEV_SWAP0, GX_TEV_SWAP1);

    GXSetTevOrder(GX_TEVSTAGE1, GX_TEXCOORD1, GX_TEXMAP1, GX_COLOR_NULL);
    GXSetTevColorIn(GX_TEVSTAGE1, GX_CC_ZERO, GX_CC_TEXC, GX_CC_KONST, GX_CC_CPREV);
    GXSetTevColorOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_2, GX_FALSE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE1, GX_CA_ZERO, GX_CA_TEXA, GX_CA_KONST, GX_CA_APREV);
    GXSetTevAlphaOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_2, GX_FALSE, GX_TEVPREV);
    GXSetTevKColorSel(GX_TEVSTAGE1, GX_TEV_KCSEL_K1);
    GXSetTevKAlphaSel(GX_TEVSTAGE1, GX_TEV_KASEL_K1_A);
    GXSetTevSwapMode(GX_TEVSTAGE1, GX_TEV_SWAP0, GX_TEV_SWAP0);

    GXSetTevOrder(GX_TEVSTAGE2, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR_NULL);
    GXSetTevColorIn(GX_TEVSTAGE2, GX_CC_ZERO, GX_CC_TEXC, GX_CC_KONST, GX_CC_CPREV);
    GXSetTevColorOp(GX_TEVSTAGE2, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE2, GX_CA_ZERO, GX_CA_TEXA, GX_CA_KONST, GX_CA_APREV);
    GXSetTevAlphaOp(GX_TEVSTAGE2, GX_TEV_SUB, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevKColorSel(GX_TEVSTAGE2, GX_TEV_KCSEL_K2);
    GXSetTevKAlphaSel(GX_TEVSTAGE2, GX_TEV_KASEL_K2_A);
    GXSetTevSwapMode(GX_TEVSTAGE2, GX_TEV_SWAP0, GX_TEV_SWAP2);

    GXSetTevOrder(GX_TEVSTAGE3, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR_NULL);
    GXSetTevColorIn(GX_TEVSTAGE3, GX_CC_CPREV, GX_CC_APREV, GX_CC_KONST, GX_CC_ZERO);
    GXSetTevColorOp(GX_TEVSTAGE3, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE3, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE3, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevSwapMode(GX_TEVSTAGE3, GX_TEV_SWAP0, GX_TEV_SWAP0);
    GXSetTevKColorSel(GX_TEVSTAGE3, GX_TEV_KCSEL_K3);

    GXColorS10 tevColor = sTevColor;
    GXSetTevColorS10(GX_TEVREG0, tevColor);
    GXSetTevKColor(GX_KCOLOR0, sKColor0);
    GXSetTevKColor(GX_KCOLOR1, sKColor1);
    GXSetTevKColor(GX_KCOLOR2, sKColor2);
    GXSetTevKColor(GX_KCOLOR3, sKColor3);
    GXSetTevSwapModeTable(GX_TEV_SWAP0, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
    GXSetTevSwapModeTable(GX_TEV_SWAP1, GX_CH_RED, GX_CH_ALPHA, GX_CH_ALPHA, GX_CH_ALPHA);
    GXSetTevSwapModeTable(GX_TEV_SWAP2, GX_CH_RED, GX_CH_RED, GX_CH_ALPHA, GX_CH_RED);
    GXSetNumTexGens(2);
    GXSetNumChans(0);
    GXSetNumTevStages(4);
    GXSetBlendMode(GX_BM_NONE, GX_BL_ONE, GX_BL_ONE, GX_LO_CLEAR);
}

// Takes the next decoded frame, if one is due; returns whether the movie is
// still showing.
u8 fn_1_696C() {
    if (fn_1_7550()) {
        return 0;
    }
    if (HVQM4PlayerExViRetrace(sPlayer) == 0) {
        return 0;
    }
    u32 width;
    void* buf;
    HVQM4BufvNode* node = HVQM4PlayerExBufvGetDisp(sPlayer);
    if (node) {
        buf = HVQM4PlayerExBufvGetBuff(node);
        width = HVQM4PlayerExGetWidth(sPlayer);
        u32 height = HVQM4PlayerExGetHeight(sPlayer);
        fn_1_62EC((u8*)buf, sTexBuf, width, height);
        HVQM4PlayerExBufvSetBusyFlag(node, 0);
    }
    return 1;
}

// Draws the current frame full screen.
void fn_1_6A48() {
    if (!fn_1_7550()) {
        u32 width = HVQM4PlayerExGetWidth(sPlayer);
        u32 height = HVQM4PlayerExGetHeight(sPlayer);
        fn_8002FF78();
        GXClearVtxDesc();
        GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
        GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_S16, 0);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
        fn_1_65A0();
        GXInitTexObj(&sTexY, sTexBuf, width, height, GX_TF_I8, GX_CLAMP, GX_CLAMP, GX_FALSE);
        GXInitTexObjLOD(&sTexY, GX_NEAR, GX_NEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
        GXLoadTexObj(&sTexY, GX_TEXMAP1);
        GXInitTexObj(&sTexUV, sTexBuf + width * height, width >> 1, height >> 1, GX_TF_IA8, GX_CLAMP, GX_CLAMP,
                     GX_FALSE);
        GXInitTexObjLOD(&sTexUV, GX_NEAR, GX_NEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
        GXLoadTexObj(&sTexUV, GX_TEXMAP0);
        GXBegin(GX_QUADS, GX_VTXFMT0, 4);
        fn_8002FC3C(lbl_800F4508, 0, 16, 640, 464, 900);
        fn_8002FC38();
        for (int i = 0; i < 16; i++) {
            GXSetTevSwapMode((GXTevStageID)i, GX_TEV_SWAP0, GX_TEV_SWAP0);
        }
        GXSetTevSwapModeTable(GX_TEV_SWAP0, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
        GXSetTevSwapModeTable(GX_TEV_SWAP1, GX_CH_RED, GX_CH_RED, GX_CH_RED, GX_CH_ALPHA);
        GXSetTevSwapModeTable(GX_TEV_SWAP2, GX_CH_GREEN, GX_CH_GREEN, GX_CH_GREEN, GX_CH_ALPHA);
        GXSetTevSwapModeTable(GX_TEV_SWAP3, GX_CH_BLUE, GX_CH_BLUE, GX_CH_BLUE, GX_CH_ALPHA);
    }
}

// Moves decoded sound into the ring buffers while they have room.
void fn_1_6C70() {
    int more = 1;
    while (more) {
        if (sAudioWrite >= sAudioReadL + 0x1000) {
            break;
        }
        if (sAudioWrite >= sAudioReadR + 0x1000) {
            break;
        }
        int level = OSDisableInterrupts();
        if (!sPlayer) {
            more = 0;
        } else {
            HVQM4BufaNode* node = HVQM4PlayerExBufaGetSend(sPlayer);
            if (!node) {
                more = 0;
            } else {
                if (HVQM4PlayerExControlCheckNormal(sPlayer)) {
                    u32 n = HVQM4PlayerExBufaGetSize(node);
                    u16* p = HVQM4PlayerExBufaGetBuff(node);
                    for (; n != 0; n -= 4) {
                        sAudio[1][sAudioWrite & (AUDIO_RING - 1)] = *p++;
                        sAudio[0][sAudioWrite & (AUDIO_RING - 1)] = *p++;
                        sAudioWrite++;
                    }
                } else {
                    more = 0;
                }
                HVQM4PlayerExBufaSetFree(sPlayer, node);
            }
        }
        OSRestoreInterrupts(level);
    }
}

// The left stream's update: fill the half it just finished playing.
u32 fn_1_6D90(void* buffer, u32 length, void* buffer2, u32 length2, u32 user) {
    if (sStreamL == -1) {
        return 0;
    }
    fn_1_6C70();
    u32 offset = ((length + 0x140) / 0x280) * 0x280;
    if (offset >= 0x1400) {
        offset -= 0x1400;
    }
    u16* start = (u16*)buffer + offset;
    u16* p = start;
    u16* end = start + 0x280;
    u32 read = sAudioReadL;
    u32 write = sAudioWrite;
    while (p < end && read < write) {
        *p++ = sAudio[0][read++ & (AUDIO_RING - 1)];
    }
    sAudioReadL = read;
    while (p < end) {
        *p++ = 0;
    }
    DCStoreRange(start, 0x500);
    if (sStreamL != -1) {
        sndStreamARAMUpdate(sStreamL, offset, 0x280, 0, 0);
    }
    return 0;
}

u32 fn_1_6EC0(void* buffer, u32 length, void* buffer2, u32 length2, u32 user) {
    if (sStreamR == -1) {
        return 0;
    }
    u32 offset = ((length + 0x140) / 0x280) * 0x280;
    if (offset >= 0x1400) {
        offset -= 0x1400;
    }
    u16* start = (u16*)buffer + offset;
    u16* p = start;
    u16* end = start + 0x280;
    u32 read = sAudioReadR;
    u32 write = sAudioWrite;
    while (p < end && read < write) {
        *p++ = sAudio[1][read++ & (AUDIO_RING - 1)];
    }
    sAudioReadR = read;
    while (p < end) {
        *p++ = 0;
    }
    DCStoreRange(start, 0x500);
    sndStreamARAMUpdate(sStreamR, offset, 0x280, 0, 0);
    return 0;
}

void fn_1_6FD0() {
    sStreamBufL = fn_800182A8(4, 0x2800);
    sStreamBufR = fn_800182A8(4, 0x2800);
    if (sStreamBufL && sStreamBufR) {
        memset(sStreamBufL, 0, 0x2800);
        memset(sStreamBufR, 0, 0x2800);
        sStreamL = sndStreamAllocEx(0xFF, sStreamBufL, 0x1400, 32000, 0, 0, 0, 0, 0, 0, SND_STREAM_MANUALARAMUPD,
                                    fn_1_6D90, 0, 0);
        sStreamR = sndStreamAllocEx(0xFF, sStreamBufR, 0x1400, 32000, 0, 0x7F, 0, 0, 0, 0,
                                    SND_STREAM_MANUALARAMUPD, fn_1_6EC0, 1, 0);
        for (int i = 0; i < 8; i++) {
            VIWaitForRetrace();
        }
        sndStreamMixParameterEx(sStreamL, lbl_804D7B6C, 0, 0, 0, 0);
        sndStreamMixParameterEx(sStreamR, lbl_804D7B6C, 0x7F, 0, 0, 0);
    }
}

void fn_1_7180() {
    if (sStreamBufL) {
        sndStreamDeactivate(sStreamL);
        sndStreamDeactivate(sStreamR);
        sndStreamFree(sStreamL);
        sndStreamFree(sStreamR);
        sStreamL = sStreamR = -1;
        fn_80018378(sStreamBufL);
        sStreamBufL = 0;
        fn_80018378(sStreamBufR);
        sStreamBufR = 0;
    }
}

// Fades the sound out over frames frames.
void fn_1_7238(s16 frames) {
    sFadeFrames = frames;
    sFadeLeft = frames;
}

void fn_1_724C() {
    if (fn_1_696C() && !sStarted) {
        fn_800309F4(0);
        sStarted = 1;
    }
    if (sFadeFrames != 0 && sStreamR != -1 && sStreamL != -1) {
        if (sFadeLeft > 0) {
            int vol = sFadeLeft * (lbl_804D7B6C / sFadeFrames);
            sndStreamMixParameterVolume(sStreamL, vol, vol, vol);
            sndStreamMixParameterVolume(sStreamR, vol, vol, vol);
            sFadeLeft--;
        }
        if (sFadeLeft == 0) {
            sndStreamMixParameterVolume(sStreamL, 0, 0, 0);
            sndStreamMixParameterVolume(sStreamR, 0, 0, 0);
        }
    }
}

// Opens the movie and starts playing it.
s8 fn_1_737C(const char* path, int loop) {
    sFadeFrames = 0;
    sFadeLeft = 0;
    fn_800307AC(COLOR_BLACK);
    AIInit(0);
    fn_1_6FD0();
    sTexRaw = fn_800182A8(4, 0x118000 + 0x80);
    sTexBuf = (u8*)(((u32)sTexRaw + 0x3F) & ~0x3F);
    memset(sTexBuf, 0, 0x118000);
    DCFlushRangeNoSync(sTexBuf, 0x118000);
    u32 error;
    sPlayer = HVQM4PlayerExCreate(path, 15, 0x18, 0x2000, -1, fn_1_74A0, 0, (s32*)&error);
    if (!sPlayer) {
        if (error == 14) {
            return 1;
        }
        fn_80018378(sTexRaw);
        sTexRaw = 0;
        return 0;
    }
    HVQM4PlayerExSetRepeatMode(sPlayer, loop);
    HVQM4PlayerExStart(sPlayer);
    sStarted = 0;
    return 1;
}

void fn_1_74A0(HVQM4PlayerEx* player, s32 user, s32 status) {
    fn_80023C10(status);
}

// Stops the movie (the sound keeps fading).
void fn_1_74C4() {
    HVQM4PlayerExControlExit(sPlayer);
}

void fn_1_74F0() {
    if (sPlayer) {
        fn_1_7180();
        s32 error;
        HVQM4PlayerExClose(sPlayer, &error);
        sPlayer = 0;
        fn_80018378(sTexRaw);
    }
}

// The movie has ended.
bool fn_1_7550() {
    if (sPlayer == 0) {
        return true;
    } else {
        return !HVQM4PlayerExCheckExecute(sPlayer);
    }
}

void fn_1_7594() {
    HVQM4PlayerExSetShutdown();
}

bool fn_1_75B4() {
    return HVQM4PlayerExCheckShutdown() == 0;
}
