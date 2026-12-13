/* AVE-TCP: ppp_lcp (m2c draft; see docs/avetcp.md).
 * NONMATCHING: m2c draft. */
#include "avetcp/avetcp.h"

/* still largely m2c output: fields are reached by offset */
#define FIELD(expr, type_ptr, offset) (((type_ptr)(expr))[(offset) / sizeof(*(type_ptr)0)])
#define FIELD_B(expr, type_ptr, offset) (*(type_ptr)((s8*)(expr) + (offset)))

extern s32 ppp_open_mode;
extern u8 lcp_reject[];
extern u8 lcp_nak[];
extern u8 lcp_ack[];
extern u8 lcp_request[];
extern u8 lcp_makereq[];
extern u8 lbl_800F543C[];
extern u8 lbl_800F5450[];
extern u8 lbl_804A0BE8[];
extern u8 lbl_804A1FE8[];
extern u8 lbl_804D8B80;
extern u8 lbl_804D8B84;
extern const char lbl_804D9F30[4]; // (.sdata2)

s32 AT_GetCurrentMiliSec();
s32 AT_SignalSemaphore();
s32 AT_WaitSemaphore();
s32 AT_WaitTaskWithMiliSec();
s32 ppp_is_abort();
s32 PP_chap_remote();
s32 PP_chap_local();
s32 PP_chap_down();
s32 PP_doppp_active();
s32 PP_fsm_init();
s32 PP_fsm_close();
s32 PP_fsm_down();
s32 PP_fsm_start();
s32 PP_fsm_reset();
s32 PP_fsm_send();
s16 PP_ntohopt();
s32 dolcp_auth();
s16 PP_pullup();
u16 PP_len_p();
u32 PP_alloc_mbuf_work();
u16 PP_get16();
s32 PP_get32();
void * PP_put16();
u8 * PP_put32();
s32 PP_pap_remote();
s32 PP_pap_local();
s32 PP_pap_down();
s32 PP_timerproc();
s32 ppp_iostatus();

s32 ipcp_reject(u8 *arg0, u8 *arg1, s32 arg2);
s32 ipcp_nak(u8 *arg0, u8 *arg1, s32 arg2);
s32 ipcp_ack(u8 *arg0, u8 *arg1, u32 arg2);
/* The option-negotiation state ipcp_request works on (only the fields used). */
typedef struct PppOptCtx {
    u8 unk0[0x4C];
    u8 m4C[0x74 - 0x4C];
    s16 mMask; /* 0x74: the option kinds seen */
} PppOptCtx;

/* IPCP option parsing (ipcp_check): the negotiated addresses ... */
typedef struct IpcpCtx {
    u8 unk0[0x8];
    s32 m8;   /* 0x08 */
    s32 mC;   /* 0x0C */
    u8 unk10[0x8];
    s32 m18;  /* 0x18 */
    s32 m1C;  /* 0x1C */
    s32 m20;  /* 0x20 */
    s32 m24;  /* 0x24 */
    u8 unk28[0x4];
    s32 m2C;  /* 0x2C */
    s32 m30;  /* 0x30 */
    u8 unk34[0x20];
    s32 m54;  /* 0x54 */
    s32 m58;  /* 0x58 */
    u8 unk5C[0x8];
    s32 m64;  /* 0x64 */
    s32 m68;  /* 0x68 */
    s32 m6C;  /* 0x6C */
    s32 m70;  /* 0x70 */
    u8 unk74[0x4];
    s32 m78;  /* 0x78 */
    s32 m7C;  /* 0x7C */
    u8 unk80[0x8];
    s32 m88;  /* 0x88 */
    s32 m8C;  /* 0x8C */
} IpcpCtx;

typedef struct IpcpOpts {
    s16 mMask;     /* 0x00: the options allowed */
    u8 unk2[2];
    s16 m4;        /* 0x04 */
    u8 unk6[0xA];
    s16 m10;       /* 0x10: the default compression */
    s16 m12;
    u8 m14;
    u8 unk15[0x13];
    s16 m28;       /* 0x28 */
    u8 unk2A[2];
    s32 mAddr;     /* 0x2C */
    s32 mAddr2;    /* 0x30 */
    s16 mProto;    /* 0x34: the compression protocol (0x2D: VJ) */
    s16 mSlots;    /* 0x36 */
    u8 mCompSlot;  /* 0x38 */
    u8 unk39[3];
    s32 mDns1;     /* 0x3C */
    s32 mDns2;     /* 0x40 */
} IpcpOpts;

