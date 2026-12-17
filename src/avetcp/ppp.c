/* AVE-TCP: ppp (m2c draft; see docs/avetcp.md).
 * NONMATCHING: m2c draft. */
#include "avetcp/avetcp.h"
#include "ppp_api.h"
#include "ppp_crc.h"
#include "ppp_dl.h"
#include "ppp_mbuf.h"
#include "ppp_task.h"

/* still largely m2c output: fields are reached by offset */
#define FIELD(expr, type_ptr, offset) (((type_ptr)(expr))[(offset) / sizeof(*(type_ptr)0)])
#define FIELD_B(expr, type_ptr, offset) (*(type_ptr)((s8*)(expr) + (offset)))

/* A PPP frame (head_bp while receiving) and the buffer pool. */
typedef struct PppRxFrame {
    u8 *mData;
    u16 mLen;
} PppRxFrame;
typedef struct PppRxPool {
    s32 mHdrSize;
    u8 pad4[0xC];
    PppRxFrame *mTx; /* 0x10: the frame being sent */
    u8 pad14[4];
    u32 mMem; /* 0x18 */
} PppRxPool;

u16 PP_ComLineSence();
s32 PP_ComRead();
s32 PP_ComWrite();
s32 AT_GetCurrentMiliSec();
s32 AT_SignalSemaphore();
s32 AT_WaitSemaphore();
s32 AT_memset();
s32 PP_ipv6cp_init();
s32 PP_chap_init();
s32 PP_chap_proc();
s32 PP_fsm_down();
s32 PP_fsm_start();
s32 PP_fsm_proc();
s32 PP_fsm_send();
s32 PP_ipcp_init();
s32 PP_lcp_init();
s32 lcp_opening();
u8 ** PP_pushdown();
s16 PP_pullup();
s32 PP_trim_mbuf();
s32 PP_len_p();
s32 PP_get16();
s32 PP_put16();
s32 PP_pap_init();
s32 PP_pap_proc();
s16 PP_slhc_remember();
s16 PP_slhc_uncompress();
s16 PP_slhc_compress();
void dl_receiver(void *pkt, s16 len, s16 id, s32 k, u16 proto);
s16 WaitStringConnect();

s32 AT_PPP_Recv(void);
void AT_PPP_Proc(PppRxFrame *bp);
s32 AT_PPP_DlRecv(u8 *data, s16 len, u16 proto);
s32 pp_init(void);
s32 ppp_iostatus(s16 arg0);
s16 ppp_send(s32 arg0, s16 arg1);
s16 ppp_output(s32 arg2, s32 arg3);
s16 ppp_raw(PppRxFrame *frame);

static u8 recvBuf[0x200];
static u8 PP_tpp_buf[4];
static u8 PP_tpp_c;
static u8 * head_bp;
static u8 * recvRp;
static u8 * recvWp;
static s32 mode_165;
static u16 calc_fcs_166;

/* Polls for received PPP data: over PPPoE whole frames, else HDLC-framed
 * bytes (0x7E flags, 0x7D escapes, CRC-16 FCS) from the serial port.
 * Returns 1 when it has passed a frame up. */
