/* AVE-TCP: ppp_tcp (m2c draft; see docs/avetcp.md).
 * NONMATCHING: m2c draft. */
#include "avetcp/avetcp.h"

/* The saved TCP/IP headers (0x84 bytes), copied as one struct. */
typedef struct VjSave {
    u32 w[0x21];
} VjSave;

/* still largely m2c output: fields are reached by offset */
#define FIELD(expr, type_ptr, offset) (((type_ptr)(expr))[(offset) / sizeof(*(type_ptr)0)])
#define FIELD_B(expr, type_ptr, offset) (*(type_ptr)((s8*)(expr) + (offset)))

extern s16 PPP_Executing;
extern s16 PPP_CloseRequest;
extern s16 PPP_OpenRequest;
extern s32 Timer_list_top;
extern u8 lbl_804A0E20[];
extern u8 AT_PppTaskParam[];

s32 AT_PPP_TASK_UnAssign();
s32 AT_PPP_TASK_Assign();
s32 AT_GetCurrentMiliSec();
s32 AT_SignalSemaphore();
s32 AT_WaitSemaphore();
s32 AT_WaitTaskWithMiliSec();
s32 AT_memcmp();
s32 ppp_close_sub();
s32 ppp_open_sub();
u16 PP_cksum();
s32 PP_ntohip();
s8 ** PP_htonip();
s8 ** PP_pushdown();
u16 PP_pullup();
u16 PP_len_p();
u8 * PP_put16();
s32 AT_PPP_Recv();

s32 PP_slhc_compress(u8 *arg0, s8 ***arg1, s16 arg2);
void PP_slhc_free(u32 arg0);
s32 *PP_slhc_init(s16 arg0, s16 arg1);
void AT_PPP_TASK_Term(void);
s32 AT_PPP_TASK_Init(void);
s32 PP_TimerDriverInitialize(void);
void AT_PppTimerTaskFunc(void);
void PP_timerproc(void);
void PP_set_timer(u8 *arg0, s32 arg1);
void PP_stop_timer(u8 *arg0);
void PP_start_timer(u8 *arg0);
u32 PP_ntohtcp(u8 *arg0, u8 *arg1);
u16 **PP_htontcp(u8 *arg0, s32 arg1, u8 *arg2);

/* VJ compression state (RFC 1144's struct slcompress). */
typedef struct VjCstate {
    /* 0x00 */ u8 mId;
    /* 0x04 */ struct VjCstate* mNext;
    /* 0x08 */ u8 unk8[0x84];
} VjCstate;

typedef struct VjComp {
    /* 0x000 */ VjCstate* mTstate; /* the send states (a ring) */
    /* 0x004 */ VjCstate* mRstate; /* the receive states */
    /* 0x008 */ u8 mTslotLimit;
    /* 0x009 */ u8 mRslotLimit;
    /* 0x00A */ u8 mLastRecv;
    /* 0x00B */ u8 mLastXmit;
    /* 0x00C */ u8 mFlags;
    /* 0x00D */ u8 unkD[0x2B];
    /* 0x038 */ VjCstate mRstates[16];
    /* 0x8F8 */ VjCstate mTstates[16];
} VjComp;

/* A free-list node (the next pointer first, a busy flag at 0x18). */
typedef struct VjNode {
    /* 0x00 */ struct VjNode* mNext;
    /* 0x04 */ s32 m4;
    /* 0x08 */ u8 unk8[0x10];
    /* 0x18 */ u8 mBusy;
} VjNode;

typedef struct PppTimer {
    u8 pad0[4];
    u32 mPeriod;
    u32 mLeft;
    u8 mTask[4];
    u32 mTaskOn;
    u8 pad14[4];
    u8 mOn;
} PppTimer;

static inline void PppTimerStop(PppTimer *t) {
    if (t != NULL) {
        if (t->mOn == 1) {
            t->mOn = 0;
        }
    }
}

/* A TCP header as read off the wire, and the parsed segment PP_ntohtcp
 * fills (flag bytes, MSS option, the options themselves). */
typedef struct {
    u16 mSport, mDport;
    u32 mSeq, mAck;
    u8 mOff, mFlags;
    u16 mWin, mSum, mUrp;
} TcpWireHdr;
typedef struct {
    u16 mSport, mDport; /* 0x00 */
    u32 mSeq, mAck;     /* 0x04 */
    u16 mWin, mSum;     /* 0x0C */
    u16 mUrp;           /* 0x10 */
    s16 mMss;           /* 0x12 */
    u8 pad14;
    u8 mUrg, mAckf, mPsh, mRst, mSyn, mFin; /* 0x15 */
    u8 mOptLen;         /* 0x1B */
    u8 mOpts[40];       /* 0x1C */
} TcpSegIn;

