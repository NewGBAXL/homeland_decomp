/* AVE-TCP: Van Jacobson TCP/IP header decompression (RFC 1144; the BSD
 * sl_uncompress_tcp design): a compressed frame's change mask, its
 * optional connection number, and the deltas applied to the saved
 * connection's headers, which are then put back in front of the data.
 * */
#include "avetcp/avetcp.h"

/* A buffer chain's head: the read position and the bytes left. */
typedef struct Mbuf {
    /* 0x0 */ u8* mPtr;
    /* 0x4 */ u16 mLen;
} Mbuf;

/* The saved TCP header of a connection (only the fields used here). */
typedef struct VjTcp {
    /* 0x00 */ u8 unk0[4];
    /* 0x04 */ s32 mSeq;
    /* 0x08 */ s32 mAck;
    /* 0x0C */ u16 mWin;
    /* 0x0E */ u16 mSum;
    /* 0x10 */ s16 mUrp;
    /* 0x12 */ u8 unk12[3];
    /* 0x15 */ u8 mUrg;
    /* 0x16 */ u8 unk16;
    /* 0x17 */ u8 mPush;
} VjTcp;

/* A connection's saved headers (0x8C bytes). */
typedef struct VjState {
    /* 0x00 */ u8 unk0[8];
    /* 0x08 */ u8 mIp[8];   /* the IP header starts here */
    /* 0x10 */ s16 mIpLen;
    /* 0x12 */ u16 mIpId;
    /* 0x14 */ u8 unk14[0x1F - 0x14];
    /* 0x1F */ u8 mHlen;    /* the options' length */
    /* 0x20 */ u8 unk20[0x48 - 0x20];
    /* 0x48 */ VjTcp mTcp;
    /* 0x60 */ u8 unk60[0x8C - 0x60];
} VjState;

typedef struct VjComp {
    /* 0x00 */ u8 unk0[4];
    /* 0x04 */ VjState* mStates;
    /* 0x08 */ u8 unk8;
    /* 0x09 */ u8 mMaxState;
    /* 0x0A */ u8 unkA[2];
    /* 0x0C */ u8 mLastRecv;
    /* 0x0D */ u8 mFlags;   /* 1: toss until a new connection number */
    /* 0x0E */ u8 unkE[0x2C - 0xE];
    /* 0x2C */ s32 mCompressedIn;
    /* 0x30 */ s32 mErrorIn;
    /* 0x34 */ s32 mTossed;
} VjComp;

#define NEW_C 0x40
#define NEW_I 0x20
#define TCP_PUSH_BIT 0x10
#define NEW_S 0x08
#define NEW_A 0x04
#define NEW_W 0x02
#define NEW_U 0x01
#define SPECIALS_MASK (NEW_S | NEW_A | NEW_W | NEW_U)
#define SPECIAL_I (NEW_S | NEW_W | NEW_U)
#define SPECIAL_D (NEW_S | NEW_A | NEW_W | NEW_U)

extern u8 lbl_804D8B9C;   /* a byte read across buffers */
extern u8 lbl_804D8B98[2]; /* a word read across buffers */

u16 PP_len_p(Mbuf* m);                       /* the chain's length */
s16 PP_pullup(Mbuf** m, void* dst, s32 n);    /* reads n bytes */
u16 PP_get16(u8* p);                         /* a big-endian word */
Mbuf* PP_htontcp(VjTcp* th, Mbuf* m, s32 a);   /* puts the TCP header in front */
Mbuf* PP_htonip(u8* ip, Mbuf* m, s32 a);      /* puts the IP header in front */

/* The next byte (-1 at the end). */
#define GETBYTE(m, v)                                         \
    {                                                         \
        s32 ok = 0;                                           \
        s32 have = ok;                                        \
        if ((m) != 0 && *(m) != 0) {                          \
            have = 1;                                         \
        }                                                     \
        if (have && (*(m))->mLen > 1) {                       \
            ok = 1;                                           \
        }                                                     \
        if (ok) {                                             \
            (*(m))->mLen--;                                   \
            (v) = *(*(m))->mPtr++;                            \
        } else if (PP_pullup((m), &lbl_804D8B9C, 1) != 1) { \
            (v) = -1;                                         \
        } else {                                              \
            (v) = (s16)lbl_804D8B9C;                          \
        }                                                     \
    }

/* A delta (one byte, or a 0 byte and a big-endian word) into d, then the
 * action; a short frame goes to bad. */
#define DECODE(m, action)                                     \
    {                                                         \
        s32 d;                                                \
        GETBYTE(m, d);                                        \
        if (d == 0) {                                         \
            if (PP_pullup((m), lbl_804D8B98, 2) != 2) {     \
                d = -1;                                       \
            } else {                                          \
                d = PP_get16(lbl_804D8B98);                \
            }                                                 \
        }                                                     \
        if (d == -1) {                                        \
            goto bad;                                         \
        }                                                     \
        action;                                               \
    }

/* Decompresses the frame in *m; returns the restored length (0 on error). */
s16 PP_slhc_uncompress(VjComp* comp, Mbuf** m) {
    s16 changes;
    VjState* cs;
    VjTcp* th;

    comp->mCompressedIn++;
    if (PP_len_p(*m) < 3) {
        comp->mErrorIn++;
        return 0;
    }
    GETBYTE(m, changes);
    if (changes & NEW_C) {
        s32 x;
        GETBYTE(m, x);
        if (x < 0 || x > comp->mMaxState) {
            goto bad;
        }
        comp->mFlags &= ~1;
        comp->mLastRecv = x;
    } else if (comp->mFlags & 1) {
        comp->mTossed++;
        return 0;
    }
    if (comp->mLastRecv > comp->mMaxState) {
        comp->mTossed++;
        return 0;
    }
    cs = &comp->mStates[comp->mLastRecv];
    th = &cs->mTcp;
    {
        s32 sum;
        if (PP_pullup(m, lbl_804D8B98, 2) != 2) {
            sum = -1;
        } else {
            sum = PP_get16(lbl_804D8B98);
        }
        if (sum == -1) {
            goto bad;
        }
        th->mSum = sum;
    }
    th->mPush = (changes & TCP_PUSH_BIT) ? 1 : 0;
    switch (changes & SPECIALS_MASK) {
    case SPECIAL_I: {
        s16 i = cs->mIpLen - (cs->mHlen + 0x28);
        th->mAck += i;
        th->mSeq += i;
        break;
    }
    case SPECIAL_D:
        th->mSeq += (u16)cs->mIpLen - (cs->mHlen + 0x28);
        break;
    default:
        if (changes & NEW_U) {
            th->mUrg = 1;
            DECODE(m, th->mUrp = d);
        } else {
            th->mUrg = 0;
        }
        if (changes & NEW_W) {
            DECODE(m, th->mWin += (s16)d);
        }
        if (changes & NEW_A) {
            DECODE(m, th->mAck += d);
        }
        if (changes & NEW_S) {
            DECODE(m, th->mSeq += d);
        }
        break;
    }
    if (changes & NEW_I) {
        DECODE(m, cs->mIpId += d);
    } else {
        cs->mIpId++;
    }
    {
        s16 len = PP_len_p(*m) + cs->mHlen + 0x28;
        cs->mIpLen = len;
        *m = PP_htontcp(th, *m, 0);
        *m = PP_htonip(cs->mIp, *m, 0);
        return len;
    }

bad:
    comp->mErrorIn++;
    if (comp == 0) {
        return 0;
    }
    comp->mFlags |= 1;
    return 0;
}