s32 AT_PPP_Recv(void) {
    u8 *rx = recvBuf;
    u16 n;
    PppRxPool *pool;
    u16 proto;
    u8 *d;
    u8 c;
    u32 m;
    u16 *lp;

    if ((s16)PPP_ConnectionStatus == 0xA) {
        if (WaitStringConnect(0x7FFF) == 0) {
            PPP_ConnectionStatus = 1;
        }
        return 0;
    }
    if ((s16)PPP_pppoeFlag != 0) {
        pool = (PppRxPool *)AT_PppMbufParam;
        do {
            m = pool->mMem;
            head_bp = (u8 *)m;
            ((PppRxFrame *)head_bp)->mData = (u8 *)(m + ((pool->mHdrSize + 0x83) & ~3));
            ((PppRxFrame *)head_bp)->mLen = 0;
            if (PP_ComRead(0x5D6, ((PppRxFrame *)head_bp)->mData, &((PppRxFrame *)head_bp)->mLen, m) != 0 ||
                ((PppRxFrame *)head_bp)->mLen < 1) {
                break;
            }
            AT_GetCurrentMiliSec(&ppp_interval_time);
            d = ((PppRxFrame *)head_bp)->mData;
            proto = d[0];
            if (!(proto & 1)) {
                proto = proto << 8 | d[1];
            }
            AT_PPP_Proc((PppRxFrame *)head_bp);
        } while (proto == 0x21 || proto == 0x2D || proto == 0x2F);
        if ((s16)PPP_ConnectionStatus == 4 && PP_ComLineSence() == 0) {
            PPP_ConnectionStatus = 5;
        }
        return 0;
    }
    if (recvRp == NULL) {
        recvRp = rx;
        head_bp = NULL;
        calc_fcs_166 = 0xFFFF;
        mode_165 = 0;
        recvWp = rx;
    }
    pool = (PppRxPool *)AT_PppMbufParam;
    for (;;) {
        if (recvRp == recvWp) {
            if (PP_ComRead(0x200, rx, &n) != 0 || n < 1) {
                break;
            }
            recvRp = rx;
            recvWp = rx + n;
        }
        c = *recvRp++;
        if (c == 0x7E) {
            if (head_bp != NULL && ((PppRxFrame *)head_bp)->mLen < 0x800 && calc_fcs_166 == 0xF0B8) {
                PP_trim_mbuf(&head_bp, PP_len_p() - 2);
                AT_GetCurrentMiliSec(&ppp_interval_time);
                AT_PPP_Proc((PppRxFrame *)head_bp);
                head_bp = NULL;
                return 1;
            }
            head_bp = NULL;
        } else if (c == 0x7D) {
            mode_165 |= 1;
        } else {
            if (head_bp == NULL) {
                m = pool->mMem;
                head_bp = (u8 *)m;
                ((PppRxFrame *)head_bp)->mData = (u8 *)(m + ((pool->mHdrSize + 0x83) & ~3));
                ((PppRxFrame *)head_bp)->mLen = 0;
                mode_165 = 0;
                calc_fcs_166 = 0xFFFF;
            }
            if (mode_165 & 1) {
                mode_165 &= ~1;
                c ^= 0x20;
            }
            lp = &((PppRxFrame *)head_bp)->mLen;
            if (*lp < 0x800) {
                ((PppRxFrame *)head_bp)->mData[(*lp)++] = c;
                calc_fcs_166 = (calc_fcs_166 >> 8) ^ PP_fcstab[(calc_fcs_166 ^ c) & 0xFF];
            }
        }
    }
    if ((u16)(PPP_ConnectionStatus - 3) <= 1 && PP_ComLineSence() == 0) {
        if (PPPConnectNotifyCall != NULL && (s16)PPP_ConnectionStatus == 4) {
            AT_SignalSemaphore(AT_PppTaskParam.mLock);
            PPPConnectNotifyCall(-1, 0);
            AT_WaitSemaphore(AT_PppTaskParam.mLock);
        }
        PPP_ConnectionStatus = 5;
    }
    return 0;
}



/* The PPP link state (PP_ppp_str): the phase, then the control protocols'
 * state machines and the receive counters. */