u32 PP_ntohtcp(u8 *arg0, u8 *arg1) {
    TcpWireHdr hdr;
    u8 *p;
    u16 len;
    u16 read;
    u8 flags;
    u16 n;
    u32 hlen;
    TcpSegIn *seg = (TcpSegIn *)arg0;
    u8 c;

    read = PP_pullup(arg1, &hdr, 0x14);
    seg->mSport = hdr.mSport;
    seg->mDport = hdr.mDport;
    seg->mSeq = hdr.mSeq;
    seg->mAck = hdr.mAck;
    flags = hdr.mFlags;
    hlen = (hdr.mOff >> 2) & 0x3C;
    seg->mUrg = flags & 0x20;
    seg->mAckf = flags & 0x10;
    seg->mPsh = flags & 8;
    seg->mRst = flags & 4;
    seg->mSyn = flags & 2;
    seg->mFin = flags & 1;
    seg->mWin = hdr.mWin;
    seg->mSum = hdr.mSum;
    seg->mUrp = hdr.mUrp;
    seg->mMss = 0;
    seg->mOptLen = hlen - 0x14;
    if (read < 0x14 || hlen < 0x14) {
        return 0;
    }
    if (seg->mOptLen == 0) {
        return hlen;
    }
    if (seg->mOptLen > PP_len_p(*(u32 *)arg1)) {
        return 0;
    }
    PP_pullup(arg1, seg->mOpts, seg->mOptLen);
    n = seg->mOptLen;
    p = seg->mOpts;
    while (n != 0) {
        c = p[0];
        if (c == 0) {
            break;
        }
        if (c == 1) {
            len = 1;
        } else {
            len = p[1];
            if (len == 0) {
                break;
            }
        }
        switch (c) {
        case 2:
            if (len == 4) {
                seg->mMss = (p[2] << 8) | p[3];
            }
            break;
        }
        n -= len;
        p += len;
    }
    return hlen;
}



u16 **PP_htontcp(u8 *arg0, s32 arg1, u8 *arg2) {
    struct {
        u16 mSport;
        u16 mDport;
        u32 mSeq;
        u32 mAck;
        u8 mOff;
        u8 mFlags;
        u16 mWin;
        u16 mSum;
        u16 mUrg;
        u8 mOpt[0x28];
    } h;
    u32 olen;
    u16 **pkt;
    u8 *hp;
    u8 *data;
    u8 t;
    u8 f;
    u16 len;

    olen = 0;
    t = arg0[0x1B];
    if (t != 0 && t <= 0x28) {
        olen = t;
    } else if (*(u16 *)(arg0 + 0x12) != 0) {
        olen = 4;
    }
    pkt = (u16 **)PP_pushdown(arg1, olen + 0x14);
    if (pkt == NULL) {
        return NULL;
    }
    data = (u8 *)*pkt;
    hp = (u8 *)&h;
    h.mSport = *(u16 *)arg0;
    f = 0;
    h.mDport = *(u16 *)(arg0 + 2);
    h.mSeq = *(u32 *)(arg0 + 4);
    h.mAck = *(u32 *)(arg0 + 8);
    h.mOff = (olen + 0x14) << 2;
    if (arg0[0x15] != 0) {
        f |= 0x20;
    }
    if (arg0[0x16] != 0) {
        f |= 0x10;
    }
    if (arg0[0x17] != 0) {
        f |= 8;
    }
    if (arg0[0x18] != 0) {
        f |= 4;
    }
    if (arg0[0x19] != 0) {
        f |= 2;
    }
    if (arg0[0x1A] != 0) {
        f |= 1;
    }
    h.mFlags = f;
    h.mWin = *(u16 *)(arg0 + 0xC);
    if (arg2 == NULL) {
        h.mSum = *(u16 *)(arg0 + 0xE);
    } else {
        h.mSum = 0;
    }
    h.mUrg = *(u16 *)(arg0 + 0x10);
    if ((u16)olen > 0) {
        AT_memcpy(hp + 0x14, arg0 + 0x1C, arg0[0x1B]);
    }
    len = olen + 0x14;
    AT_memcpy(data, hp, len);
    if (arg2 != NULL) {
        h.mSum = PP_cksum(arg2, pkt, *(u16 *)(arg2 + 0xA));
    }
    AT_memcpy(data, hp, len);
    return pkt;
}
