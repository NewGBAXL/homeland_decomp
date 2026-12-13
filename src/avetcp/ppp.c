/* AVE-TCP: ppp (m2c draft; see docs/avetcp.md).
 * NONMATCHING: m2c draft. */
#include "avetcp/avetcp.h"

/* still largely m2c output: fields are reached by offset */
#define FIELD(expr, type_ptr, offset) (((type_ptr)(expr))[(offset) / sizeof(*(type_ptr)0)])
#define FIELD_B(expr, type_ptr, offset) (*(type_ptr)((s8*)(expr) + (offset)))

/* A PPP frame (lbl_804D8BB0 while receiving) and the buffer pool. */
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

extern s16 lbl_804D8B50;
extern s16 lbl_804D8B52;
extern s16 lbl_804D8B60;
extern s32 (*lbl_804D8B64)(s32, s32); // a callback
extern s32 lbl_804D8B68;
extern s32 lbl_804D8BBC;
extern u16 lbl_804D8BC0;
extern u8 * lbl_804D8BB0;
extern u8 * lbl_804D8BB4;
extern u8 * lbl_804D8BB8;
extern u8 lbl_80175F90[];
extern u8 lbl_804A0820[];
extern u8 lbl_804A0AF8[];
extern u8 lbl_804A0C90[];
extern u8 lbl_804A1FE8[];
extern u8 lbl_804A1FF8[];
extern u8 lbl_804D8B6C[4];
extern u8 lbl_804D8BA8;
extern u8 lbl_804D8BAC;

u16 PP_ComLineSence();
s32 PP_ComRead();
s16 PP_ComWrite();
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
void AT_PPP_Proc(u8 **arg0);
s32 AT_PPP_DlRecv(u8 *data, s16 len, u16 proto);
s32 pp_init(void);
s32 ppp_iostatus(s16 arg0);
s16 ppp_send(s32 arg0, s16 arg1);
s16 ppp_output(s32 arg2, s32 arg3);
s16 ppp_raw(PppRxFrame *frame);

/* Polls for received PPP data: over PPPoE whole frames, else HDLC-framed
 * bytes (0x7E flags, 0x7D escapes, CRC-16 FCS) from the serial port.
 * Returns 1 when it has passed a frame up. */
s32 AT_PPP_Recv(void) {
    u8 *rx = lbl_804A1FF8;
    u16 n;
    PppRxPool *pool;
    u16 proto;
    u8 *d;
    u8 c;
    u32 m;
    u16 *lp;

    if ((s16)lbl_804D8B60 == 0xA) {
        if (WaitStringConnect(0x7FFF) == 0) {
            lbl_804D8B60 = 1;
        }
        return 0;
    }
    if ((s16)lbl_804D8B50 != 0) {
        pool = (PppRxPool *)lbl_804A0C90;
        do {
            m = pool->mMem;
            lbl_804D8BB0 = (u8 *)m;
            ((PppRxFrame *)lbl_804D8BB0)->mData = (u8 *)(m + ((pool->mHdrSize + 0x83) & ~3));
            ((PppRxFrame *)lbl_804D8BB0)->mLen = 0;
            if (PP_ComRead(0x5D6, ((PppRxFrame *)lbl_804D8BB0)->mData, &((PppRxFrame *)lbl_804D8BB0)->mLen, m) != 0 ||
                ((PppRxFrame *)lbl_804D8BB0)->mLen < 1) {
                break;
            }
            AT_GetCurrentMiliSec(lbl_804D8B6C);
            d = ((PppRxFrame *)lbl_804D8BB0)->mData;
            proto = d[0];
            if (!(proto & 1)) {
                proto = proto << 8 | d[1];
            }
            AT_PPP_Proc((u8 **)lbl_804D8BB0);
        } while (proto == 0x21 || proto == 0x2D || proto == 0x2F);
        if ((s16)lbl_804D8B60 == 4 && PP_ComLineSence() == 0) {
            lbl_804D8B60 = 5;
        }
        return 0;
    }
    if (lbl_804D8BB4 == NULL) {
        lbl_804D8BB4 = rx;
        lbl_804D8BB0 = NULL;
        lbl_804D8BC0 = 0xFFFF;
        lbl_804D8BBC = 0;
        lbl_804D8BB8 = rx;
    }
    pool = (PppRxPool *)lbl_804A0C90;
    for (;;) {
        if (lbl_804D8BB4 == lbl_804D8BB8) {
            if (PP_ComRead(0x200, rx, &n) != 0 || n < 1) {
                break;
            }
            lbl_804D8BB4 = rx;
            lbl_804D8BB8 = rx + n;
        }
        c = *lbl_804D8BB4++;
        if (c == 0x7E) {
            if (lbl_804D8BB0 != NULL && ((PppRxFrame *)lbl_804D8BB0)->mLen < 0x800 && lbl_804D8BC0 == 0xF0B8) {
                PP_trim_mbuf(&lbl_804D8BB0, PP_len_p() - 2);
                AT_GetCurrentMiliSec(lbl_804D8B6C);
                AT_PPP_Proc((u8 **)lbl_804D8BB0);
                lbl_804D8BB0 = NULL;
                return 1;
            }
            lbl_804D8BB0 = NULL;
        } else if (c == 0x7D) {
            lbl_804D8BBC |= 1;
        } else {
            if (lbl_804D8BB0 == NULL) {
                m = pool->mMem;
                lbl_804D8BB0 = (u8 *)m;
                ((PppRxFrame *)lbl_804D8BB0)->mData = (u8 *)(m + ((pool->mHdrSize + 0x83) & ~3));
                ((PppRxFrame *)lbl_804D8BB0)->mLen = 0;
                lbl_804D8BBC = 0;
                lbl_804D8BC0 = 0xFFFF;
            }
            if (lbl_804D8BBC & 1) {
                lbl_804D8BBC &= ~1;
                c ^= 0x20;
            }
            lp = &((PppRxFrame *)lbl_804D8BB0)->mLen;
            if (*lp < 0x800) {
                ((PppRxFrame *)lbl_804D8BB0)->mData[(*lp)++] = c;
                lbl_804D8BC0 = (lbl_804D8BC0 >> 8) ^ ((u16 *)lbl_80175F90)[(lbl_804D8BC0 ^ c) & 0xFF];
            }
        }
    }
    if ((u16)(lbl_804D8B60 - 3) <= 1 && PP_ComLineSence() == 0) {
        if (lbl_804D8B64 != NULL && (s16)lbl_804D8B60 == 4) {
            AT_SignalSemaphore(*(u32 *)lbl_804A1FE8);
            lbl_804D8B64(-1, 0);
            AT_WaitSemaphore(*(u32 *)lbl_804A1FE8);
        }
        lbl_804D8B60 = 5;
    }
    return 0;
}