#define READ32(rd) ((s16) PP_pullup((rd), &lbl_804D8B80, 4) != 4 ? 0 : PP_get32(&lbl_804D8B80))
#define READ16(rd) ((s16) PP_pullup((rd), &lbl_804D8B80, 2) != 2 ? -1 : (u16) PP_get16(&lbl_804D8B80))
#define READ8(rd) ((s16) PP_pullup((rd), &lbl_804D8B84, 1) != 1 ? -1 : (s16) lbl_804D8B84)

s16 ipcp_request(u8 *arg0, u8 *arg1, s32 arg2);
s32 ipcp_check(s32 arg0, IpcpCtx *ctx, IpcpOpts *o, u8 *arg3, s16 arg4);
u32 ipcp_makereq(u8 *arg0);
void ipcp_makeoptions(u8 *arg0, s32 arg1, s16 arg2);
void ipcp_option(u8 **arg0, u8 *arg1, s32 arg2, s32 arg3, s32 arg4);
s32 PP_lcp_monitor(struct PppFsmHead *fsm);
void PP_lcp_init(u8 *arg0);
s32 PP_dolcp_open(u8 *arg0, u8 *arg1);
void lcp_free(void);
void lcp_opening(u8 *arg0);
void ppp_ready(u8 *arg0);
void lcp_closing(u8 *arg0);
void lcp_stopping(void);
void lcp_starting(u8 *arg0);
void lcp_reset(u8 *arg0);

static inline u32 OptKind(u32 k) {
    s32 ok;
    if (k < 8U) {
        return k;
    }
    ok = 0;
    if (k >= 0x80U && k < 0x90U) {
        ok = 1;
    }
    if (ok != 0) {
        return k - 0x78;
    }
    return 0;
}

static inline s32 OptCode(s32 k) {
    if (k < 8) {
        return k;
    }
    if (k < 0x20) {
        return k + 0x78;
    }
    return 0;
}

static inline void OptAddAll(u32 *buf, s32 maskp, s16 mask) {
    s16 i;
    s32 m;
    u8 *len;

    if (*buf == 0) {
        *buf = PP_alloc_mbuf_work(0);
        if (*buf == 0) {
            return;
        }
    }
    len = lbl_800F543C + 1;
    m = mask;
    for (i = 1; i < 0x20; i++, len++) {
        if (m & (1 << i)) {
            ipcp_option((u8 **)buf, (u8 *)maskp, OptCode(i), *len, 0);
        }
    }
}

/* The start of a PPP FSM (an LCP, PAP or IPCP state). */
typedef struct PppFsmHead {
    u8 mState;
    u8 unk1[7];
    s16 mFailed;   /* 0x8 */
    u8 unkA[2];
    u8 *mPeer;     /* 0xC */
} PppFsmHead;

/* Waits for an FSM to open, polling the link with the lock let go; gives
 * up when the line drops, the FSM fails or its peer closes. */
s32 PP_lcp_monitor(PppFsmHead *fsm) {
    u8 *peer = fsm->mPeer;

    fsm->mFailed = 0;
    while (fsm->mState != 5) {
        if (ppp_is_abort() != 0 || fsm->mFailed != 0 || *peer == 4) {
            PP_fsm_close((u8 *)fsm);
            fsm->mFailed = 0;
            return -1;
        }
        AT_SignalSemaphore(*(u32 *)lbl_804A1FE8);
        AT_WaitTaskWithMiliSec(0x64);
        PP_timerproc();
        AT_WaitSemaphore(*(u32 *)lbl_804A1FE8);
    }
    fsm->mFailed = 0;
    return 0;
}


// LCP's FSM definition (lbl_804A0BE8): name, protocol, timers, callbacks, option sets.
typedef struct LcpTmpl {
    u32 w[6];
} LcpTmpl;

typedef struct LcpOptSet {
    s16 mCount;
    LcpTmpl mWant;
    LcpTmpl mAllow;
} LcpOptSet;

typedef struct LcpFsmDef {
    void *mName;
    u16 mProto;
    s16 mMaxCode;
    s8 m8;
    s8 m9;
    s8 mA;
    s8 mB;
    s32 mTimeout;
    void *mFuncs[11];
    LcpOptSet mLocal;
    LcpOptSet mPeer;
} LcpFsmDef;


