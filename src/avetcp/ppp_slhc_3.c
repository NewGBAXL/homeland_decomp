/* AVE-TCP: Van Jacobson TCP/IP header compression (RFC 1144; see
 * docs/avetcp.md).
 * NONMATCHING: PP_slhc_compress (noted there). */
#include "avetcp/avetcp.h"

/* still largely m2c output: fields are reached by offset */
#define FIELD(expr, type_ptr, offset) (((type_ptr)(expr))[(offset) / sizeof(*(type_ptr)0)])
#define FIELD_B(expr, type_ptr, offset) (*(type_ptr)((s8*)(expr) + (offset)))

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
s16 PP_ntohip();
s8 ** PP_htonip();
s8 ** PP_pushdown();
u16 PP_pullup();
u16 PP_len_p();
u8 *PP_put16(u8 *p, u16 v);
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

static u8 _slhc_work_buf[0x38];
static u8 _rslots_work_buf[0x8c0];
static u8 _tslots_work_buf[0x8c0];

/* An IP header in host order, as PP_ntohip fills it in (0x40 bytes). */
typedef struct VjIp {
    /* 0x00 */ u32 mSrc;
    /* 0x04 */ u32 mDst;
    /* 0x08 */ u16 mLen;
    /* 0x0A */ u16 mId;
    /* 0x0C */ u16 mOffset;
    /* 0x0E */ u16 mSum;
    /* 0x10 */ u8 m10;
    /* 0x11 */ u8 m11;
    /* 0x12 */ u8 m12;     /* nonzero: a fragment (with mOffset) */
    /* 0x13 */ u8 m13;
    /* 0x14 */ u8 m14;
    /* 0x15 */ u8 m15;
    /* 0x16 */ u8 mProto;
    /* 0x17 */ u8 mOptLen;
    /* 0x18 */ u8 mOpts[0x28];
} VjIp;

/* A TCP header in host order, as PP_ntohtcp fills it in (0x44 bytes). */
typedef struct VjTcp {
    /* 0x00 */ u16 mSrc;
    /* 0x02 */ u16 mDst;
    /* 0x04 */ u32 mSeq;
    /* 0x08 */ u32 mAck;
    /* 0x0C */ u16 mWnd;
    /* 0x0E */ u16 mSum;
    /* 0x10 */ u16 mUrgPtr;
    /* 0x12 */ u8 unk12[3];
    /* 0x15 */ u8 mUrg;
    /* 0x16 */ u8 mAckFlag;
    /* 0x17 */ u8 mPsh;
    /* 0x18 */ u8 mRst;
    /* 0x19 */ u8 mSyn;
    /* 0x1A */ u8 mFin;
    /* 0x1B */ u8 mOptLen;
    /* 0x1C */ u8 mOpts[0x28];
} VjTcp;

typedef struct VjHdr {
    VjIp mIp;
    VjTcp mTcp;
} VjHdr;

/* A connection's saved headers (0x8C bytes). */
typedef struct VjCstate {
    /* 0x00 */ u8 mId;
    /* 0x04 */ struct VjCstate *mNext;
    /* 0x08 */ VjHdr mHdr;
} VjCstate;

/* The compressor state (RFC 1144's struct slcompress, laid out as here). */
typedef struct VjComp {
    /* 0x000 */ VjCstate *mTstate;  /* the send states (a ring) */
    /* 0x004 */ VjCstate *mRstate;  /* the receive states */
    /* 0x008 */ u8 mTslotLimit;
    /* 0x009 */ u8 mRslotLimit;
    /* 0x00A */ u8 mXmitOldest;     /* the least recently used send state */
    /* 0x00B */ u8 mXmitCurrent;    /* the last connection id sent */
    /* 0x00C */ u8 mFlags;
    /* 0x00D */ u8 unkD[3];
    /* 0x010 */ s32 mNonTcp;        /* the counters */
    /* 0x014 */ s32 mTcp;
    /* 0x018 */ s32 mUncompressed;
    /* 0x01C */ s32 mCompressed;
    /* 0x020 */ s32 mSearches;
    /* 0x024 */ s32 mMisses;
    /* 0x028 */ u8 unk28[0x10];
    /* 0x038 */ VjCstate mRstates[16];
    /* 0x8F8 */ VjCstate mTstates[16];
} VjComp;