void AT_PPP_Proc(u8 **arg0) {
    u8 **sp30;
    u8 **sp8;
    s32 var_r3;
    s32 var_r3_2;
    s32 var_r4;
    s32 var_r4_2;
    u16 var_r30;
    u8 **temp_r3_4;
    u8 **temp_r3_6;
    u8 *temp_r3;
    u8 *temp_r3_2;
    u8 *temp_r3_3;
    u8 *temp_r3_5;
    u8 *temp_r3_7;
    u8 var_r0;
    u8 var_r3_3;

    sp8 = arg0;
    if (sp8 != NULL) {
        if ((s16) lbl_804D8B50 == 0) {
            temp_r3 = FIELD(sp8, u8 **, 0);
            if (((u8) FIELD(temp_r3, u8 *, 0) == 0xFF) && ((u8) FIELD(temp_r3, u8 *, 1) == 3) && (PP_pullup(&sp8, &lbl_804D8BA8, 2) == 2)) {
                PP_get16(&lbl_804D8BA8);
            }
        }
        var_r4 = 0;
        var_r3 = 0;
        if ((&sp8 != NULL) && (sp8 != NULL)) {
            var_r3 = 1;
        }
        if ((var_r3 != 0) && ((u16) FIELD(sp8, u16 *, 4) > 1U)) {
            var_r4 = 1;
        }
        if (var_r4 != 0) {
            FIELD(sp8, u16 *, 4) = (u16) (FIELD(sp8, u16 *, 4) - 1);
            temp_r3_2 = FIELD(sp8, u8 **, 0);
            FIELD(sp8, u8 **, 0) = temp_r3_2 + 1;
            var_r0 = *temp_r3_2;
        } else if (PP_pullup(&sp8, &lbl_804D8BAC, 1) != 1) {
            var_r0 = -1U;
        } else {
            var_r0 = (u8) (s16) lbl_804D8BAC;
        }
        var_r30 = (u16) var_r0;
        if (!(var_r0 & 1)) {
            var_r4_2 = 0;
            var_r3_2 = 0;
            if ((&sp8 != NULL) && (sp8 != NULL)) {
                var_r3_2 = 1;
            }
            if ((var_r3_2 != 0) && ((u16) FIELD(sp8, u16 *, 4) > 1U)) {
                var_r4_2 = 1;
            }
            if (var_r4_2 != 0) {
                FIELD(sp8, u16 *, 4) = (u16) (FIELD(sp8, u16 *, 4) - 1);
                temp_r3_3 = FIELD(sp8, u8 **, 0);
                FIELD(sp8, u8 **, 0) = temp_r3_3 + 1;
                var_r3_3 = *temp_r3_3;
            } else if (PP_pullup(&sp8, &lbl_804D8BAC, 1) != 1) {
                var_r3_3 = -1U;
            } else {
                var_r3_3 = (u8) (s16) lbl_804D8BAC;
            }
            var_r30 = (var_r30 << 8) | var_r3_3;
        }
        switch ((s32) var_r30) {                    /* irregular */
        case 0x21:
            if ((u8) FIELD(lbl_804A0820, u8 *, 0x6C) != 5) {
                FIELD(lbl_804A0820, s16 *, 0x140) = (s16) (FIELD(lbl_804A0820, s16 *, 0x140) + 1);
                return;
            }
            AT_PPP_DlRecv(FIELD(sp8, u8 **, 0), (s16)(FIELD(sp8, u16 *, 4)), (u16)(0x800));
            return;
        case 0x57:
            if ((u8) FIELD(lbl_804A0820, u8 *, 0xD4) != 5) {
                FIELD(lbl_804A0820, s16 *, 0x140) = (s16) (FIELD(lbl_804A0820, s16 *, 0x140) + 1);
                return;
            }
            AT_PPP_DlRecv(FIELD(sp8, u8 **, 0), (s16)(FIELD(sp8, u16 *, 4)), (u16)(-0x7923));
            return;
        case 0x2D:
            if ((u8) FIELD(lbl_804A0820, u8 *, 0x6C) != 5) {
                FIELD(lbl_804A0820, s16 *, 0x140) += 1;
                return;
            }
            if (!(FIELD(FIELD(lbl_804A0820, u8 **, 0x9C), s16 *, 0x28) & 4)) {
                FIELD(lbl_804A0820, s16 *, 0x140) += 1;
                return;
            }
            if (PP_slhc_uncompress(FIELD(FIELD(lbl_804A0820, u8 **, 0x9C), s32 *, 0x98), &sp8) <= 0) {
                FIELD(lbl_804A0820, s16 *, 0x140) += 1;
                return;
            }
            AT_PPP_DlRecv(FIELD(sp8, u8 **, 0), (s16)(FIELD(sp8, u16 *, 4)), (u16)(0x800));
            return;
        case 0x2F:
            if ((u8) FIELD(lbl_804A0820, u8 *, 0x6C) != 5) {
                FIELD(lbl_804A0820, s16 *, 0x140) += 1;
                return;
            }
            if (!(FIELD(FIELD(lbl_804A0820, u8 **, 0x9C), s16 *, 0x28) & 4)) {
                FIELD(lbl_804A0820, s16 *, 0x140) += 1;
                return;
            }
            if (PP_slhc_remember(FIELD(FIELD(lbl_804A0820, u8 **, 0x9C), s32 *, 0x98), &sp8) <= 0) {
                FIELD(lbl_804A0820, s16 *, 0x140) += 1;
                return;
            }
            AT_PPP_DlRecv(FIELD(sp8, u8 **, 0), (s16)(FIELD(sp8, u16 *, 4)), (u16)(0x800));
            return;
        case 0xC021:
            FIELD(lbl_804A0820, s16 *, 0x130) = (s16) (FIELD(lbl_804A0820, s16 *, 0x130) + 1);
            PP_fsm_proc(lbl_804A0820 + 4, sp8);
            return;
        case 0xC023:
            if (((u8) FIELD(lbl_804A0820, u8 *, 0) != 2) && ((u8) FIELD(lbl_804A0820, u8 *, 0) != 3)) {
                FIELD(lbl_804A0820, s16 *, 0x140) += 1;
                if ((u8) FIELD(lbl_804A0820, u8 *, 0) == 0) {
                    lcp_opening(lbl_804A0820 + 4);
                    return;
                }
            } else {
                FIELD(lbl_804A0820, s16 *, 0x132) = (s16) (FIELD(lbl_804A0820, s16 *, 0x132) + 1);
                PP_pap_proc(lbl_804A0820 + 0x38, sp8);
                return;
            }
            break;
        case 0xC223:
            if (((u8) FIELD(lbl_804A0820, u8 *, 0) != 2) && ((u8) FIELD(lbl_804A0820, u8 *, 0) != 3)) {
                FIELD(lbl_804A0820, s16 *, 0x140) += 1;
                if ((u8) FIELD(lbl_804A0820, u8 *, 0) == 0) {
                    lcp_opening(lbl_804A0820 + 4);
                    return;
                }
            } else {
                FIELD(lbl_804A0820, s16 *, 0x136) = (s16) (FIELD(lbl_804A0820, s16 *, 0x136) + 1);
                PP_chap_proc(lbl_804A0820 + 0xA0, sp8);
                return;
            }
            break;
        case 0x8021:
            if ((u8) FIELD(lbl_804A0820, u8 *, 0) != 3) {
                FIELD(lbl_804A0820, s16 *, 0x140) += 1;
                return;
            }
            FIELD(lbl_804A0820, s16 *, 0x134) += 1;
            PP_fsm_proc(lbl_804A0820 + 0x6C, sp8);
            return;
        case 0x8057:
            if ((u8) FIELD(lbl_804A0820, u8 *, 0) != 3) {
                FIELD(lbl_804A0820, s16 *, 0x140) += 1;
                return;
            }
            if (((s16) lbl_804D8B52 != 6) && ((s16) lbl_804D8B52 != 0)) {
                FIELD(lbl_804A0820, s16 *, 0x13A) += 1;
                temp_r3_4 = PP_pushdown(sp8, 4);
                temp_r3_5 = *temp_r3_4;
                FIELD(temp_r3_5, u8 *, 0) = 0xFF;
                FIELD(temp_r3_5, s8 *, 1) = 3;
                PP_put16(temp_r3_5 + 2, var_r30);
                sp30 = temp_r3_4;
                if (temp_r3_4 == NULL) {
                    FIELD(lbl_804A0820, s16 *, 0x142) += 1;
                    return;
                }
                if (PP_pullup(&sp30, &lbl_804D8BA8, 2) == 2) {
                    PP_get16(&lbl_804D8BA8);
                }
                PP_fsm_send(lbl_804A0820 + 4, 8, 0, sp30);
                return;
            }
            FIELD(lbl_804A0820, s16 *, 0x138) += 1;
            PP_fsm_proc(lbl_804A0820 + 0xD4, sp8);
            return;
        default:
            FIELD(lbl_804A0820, s16 *, 0x13A) += 1;
            temp_r3_6 = PP_pushdown(sp8, 4);
            temp_r3_7 = *temp_r3_6;
            FIELD(temp_r3_7, u8 *, 0) = 0xFF;
            FIELD(temp_r3_7, s8 *, 1) = 3;
            PP_put16(temp_r3_7 + 2, var_r30);
            sp30 = temp_r3_6;
            if (temp_r3_6 == NULL) {
                FIELD(lbl_804A0820, s16 *, 0x142) += 1;
                return;
            }
            if (PP_pullup(&sp30, &lbl_804D8BA8, 2) == 2) {
                PP_get16(&lbl_804D8BA8);
            }
            PP_fsm_send(lbl_804A0820 + 4, 8, 0, sp30);
            break;
        }
    }
}