typedef struct PppIpcpPdv {
    u8 pad0[0x28];
    s16 mFlags; /* 0x28: bit 2 = VJ compression agreed */
    u8 pad2A[0x98 - 0x2A];
    s32 mSlhc; /* 0x98 */
} PppIpcpPdv;
typedef struct PppStr {
    u8 mPhase;
    u8 pad1[3];
    u8 mLcp[0x34];   /* 0x04 */
    u8 mPap[0x34];   /* 0x38 */
    u8 mIpcp[0x30];  /* 0x6C: the state byte first */
    PppIpcpPdv *mIpcpPdv; /* 0x9C */
    u8 mChap[0x34];  /* 0xA0 */
    u8 mIpv6cp[0x5C]; /* 0xD4 */
    s16 mLcpIn;      /* 0x130 */
    s16 mPapIn;      /* 0x132 */
    s16 mIpcpIn;     /* 0x134 */
    s16 mChapIn;     /* 0x136 */
    s16 mIpv6cpIn;   /* 0x138 */
    s16 mUnknown;    /* 0x13A */
    u8 pad13C[4];
    s16 mDiscarded;  /* 0x140 */
    s16 mNoMem;      /* 0x142 */
} PppStr;
#define PPP ((PppStr *)PP_ppp_str)

/* Strips a 16-bit field off the front of the frame. */
static inline s32 PppPull16(PppRxFrame **bpp) {
    if (PP_pullup(bpp, PP_tpp_buf, 2) != 2) {
        return -1;
    }
    return PP_get16(PP_tpp_buf);
}

static inline s16 PppPullChar(PppRxFrame **bpp) {
    return PP_pullup(bpp, &PP_tpp_c, 1) != 1 ? -1 : PP_tpp_c;
}

#define PPP_PULLCHAR(bpp)                                                    \
    ((bpp) != NULL && *(bpp) != NULL && (*(bpp))->mLen > 1                   \
         ? ((*(bpp))->mLen--, *(*(bpp))->mData++)                            \
         : PppPullChar(bpp))

/* Puts the address, control and protocol fields in front of the frame. */
static inline PppRxFrame *PppPutHdr(PppRxFrame *bp, u16 proto) {
    u8 *cp;

    bp = (PppRxFrame *)PP_pushdown(bp, 4);
    cp = bp->mData;
    *cp++ = 0xFF;
    *cp++ = 3;
    PP_put16(cp, proto);
    return bp;
}

/* An unknown protocol: send it back in an LCP Protocol-Reject. */
static inline void PppProtoReject(PppStr *ppp, PppRxFrame *bp, u16 proto) {
    PppRxFrame *rbp;

    ppp->mUnknown++;
    if ((rbp = PppPutHdr(bp, proto)) == NULL) {
        ppp->mNoMem++;
        return;
    }
    PppPull16(&rbp);
    PP_fsm_send(ppp->mLcp, 8, 0, rbp);
}

/* NONMATCHING (98%): the original's frame is 16 bytes bigger, it switches on
 * a copy of proto, its PULLCHAR result gets an extsh, and it passes the
 * frame length unextended (lhz) and 0x86DD as li -31011, as if
 * AT_PPP_DlRecv took (u16 len, s16 proto); declaring that costs DlRecv. */