void PP_lcp_init(u8 *arg0) {
    u8 *gb = (u8 *)lbl_800F5450;
    LcpFsmDef *d = (LcpFsmDef *)lbl_804A0BE8;
    u8 *fsm = arg0 + 4;

    d->mName = (void *)lbl_804D9F30;
    d->mProto = 0xC021;
    d->mMaxCode = 0xFFE;
    d->m8 = 0;
    d->m9 = 0x14;
    d->mA = 0xA;
    d->mB = 3;
    d->mTimeout = 0x3E8;
    d->mFuncs[0] = (void *)lcp_free;
    d->mFuncs[1] = (void *)lcp_reset;
    d->mFuncs[2] = (void *)lcp_starting;
    d->mFuncs[3] = (void *)lcp_opening;
    d->mFuncs[4] = (void *)lcp_closing;
    d->mFuncs[5] = (void *)lcp_stopping;
    d->mFuncs[6] = (void *)lcp_makereq;
    d->mFuncs[7] = (void *)lcp_request;
    d->mFuncs[8] = (void *)lcp_ack;
    d->mFuncs[9] = (void *)lcp_nak;
    d->mFuncs[10] = (void *)lcp_reject;
    FIELD(arg0, u8 **, 0x10) = arg0;
    FIELD(fsm, void **, 0x2C) = d;
    FIELD(fsm, void **, 0x30) = &d->mLocal;
    d->mLocal.mWant = *(LcpTmpl *)gb;
    d->mLocal.mCount = 0x1AE;
    d->mPeer.mWant = *(LcpTmpl *)gb;
    d->mPeer.mAllow = *(LcpTmpl *)gb;
    d->mPeer.mCount = 0x1AE;
    PP_fsm_init(fsm);
}



s32 PP_dolcp_open(u8 *arg0, u8 *arg1) {
    u16 temp_r4;
    u16 temp_r4_2;
    u32 temp_r3_2;
    u32 temp_r4_3;
    u8 *temp_r3;
    u8 *temp_r3_3;

    PP_fsm_reset();
    PP_doppp_active(arg0);
    *FIELD(arg0, u8 **, 0xC) = 1;
    if ((u8) *FIELD(arg0, u8 **, 0xC) >= 1U) {
        temp_r4 = FIELD(arg1, u16 *, 0xC);
        temp_r3 = FIELD(arg0, u8 **, 0x30);
        if (((s16) temp_r4 >= 0x80) && ((s16) temp_r4 <= 0x1000)) {
            FIELD(temp_r3, s16 *, 4) |= 2;
            FIELD(temp_r3, u16 *, 6) = temp_r4;
        }
        FIELD(temp_r3, s32 *, 8) = (s32) FIELD(arg1, s32 *, 0);
        if ((u32) (FIELD(temp_r3, s32 *, 8)) != 0xFFFFFFFF) {
            FIELD(temp_r3, s16 *, 4) |= 4;
            FIELD(temp_r3, s16 *, 0) |= 4;
        } else {
            FIELD(temp_r3, s16 *, 4) &= 0xFFFFFFFB;
            FIELD(temp_r3, s16 *, 0) &= 0xFFFFFFFB;
        }
        temp_r4_2 = FIELD(arg1, u16 *, 6);
        if ((temp_r4_2 & 0x80) || (temp_r4_2 == 4)) {
            dolcp_auth(temp_r3 + 0x34, temp_r4_2 & 0x7F);
            if (ppp_open_mode & 2) {
                dolcp_auth(temp_r3, FIELD(arg1, u16 *, 6) & 0x7F);
            }
        } else {
            dolcp_auth(temp_r3 + 0x34);
            dolcp_auth(temp_r3, (s16) FIELD(arg1, u16 *, 6));
        }
        temp_r3_2 = FIELD(arg1, u32 *, 8);
        if (temp_r3_2 != 0U) {
            FIELD(temp_r3, s16 *, 4) |= 0x20;
        } else {
            FIELD(temp_r3, s16 *, 4) = (s16) (FIELD(temp_r3, s16 *, 4) & 0xFFFFFFDF);
        }
        FIELD(temp_r3, u32 *, 0x10) = temp_r3_2;
        if ((s16) FIELD(arg1, s16 *, 0xE) == 0) {
            FIELD(temp_r3, s16 *, 0) |= 0x80;
        } else {
            FIELD(temp_r3, s16 *, 0) &= 0xFFFFFF7F;
        }
        if ((s16) FIELD(arg1, s16 *, 4) == 0) {
            FIELD(temp_r3, s16 *, 0) |= 0x100;
        } else {
            FIELD(temp_r3, s16 *, 0) &= 0xFFFFFEFF;
        }
        temp_r4_3 = FIELD(arg1, u32 *, 8);
        temp_r3_3 = temp_r3 + 0x34;
        if (temp_r4_3 != 0U) {
            FIELD(temp_r3_3, s16 *, 4) |= 0x20;
        } else {
            FIELD(temp_r3_3, s16 *, 4) &= 0xFFFFFFDF;
        }
        FIELD(temp_r3_3, u32 *, 0x10) = temp_r4_3;
        if ((s16) FIELD(arg1, s16 *, 0xE) == 0) {
            FIELD(temp_r3, s16 *, 0x34) |= 0x80;
        } else {
            FIELD(temp_r3, s16 *, 0x34) &= 0xFFFFFF7F;
        }
        if ((s16) FIELD(arg1, s16 *, 4) == 0) {
            FIELD(temp_r3, s16 *, 0x34) |= 0x100;
        } else {
            FIELD(temp_r3, s16 *, 0x34) &= 0xFFFFFEFF;
        }
        PP_fsm_start(arg0);
    }
    return 0;
}