/* RFC 1144: a delta in one byte, or 0 and two bytes. */
static inline s8 *VjEncode(s8 *cp, u16 n) {
    if (n >= 0x100 || n == 0) {
        *cp++ = 0;
        cp = (s8 *)PP_put16((u8 *)cp, n);
    } else {
        *cp++ = n;
    }
    return cp;
}

/* Compresses the TCP/IP headers of *bpp (RFC 1144): returns 0x40 (sent as
 * IP), 0x70 (uncompressed TCP, the state saved) or 0x80 (compressed).
 * NONMATCHING (99.4%): the original narrows the AT_memcpy length to s16
 * (an extsh) and picks other registers for csum and the length; only a
 * pointless (s16) cast would give the extsh. */
s32 PP_slhc_compress(u8 *arg0, s8 ***bpp, s16 cid) {
    static u8 new_seq[0x10];
    VjComp *comp = (VjComp *)arg0;
    VjTcp th;
    VjIp iph;
    VjCstate *ocs;
    VjCstate *lcs;
    VjCstate *cs;
    s8 *cp;
    u16 csum;
    s16 hlen;
    s16 changes;
    VjTcp *oth;
    u32 deltaS;
    u32 deltaA;

    cp = (s8 *)new_seq;
    changes = 0;
    ocs = &comp->mTstate[comp->mXmitOldest];
    cs = ocs->mNext;
    lcs = ocs;
    hlen = PP_ntohip(&iph, bpp);
    if (iph.mProto != 6 || iph.mOffset != 0 || iph.m12 != 0) {
        if (iph.mProto != 6) {
            comp->mNonTcp++;
        } else {
            comp->mTcp++;
        }
        *bpp = PP_htonip(&iph, *bpp, 1);
        return 0x40;
    }
    hlen += PP_ntohtcp((u8 *)&th, (u8 *)bpp);
    if (th.mSyn != 0 || th.mFin != 0 || th.mRst != 0 || th.mAckFlag == 0) {
        comp->mTcp++;
        *bpp = (s8 **)PP_htontcp((u8 *)&th, (s32)*bpp, NULL);
        *bpp = PP_htonip(&iph, *bpp, 1);
        return 0x40;
    }

    /* find the connection, least recently used last */
    for (;;) {
        if (iph.mSrc == cs->mHdr.mIp.mSrc && iph.mDst == cs->mHdr.mIp.mDst
            && th.mSrc == cs->mHdr.mTcp.mSrc && th.mDst == cs->mHdr.mTcp.mDst) {
            break;
        }
        if (cs != ocs) {
            lcs = cs;
            cs = cs->mNext;
            comp->mSearches++;
            continue;
        }
        comp->mMisses++;
        comp->mXmitOldest = lcs->mId;
        goto uncompressed;
    }
    if (lcs != ocs) {
        if (cs == ocs) {
            comp->mXmitOldest = lcs->mId;
        } else {
            lcs->mNext = cs->mNext;
            cs->mNext = ocs->mNext;
            ocs->mNext = cs;
        }
    }

    oth = &cs->mHdr.mTcp;
    if (iph.m13 != cs->mHdr.mIp.m13 || iph.mOptLen != cs->mHdr.mIp.mOptLen
        || iph.m14 != cs->mHdr.mIp.m14 || iph.m11 != cs->mHdr.mIp.m11
        || iph.m15 != cs->mHdr.mIp.m15 || th.mOptLen != cs->mHdr.mTcp.mOptLen
        || (iph.mOptLen != 0 && AT_memcmp(iph.mOpts, cs->mHdr.mIp.mOpts, iph.mOptLen) != 0)
        || (th.mOptLen != 0 && AT_memcmp(th.mOpts, cs->mHdr.mTcp.mOpts, th.mOptLen) != 0)) {
        goto uncompressed;
    }
    if (th.mUrg != 0) {
        deltaS = th.mUrgPtr;
        cp = VjEncode(cp, deltaS);
        changes |= 1;
    } else if (th.mUrgPtr != oth->mUrgPtr) {
        goto uncompressed;
    }
    if ((deltaS = th.mWnd - oth->mWnd) != 0) {
        cp = VjEncode(cp, deltaS);
        changes |= 2;
    }
    if ((deltaA = th.mAck - oth->mAck) != 0) {
        if (deltaA > 0xFFFF) {
            goto uncompressed;
        }
        cp = VjEncode(cp, deltaA);
        changes |= 4;
    }
    if ((deltaS = th.mSeq - oth->mSeq) != 0) {
        if (deltaS > 0xFFFF) {
            goto uncompressed;
        }
        cp = VjEncode(cp, deltaS);
        changes |= 8;
    }
    switch (changes) {
    case 0:
        if (iph.mLen != cs->mHdr.mIp.mLen && cs->mHdr.mIp.mLen == hlen) {
            break;
        }
        goto uncompressed;
    case 11:
    case 15:
        goto uncompressed;
    case 12:
        if (deltaS == deltaA && deltaS == cs->mHdr.mIp.mLen - hlen) {
            changes = 11;
            cp = (s8 *)new_seq;
        }
        break;
    case 8:
        if (deltaS == cs->mHdr.mIp.mLen - hlen) {
            changes = 15;
            cp = (s8 *)new_seq;
        }
        break;
    }
    if ((deltaS = iph.mId - cs->mHdr.mIp.mId) != 1) {
        cp = VjEncode(cp, deltaS);
        changes |= 0x20;
    }
    if (th.mPsh != 0) {
        changes |= 0x10;
    }
    csum = th.mSum;
    cs->mHdr.mIp = iph;
    cs->mHdr.mTcp = th;
    deltaS = cp - (s8 *)new_seq;
    if (cid == 0 || comp->mXmitCurrent != cs->mId) {
        cp = *(*bpp = PP_pushdown(*bpp, deltaS + 4));
        *cp++ = changes | 0x40;
        *cp++ = cs->mId;
        comp->mXmitCurrent = cs->mId;
    } else {
        cp = *(*bpp = PP_pushdown(*bpp, deltaS + 3));
        *cp++ = changes;
    }
    cp = (s8 *)PP_put16((u8 *)cp, csum);
    AT_memcpy(cp, new_seq, deltaS);
    comp->mCompressed++;
    return 0x80;

uncompressed:
    iph.mProto = cs->mId;
    cs->mHdr.mIp = iph;
    cs->mHdr.mTcp = th;
    comp->mXmitCurrent = cs->mId;
    comp->mUncompressed++;
    *bpp = (s8 **)PP_htontcp((u8 *)&th, (s32)*bpp, NULL);
    *bpp = PP_htonip(&iph, *bpp, 1);
    return 0x70;
}



void PP_slhc_free(u32 arg0) {
    if (arg0 == 0) {
        return;
    }
}




s32 *PP_slhc_init(s16 arg0, s16 arg1) {
    VjCstate* tstate;
    s16 i;
    VjComp* comp = (VjComp*)_slhc_work_buf;

    if (arg0 > 0 && arg0 <= 16) {
        comp->mRstate = comp->mRstates;
        comp->mRslotLimit = arg0 - 1;
    }
    if (arg1 > 0 && arg1 <= 16) {
        comp->mTstate = comp->mTstates;
        comp->mTslotLimit = arg1 - 1;
    }
    comp->mXmitOldest = 0;
    comp->mXmitCurrent = 0xFF;
    comp->mFlags = 0xFF;
    if (arg1 > 0) {
        tstate = comp->mTstate;
        for (i = comp->mTslotLimit; i > 0; i--) {
            tstate[i].mId = i;
            tstate[i].mNext = &tstate[i - 1];
        }
        tstate[0].mNext = &tstate[comp->mTslotLimit];
        tstate[0].mId = 0;
    }
    return (s32 *)comp;
}