void AT_PPP_Proc(PppRxFrame *bp) {
    PppStr *ppp;
    u16 proto;

    if (bp == NULL) {
        return;
    }
    ppp = PPP;
    if (PPP_pppoeFlag == 0 && bp->mData[0] == 0xFF && bp->mData[1] == 3) {
        PppPull16(&bp);
    }
    proto = PPP_PULLCHAR(&bp);
    if (!(proto & 1)) {
        proto = (proto << 8) | PPP_PULLCHAR(&bp);
    }
    switch (proto) {
    case 0x21:
        if (ppp->mIpcp[0] != 5) {
            ppp->mDiscarded++;
            break;
        }
        AT_PPP_DlRecv(bp->mData, bp->mLen, 0x800);
        break;
    case 0x57:
        if (ppp->mIpv6cp[0] != 5) {
            ppp->mDiscarded++;
            break;
        }
        AT_PPP_DlRecv(bp->mData, bp->mLen, 0x86DD);
        break;
    case 0x2D:
        if (ppp->mIpcp[0] != 5) {
            ppp->mDiscarded++;
            break;
        }
        if (!(ppp->mIpcpPdv->mFlags & 4)) {
            ppp->mDiscarded++;
            break;
        }
        if (PP_slhc_uncompress(ppp->mIpcpPdv->mSlhc, &bp) <= 0) {
            ppp->mDiscarded++;
            break;
        }
        AT_PPP_DlRecv(bp->mData, bp->mLen, 0x800);
        break;
    case 0x2F:
        if (ppp->mIpcp[0] != 5) {
            ppp->mDiscarded++;
            break;
        }
        if (!(ppp->mIpcpPdv->mFlags & 4)) {
            ppp->mDiscarded++;
            break;
        }
        if (PP_slhc_remember(ppp->mIpcpPdv->mSlhc, &bp) <= 0) {
            ppp->mDiscarded++;
            break;
        }
        AT_PPP_DlRecv(bp->mData, bp->mLen, 0x800);
        break;
    case 0xC021:
        ppp->mLcpIn++;
        PP_fsm_proc(ppp->mLcp, bp);
        break;
    case 0xC023:
        if (ppp->mPhase != 2 && ppp->mPhase != 3) {
            ppp->mDiscarded++;
            if (ppp->mPhase == 0) {
                lcp_opening(ppp->mLcp);
            }
            break;
        }
        ppp->mPapIn++;
        PP_pap_proc(ppp->mPap, bp);
        break;
    case 0xC223:
        if (ppp->mPhase != 2 && ppp->mPhase != 3) {
            ppp->mDiscarded++;
            if (ppp->mPhase == 0) {
                lcp_opening(ppp->mLcp);
            }
            break;
        }
        ppp->mChapIn++;
        PP_chap_proc(ppp->mChap, bp);
        break;
    case 0x8021:
        if (ppp->mPhase != 3) {
            ppp->mDiscarded++;
            break;
        }
        ppp->mIpcpIn++;
        PP_fsm_proc(ppp->mIpcp, bp);
        break;
    case 0x8057:
        if (ppp->mPhase != 3) {
            ppp->mDiscarded++;
            break;
        }
        if (PPP_iptype != 6 && PPP_iptype != 0) {
            PppProtoReject(ppp, bp, proto);
            break;
        }
        ppp->mIpv6cpIn++;
        PP_fsm_proc(ppp->mIpv6cp, bp);
        break;
    default:
        PppProtoReject(ppp, bp, proto);
        break;
    }
}


/* The PPP session's receive side (AT_PppDlParam): the session id, the two
 * protocols bound to it, and its receive buffers with their busy flags. */
typedef struct PppRxBind {
    s16 mUsed;
    u16 mProto;
} PppRxBind;

typedef struct PppRxSide {
    s16 mId;
    PppRxBind mBinds[2];   /* 0x02 */
    u8 unkA[2];
    s16 *mBusy;            /* 0x0C */
    u8 *mBufs;             /* 0x10 */
    s16 mBufSize;          /* 0x14 */
    s16 mBufCount;         /* 0x16 */
} PppRxSide;

#define PPP_RX (*(PppRxSide *)AT_PppDlParam)


/* Passes a received frame up to the protocol bound for it: copies it
 * into a free receive buffer (cut to the buffer's size). */
s32 AT_PPP_DlRecv(u8 *data, s16 len, u16 proto) {
    s16 *busy;
    u8 *buf;
    s16 i;
    s16 k;
    s16 n;
    s16 *size;

    for (i = 0; i < 2; i++) {
        if (PPP_RX.mBinds[i].mUsed != 0 && PPP_RX.mBinds[i].mProto == proto) {
            k = i;
            break;
        }
    }
    if (i >= 2) {
        return 0;
    }
    busy = PPP_RX.mBusy;
    buf = PPP_RX.mBufs;
    size = &PPP_RX.mBufSize;
    for (i = 0; i < PPP_RX.mBufCount; buf += *size, i++, busy++) {
        if (*busy == 0) {
            *busy = 1;
            if (len < *size) {
                n = len;
            } else {
                n = *size;
            }
            AT_memcpy(buf, data, n);
            dl_receiver(buf, n, PPP_RX.mId, k, PPP_RX.mBinds[k].mProto);
            return 0;
        }
    }
    return 0;
}