void lcp_free(void) {

}



void lcp_opening(u8 *arg0) {
    u16 temp_r4_3;
    s8 *temp_r30;
    s8 *temp_r4;
    u16 temp_r4_2;
    s32 spC;
    u8 *temp_r31;

    temp_r31 = FIELD(arg0, u8 **, 0x30);
    *FIELD(arg0, s8 **, 0xC) = 2;
    temp_r4 = FIELD(arg0, s8 **, 0xC);
    FIELD(temp_r4, u8 *, 2) &= 0xFFFFFFCF;
    FIELD(FIELD(arg0, s8 **, 0xC), s32 *, 0x10C) = 0;
    if (FIELD(temp_r31, s16 *, 0x1C) & 8) {
        temp_r4_2 = FIELD(temp_r31, u16 *, 0x24);
        switch ((s32) temp_r4_2) {                  /* switch 1; irregular */
        case 0xC023:                                /* switch 1 */
            PP_pap_local(FIELD(arg0, s8 **, 0xC));
            break;
        case 0xC223:                                /* switch 1 */
            PP_chap_local(FIELD(arg0, s8 **, 0xC));
            PP_chap_remote(FIELD(arg0, s8 **, 0xC));
            break;
        }
    }
    if (FIELD(temp_r31, s16 *, 0x50) & 8) {
        temp_r4_3 = FIELD(temp_r31, u16 *, 0x58);
        switch ((s32) temp_r4_3) {                  /* switch 2; irregular */
        case 0xC023:                                /* switch 2 */
            PP_pap_remote(FIELD(arg0, s8 **, 0xC));
            break;
        case 0xC223:                                /* switch 2 */
            PP_chap_remote(FIELD(arg0, s8 **, 0xC));
            PP_chap_local(FIELD(arg0, s8 **, 0xC));
            break;
        }
    }
    temp_r30 = FIELD(arg0, s8 **, 0xC);
    if (!(FIELD(temp_r30, u8 *, 2) & 0x30)) {
        FIELD(temp_r30, s8 *, 0) = 3;
        AT_GetCurrentMiliSec(&spC);
        FIELD(temp_r30, s32 *, 0x108) = (s32) (s16) (spC / 1000);
        PP_fsm_start(temp_r30 + 0x6C);
    }
}



void ppp_ready(u8 *arg0) {
    u32 spC;

    if (!(FIELD(arg0, u8 *, 2) & 0x30)) {
        FIELD(arg0, s8 *, 0) = 3;
        AT_GetCurrentMiliSec(&spC);
        FIELD(arg0, s32 *, 0x108) = (s32) (s16) (spC / 1000);
        PP_fsm_start(arg0 + 0x6C);
    }
}



void lcp_closing(u8 *arg0) {
    s8 *temp_r31;

    temp_r31 = FIELD(arg0, s8 **, 0xC);
    *temp_r31 = 4;
    PP_fsm_down(temp_r31 + 0x6C);
    PP_fsm_down(temp_r31 + 0xD4);
    PP_pap_down(temp_r31 + 0x38);
    PP_chap_down(temp_r31 + 0xA0);
}



void lcp_stopping(void) {
    ppp_iostatus(0x81);
}



void lcp_starting(u8 *arg0) {
    *FIELD(arg0, s8 **, 0xC) = 1;
}


/* the negotiated options, copied whole into the acknowledged set */
typedef struct LcpOptBlock {
    s32 m[6];
} LcpOptBlock;


void lcp_reset(u8 *arg0) {
    s32 spC;
    u8 *temp_r31;

    temp_r31 = FIELD(arg0, u8 **, 0x30);
    if (FIELD(temp_r31, s16 *, 4) & 0x20) {
        AT_GetCurrentMiliSec(&spC);
        FIELD(temp_r31, s32 *, 0x10) += spC;
    }
    *(LcpOptBlock *) (temp_r31 + 0x1C) = *(LcpOptBlock *) (temp_r31 + 4);
    FIELD(temp_r31, s16 *, 0) |= FIELD(temp_r31, s16 *, 4);
    FIELD(temp_r31, s16 *, 0x50) = 0;
    FIELD(temp_r31, s16 *, 0x34) |= FIELD(temp_r31, s16 *, 0x38);
}