/* The PPP session's receive side (lbl_804A0AF8): the session id, the two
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

#define PPP_RX (*(PppRxSide *)lbl_804A0AF8)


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
    u8 *g = lbl_804A0820;
    u8 *p = lbl_804A0820;
    s32 unused[2];

    lbl_804D8BB4 = 0;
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
    u8 *g = lbl_804A0820;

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
        if ((u8) FIELD(lbl_804A0820, u8 *, 0xD4) != 5) {
            FIELD(lbl_804A0820, s16 *, 0x122) += 1;
            return -1;
        }
        if ((u8) FIELD(lbl_804A0820, u8 *, 0) == 0) {
            FIELD(lbl_804A0820, s16 *, 0x122) += 1;
            return -1;
        }
        temp_r3_3 = PP_pushdown(4);
        temp_r3_4 = *temp_r3_3;
        FIELD(temp_r3_4, u8 *, 0) = 0xFF;
        FIELD(temp_r3_4, s8 *, 1) = 3;
        PP_put16(temp_r3_4 + 2, 0x57);
        if (temp_r3_3 == NULL) {
            FIELD(lbl_804A0820, s16 *, 0x124) += 1;
            return -1;
        }
        return ppp_raw((PppRxFrame *)(temp_r3_3));
    }
    if ((u8) FIELD(lbl_804A0820, u8 *, 0x6C) != 5) {
        FIELD(lbl_804A0820, s16 *, 0x122) += 1;
        return -1;
    }
    if ((u32) arg1 == -0x7923U) {
        if ((u8) FIELD(lbl_804A0820, u8 *, 0) == 0) {
            FIELD(lbl_804A0820, s16 *, 0x122) += 1;
            return -1;
        }
        temp_r3_2 = PP_pushdown(4);
        temp_r3_5 = *temp_r3_2;
        FIELD(temp_r3_5, u8 *, 0) = 0xFF;
        FIELD(temp_r3_5, s8 *, 1) = 3;
        PP_put16(temp_r3_5 + 2, 0x57);
        if (temp_r3_2 == NULL) {
            FIELD(lbl_804A0820, s16 *, 0x124) += 1;
            return -1;
        }
        return ppp_raw((PppRxFrame *)(temp_r3_2));
    }
    if (lbl_804D8B68 & 2) {
        if (FIELD(FIELD(lbl_804A0820, u8 **, 0x9C), s16 *, 0x28) & 4) {
            temp_r3_6 = PP_slhc_compress(FIELD(FIELD(lbl_804A0820, u8 **, 0x9C), s32 *, 0x98), &sp40, FIELD(FIELD(lbl_804A0820, u8 **, 0x9C), u8 *, 0x84));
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
                FIELD(lbl_804A0820, s16 *, 0x122) += 1;
                return -1;
            }
        } else {
            goto block_39;
        }
    } else if (FIELD(FIELD(lbl_804A0820, u8 **, 0x9C), s16 *, 0x74) & 4) {
        temp_r3_7 = PP_slhc_compress(FIELD(FIELD(lbl_804A0820, u8 **, 0x9C), s32 *, 0x98), &sp40, FIELD(FIELD(lbl_804A0820, u8 **, 0x9C), u8 *, 0x84));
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
            FIELD(lbl_804A0820, s16 *, 0x122) += 1;
            return -1;
        }
    } else {
block_39:
        if ((u8) FIELD(lbl_804A0820, u8 *, 0) == 0) {
            FIELD(lbl_804A0820, s16 *, 0x122) += 1;
            return -1;
        }
        temp_r3 = PP_pushdown(sp40, 4);
        temp_r3_8 = *temp_r3;
        FIELD(temp_r3_8, u8 *, 0) = 0xFF;
        FIELD(temp_r3_8, s8 *, 1) = 3;
        PP_put16(temp_r3_8 + 2, var_r6);
        if (temp_r3 == NULL) {
            FIELD(lbl_804A0820, s16 *, 0x124) += 1;
            return -1;
        }
        return ppp_raw((PppRxFrame *)(temp_r3));
    }
}



s16 ppp_output(s32 arg2, s32 arg3) {
    u8 **temp_r3;
    u8 *temp_r3_2;

    if ((u8) FIELD(lbl_804A0820, u8 *, 0) == 0) {
        FIELD(lbl_804A0820, s16 *, 0x122) += 1;
        return -1;
    }
    temp_r3 = PP_pushdown(arg3, 4);
    temp_r3_2 = *temp_r3;
    FIELD(temp_r3_2, u8 *, 0) = 0xFF;
    FIELD(temp_r3_2, s8 *, 1) = 3;
    PP_put16(temp_r3_2 + 2, arg2);
    if (temp_r3 == NULL) {
        FIELD(lbl_804A0820, s16 *, 0x124) += 1;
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
    if (PP_pullup(pf, &lbl_804D8BAC, 1) != 1) {
        return -1;
    }
    return lbl_804D8BAC;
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
    cfg = lbl_804A0820;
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
    if ((s16)lbl_804D8B50 != 0) {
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
    pool = (PppRxPool *)lbl_804A0C90;
    out = pool->mTx;
    out->mData = (u8 *)out + ((pool->mHdrSize + 3) & ~3);
    p = out->mData;
    if ((s16)lbl_804D8B50 != 0) {
        AT_memcpy(p + 0x14, frame->mData, frame->mLen);
        out->mLen = frame->mLen;
    } else {
        *p++ = 0x7E;
        FIELD(cfg, s32 *, 0x114) += 1;
        while ((c = PppNextByte(&frame)) != -1) {
            fcs = (fcs >> 8) ^ ((u16 *)lbl_80175F90)[(fcs ^ c) & 0xFF];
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
    if ((s16)lbl_804D8B60 == 7 || (s16)lbl_804D8B60 == 0) {
        return 0;
    }
    AT_GetCurrentMiliSec(lbl_804D8B6C);
    return PP_ComWrite(out->mLen, out->mData);
}