s32 pp_init(void) {
    u8 *g = PP_ppp_str;
    u8 *p = PP_ppp_str;
    s32 unused[2];

    recvRp = 0;
    AT_memset(p, 0, 0x144);
    p[0] = 0;
    PP_lcp_init(g);
    PP_pap_init(g);
    PP_chap_init(g);
    PP_ipcp_init(g);
    PP_ipv6cp_init(g);
    if (p[0] == 0) {
        p[0] = 1;
    }
    PP_fsm_start(p + 4);
    return 0;
}



/* The PPP line's up (0x82) and down (0x81) events. */
s32 ppp_iostatus(s16 ev) {
    u8 *g = PP_ppp_str;

    switch (ev) {
    case 0x82:
        if (g[0] == 0) {
            g[0] = 1;
        }
        PP_fsm_start(g + 4);
        return 0;
    case 0x81:
        PP_fsm_down(g + 4);
        g[0] = 0;
        return 0;
    default:
        return -1;
    }
}



s16 ppp_send(s32 arg0, s16 arg1) {
    s32 sp40;
    s32 var_r6;
    s16 temp_r3_6;
    s16 temp_r3_7;
    u8 **temp_r3;
    u8 **temp_r3_2;
    u8 **temp_r3_3;
    u8 *temp_r3_4;
    u8 *temp_r3_5;
    u8 *temp_r3_8;

    var_r6 = 0x21;
    sp40 = arg0;
    if (arg1 == -0x7923) {
        if ((u8) FIELD(PP_ppp_str, u8 *, 0xD4) != 5) {
            FIELD(PP_ppp_str, s16 *, 0x122) += 1;
            return -1;
        }
        if ((u8) FIELD(PP_ppp_str, u8 *, 0) == 0) {
            FIELD(PP_ppp_str, s16 *, 0x122) += 1;
            return -1;
        }
        temp_r3_3 = PP_pushdown(4);
        temp_r3_4 = *temp_r3_3;
        FIELD(temp_r3_4, u8 *, 0) = 0xFF;
        FIELD(temp_r3_4, s8 *, 1) = 3;
        PP_put16(temp_r3_4 + 2, 0x57);
        if (temp_r3_3 == NULL) {
            FIELD(PP_ppp_str, s16 *, 0x124) += 1;
            return -1;
        }
        return ppp_raw((PppRxFrame *)(temp_r3_3));
    }
    if ((u8) FIELD(PP_ppp_str, u8 *, 0x6C) != 5) {
        FIELD(PP_ppp_str, s16 *, 0x122) += 1;
        return -1;
    }
    if ((u32) arg1 == -0x7923U) {
        if ((u8) FIELD(PP_ppp_str, u8 *, 0) == 0) {
            FIELD(PP_ppp_str, s16 *, 0x122) += 1;
            return -1;
        }
        temp_r3_2 = PP_pushdown(4);
        temp_r3_5 = *temp_r3_2;
        FIELD(temp_r3_5, u8 *, 0) = 0xFF;
        FIELD(temp_r3_5, s8 *, 1) = 3;
        PP_put16(temp_r3_5 + 2, 0x57);
        if (temp_r3_2 == NULL) {
            FIELD(PP_ppp_str, s16 *, 0x124) += 1;
            return -1;
        }
        return ppp_raw((PppRxFrame *)(temp_r3_2));
    }
    if (ppp_open_mode & 2) {
        if (FIELD(FIELD(PP_ppp_str, u8 **, 0x9C), s16 *, 0x28) & 4) {
            temp_r3_6 = PP_slhc_compress(FIELD(FIELD(PP_ppp_str, u8 **, 0x9C), s32 *, 0x98), &sp40, FIELD(FIELD(PP_ppp_str, u8 **, 0x9C), u8 *, 0x84));
            switch (temp_r3_6) {                    /* switch 1; irregular */
            case 0x40:                              /* switch 1 */
                var_r6 = 0x21;
                goto block_39;
            case 0x80:                              /* switch 1 */
                var_r6 = 0x2D;
                goto block_39;
            case 0x70:                              /* switch 1 */
                var_r6 = 0x2F;
                goto block_39;
            default:                                /* switch 1 */
                FIELD(PP_ppp_str, s16 *, 0x122) += 1;
                return -1;
            }
        } else {
            goto block_39;
        }
    } else if (FIELD(FIELD(PP_ppp_str, u8 **, 0x9C), s16 *, 0x74) & 4) {
        temp_r3_7 = PP_slhc_compress(FIELD(FIELD(PP_ppp_str, u8 **, 0x9C), s32 *, 0x98), &sp40, FIELD(FIELD(PP_ppp_str, u8 **, 0x9C), u8 *, 0x84));
        switch (temp_r3_7) {                        /* switch 2; irregular */
        case 0x40:                                  /* switch 2 */
            var_r6 = 0x21;
            goto block_39;
        case 0x80:                                  /* switch 2 */
            var_r6 = 0x2D;
            goto block_39;
        case 0x70:                                  /* switch 2 */
            var_r6 = 0x2F;
            goto block_39;
        default:                                    /* switch 2 */
            FIELD(PP_ppp_str, s16 *, 0x122) += 1;
            return -1;
        }
    } else {
block_39:
        if ((u8) FIELD(PP_ppp_str, u8 *, 0) == 0) {
            FIELD(PP_ppp_str, s16 *, 0x122) += 1;
            return -1;
        }
        temp_r3 = PP_pushdown(sp40, 4);
        temp_r3_8 = *temp_r3;
        FIELD(temp_r3_8, u8 *, 0) = 0xFF;
        FIELD(temp_r3_8, s8 *, 1) = 3;
        PP_put16(temp_r3_8 + 2, var_r6);
        if (temp_r3 == NULL) {
            FIELD(PP_ppp_str, s16 *, 0x124) += 1;
            return -1;
        }
        return ppp_raw((PppRxFrame *)(temp_r3));
    }
}



s16 ppp_output(s32 arg2, s32 arg3) {
    u8 **temp_r3;
    u8 *temp_r3_2;

    if ((u8) FIELD(PP_ppp_str, u8 *, 0) == 0) {
        FIELD(PP_ppp_str, s16 *, 0x122) += 1;
        return -1;
    }
    temp_r3 = PP_pushdown(arg3, 4);
    temp_r3_2 = *temp_r3;
    FIELD(temp_r3_2, u8 *, 0) = 0xFF;
    FIELD(temp_r3_2, s8 *, 1) = 3;
    PP_put16(temp_r3_2 + 2, arg2);
    if (temp_r3 == NULL) {
        FIELD(PP_ppp_str, s16 *, 0x124) += 1;
        return -1;
    }
    return ppp_raw((PppRxFrame *)(temp_r3));
}


/* The next byte of a frame chain, or -1 at its end. */
static inline s16 PppNextByte(PppRxFrame **pf) {
    s32 more = 0;
    s32 ok = 0;

    if (pf != NULL && *pf != NULL) {
        ok = 1;
    }
    if (ok && (*pf)->mLen > 1) {
        more = 1;
    }
    if (more) {
        (*pf)->mLen--;
        return *(*pf)->mData++;
    }
    if (PP_pullup(pf, &PP_tpp_c, 1) != 1) {
        return -1;
    }
    return PP_tpp_c;
}

/* Puts byte b at p, escaped if the async map (or HDLC) asks for it. */
#define PPP_PUT(p, b, accm)                                                \
    if (((b) < 0x20 && ((accm) & (1 << (b)))) || (b) == 0x7D || (b) == 0x7E) { \
        (p)[0] = 0x7D;                                                     \
        (p)[1] = (b) ^ 0x20;                                               \
        (p) += 2;                                                          \
    } else {                                                               \
        *(p)++ = (b);                                                      \
    }


/* Sends a PPP frame: over PPPoE as it is, else HDLC-framed (with the
 * negotiated address/control and protocol field compression, the async
 * control character map and the FCS) to the serial port. */
s16 ppp_raw(PppRxFrame *frame) {
    u8 a0;
    u8 *cfg;
    u8 a1;
    u8 *lcp;
    u16 fcs;
    s32 accm;
    s32 hdr;
    u32 proto;
    s32 pfc;
    s32 isLcp;
    s32 full;
    s32 acfc;
    s32 n;
    u8 *d;
    PppRxPool *pool;
    PppRxFrame *out;
    u8 *p;
    s32 c;

    fcs = 0xFFFF;
    accm = -1;
    hdr = 4;
    cfg = PP_ppp_str;
    lcp = FIELD(cfg, u8 **, 0x34);
    FIELD(cfg, s32 *, 0x110) += (u16)PP_len_p(frame) + 2;
    if (frame == NULL || frame->mLen < 4) {
        FIELD(cfg, s16 *, 0x122) += 1;
        return -1;
    }
    d = frame->mData;
    a0 = d[0];
    a1 = d[1];
    proto = PP_get16(d + 2);
    isLcp = (u16)proto == 0xC021;
    if ((u16)proto != 0xC021 && (FIELD(lcp, s16 *, 0x50) & 4)) {
        accm = FIELD(lcp, s32 *, 0x54);
    }
    full = 1;
    pfc = 1;
    if (!isLcp && (FIELD(lcp, s16 *, 0x50) & 0x80)) {
        pfc = 0;
    }
    if (!pfc && (u16)proto < 0xFF) {
        full = 0;
    }
    if (!full) {
        hdr = 3;
    }
    if ((s16)PPP_pppoeFlag != 0) {
        acfc = 0;
    } else {
        n = 1;
        if (!isLcp && (FIELD(lcp, s16 *, 0x50) & 0x100)) {
            n = 0;
        }
        acfc = n;
    }
    if (!acfc) {
        hdr -= 2;
    }
    n = 4 - hdr;
    frame->mLen -= n;
    frame->mData += n;
    d = frame->mData;
    if (acfc) {
        d[0] = a0;
        d[1] = a1;
        d += 2;
    }
    if (full) {
        *d++ = (u16)proto >> 8;
    }
    *d = proto;
    pool = (PppRxPool *)AT_PppMbufParam;
    out = pool->mTx;
    out->mData = (u8 *)out + ((pool->mHdrSize + 3) & ~3);
    p = out->mData;
    if ((s16)PPP_pppoeFlag != 0) {
        AT_memcpy(p + 0x14, frame->mData, frame->mLen);
        out->mLen = frame->mLen;
    } else {
        *p++ = 0x7E;
        FIELD(cfg, s32 *, 0x114) += 1;
        while ((c = PppNextByte(&frame)) != -1) {
            fcs = (fcs >> 8) ^ PP_fcstab[(fcs ^ c) & 0xFF];
            PPP_PUT(p, c, accm)
        }
        fcs ^= 0xFFFF;
        c = fcs & 0xFF;
        PPP_PUT(p, c, accm)
        c = fcs >> 8;
        PPP_PUT(p, c, accm)
        *p = 0x7E;
        out->mLen = p + 1 - out->mData;
    }
    if ((s16)PPP_ConnectionStatus == 7 || (s16)PPP_ConnectionStatus == 0) {
        return 0;
    }
    AT_GetCurrentMiliSec(&ppp_interval_time);
    return PP_ComWrite(out->mLen, out->mData);
}
