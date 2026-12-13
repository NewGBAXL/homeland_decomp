/* AVE-TCP: unk_80088F2C (m2c draft; see docs/avetcp.md). Names are placeholders.
 * NONMATCHING: m2c draft. */
#include "avetcp/avetcp.h"

/* still largely m2c output: fields are reached by offset */
#define FIELD(expr, type_ptr, offset) (((type_ptr)(expr))[(offset) / sizeof(*(type_ptr)0)])
#define FIELD_B(expr, type_ptr, offset) (*(type_ptr)((s8*)(expr) + (offset)))

extern u8 lbl_804A2278[];

s32 fn_8007340C();
s32 fn_80073410();
s32 fn_80074940();
u16 fn_8008150C(IoList *list, s16 reverse);
s32 fn_800818FC();
s32 fn_80081BF8();
void * fn_80081C44();
s16 fn_80087D08();
s32 fn_8008801C();
s16 fn_8008A310();
s16 fn_8008A42C(s16 arg0);
s16 fn_8008A47C();
void * fn_8008AC98();
s16 fn_8008B19C();
s16 fn_8008B250();
s16 fn_8008B2D8();
s16 fn_8008B2F0();
u32 fn_8008B34C();
s32 fn_80093AD4();
void * fn_80093B3C();
u16 fn_80094760();
s32 fn_80094F64();
s32 fn_80094FD4();
s16 fn_80096910();
s16 fn_8009C528();
s32 fn_8009D678();
void fn_8009F018(s16 n, s32 cb, s16 kind, s16 event);

s32 fn_80088F2C(void);
s32 fn_80088F74(void);
s32 fn_80089010(struct IpHdr *pkt, s16 len, s16 ifno);
s16 fn_80089518(s32 arg0, s32 arg1, u8 *arg2, s32 arg3, s32 arg4);
s16 fn_80089944(IoList *list, s16 arg1, u32 arg2, u32 arg3, u8 arg4, u8 arg5, u8 arg6);

/* IP output (fn_80089A10): the stack's IP state, the header it builds, a route. */
typedef struct IpHdr {
    u8 mVhl;     /* 0x00 */
    u8 mTos;     /* 0x01 */
    u16 mLen;    /* 0x02 */
    u16 mId;     /* 0x04 */
    u16 mFrag;   /* 0x06 */
    u8 mTtl;     /* 0x08 */
    u8 mProto;   /* 0x09 */
    u16 mSum;    /* 0x0A */
    u32 mSrc;    /* 0x0C */
    u32 mDst;    /* 0x10 */
} IpHdr;

/* A raw-IP socket (0x1C bytes). */
typedef struct RawSock {
    u8 mTag[4];     /* 0x00: "IP4" and the slot */
    u16 mUsed;      /* 0x04 */
    u8 unk6[2];
    u32 mAddr;      /* 0x08: the peer it's bound to (0: any) */
    u32 mC;         /* 0x0C */
    void *mCallback;  /* 0x10 */
    u32 m14;        /* 0x14 */
    u8 mProto;      /* 0x18 */
    u8 unk19[3];
} RawSock;

typedef struct IpState {
    s16 mRawCount;  /* 0x00 */
    u8 unk2[2];
    RawSock *mRaw;  /* 0x04 */
    u16 mId;     /* 0x08: the next datagram id */
    u8 mTos;     /* 0x0A: the default TOS */
    u8 mTtl;     /* 0x0B: the default TTL */
    IpHdr mHdr;  /* 0x0C: the header being built */
} IpState;
#define gIp ((IpState *) lbl_804A2278)

typedef struct IpRoute {
    u8 unk0[2];
    s16 mIf;        /* 0x02 */
    u8 unk4[8];
    u32 mGateway;   /* 0x0C */
    u8 unk10[2];
    s16 mDirect;    /* 0x12: 1 = the destination is on the link */
} IpRoute;

/* What fn_8008801C sends back as an ICMP error (unreachable: 3, code). */
typedef struct IcmpErr {
    u8 mType;
    u8 mCode;
    u8 unk2[2];
    u32 m4;
} IcmpErr;

#define FREE_LIST(list, reasm)                                                                                 \
    do {                                                                                                       \
        if ((reasm) == 1) {                                                                                    \
            fn_80093AD4(list);                                                                                 \
        }                                                                                                      \
        fn_80081BF8(list);                                                                                     \
    } while (0)

/* The TCP/UDP pseudo-header the checksum covers. */
typedef struct PseudoHdr {
    s32 mSrc;
    s32 mDst;
    u8 mZero;
    s8 mProto;
    u16 mLen;
} PseudoHdr;

/* A fragment's piece list (an IoList with room for 12 pieces). */
typedef struct FragList {
    u32 unk0;
    s32 mCount;
    s32 mTotal;
    IoVec mVecs[12];
} FragList;
s16 fn_80089A10(IoList *list, u32 arg1, u32 arg2, u8 arg3, u8 arg4, u8 arg5, s8 arg6);
u16 fn_80089EC8(s32 arg0, s32 arg1, s8 arg2, u8 *arg3, s16 arg4);
u16 fn_80089F7C(IoList *list, s16 reverse);
s32 fn_80089FB8(s16 arg0);
s32 fn_8008A040();
s32 fn_8008A0B0();
s16 fn_8008A1D4(void);

s32 fn_80088F2C(void) {
    fn_80094F64(0x800);
    fn_8007340C(lbl_804A2278);
    FIELD(lbl_804A2278, s16 *, 0) = 0;
    return 0;
}

s32 fn_80088F74(void) {
    IpState *ip;
    s16 i;
    RawSock *e;

    ip = (IpState *) lbl_804A2278;
    fn_80073410(lbl_804A2278);
    e = ip->mRaw;
    for (i = 0; i < ip->mRawCount; i++) {
        e->mTag[0] = 'I';
        e->mTag[1] = 'P';
        e->mTag[2] = '4';
        e->mTag[3] = i;
        e->mUsed = 0;
        e++;
    }
    ip->mId = 1;
    fn_80094FD4(0x800, fn_80089010);
    return 0;
}

s32 fn_80089010(IpHdr *pkt, s16 len, s16 ifno) {
    AveAddr from;
    AveAddr to;
    IcmpErr err;
    s32 pad0;
    s32 pad1;
    IoList *list;
    RawSock *e;
    IpState *ip;
    u32 hlen;
    u32 total;
    s16 dlen;
    s16 reasm;
    s16 handled;
    s16 i;
    s16 rc;
    s32 rc2;
    u16 frag;
    u32 sum;

    if (len < 5) {
        return -1;
    }
    if (fn_8008B34C(ifno) == 0) {
        return -1;
    }
    from.mFamily = 4;
    fn_80074960(from.mAddr, &pkt->mSrc, 4);
    to.mFamily = 4;
    fn_80074960(to.mAddr, &pkt->mDst, 4);
    total = pkt->mLen;
    hlen = (pkt->mVhl & 0xF) << 2;
    dlen = total - hlen;
    if (hlen < 0x14) {
        return -1;
    }
    if ((pkt->mVhl >> 4) != 4) {
        return -1;
    }
    sum = fn_80094760(pkt, (s16) ((s32) hlen >> 1));
    sum = (sum >> 16) + (sum & 0xFFFF);
    sum += sum >> 16;
    if ((u16) ~sum != 0) {
        return -1;
    }
    if (total < hlen) {
        return -1;
    }
    if (ifno != 0 && fn_8008B19C(*(u32 *) to.mAddr) < 0 && fn_8008B250(*(u32 *) to.mAddr, ifno) == 0 &&
        fn_8008B2F0(ifno) != 0) {
        if (fn_80089518(*(u32 *) to.mAddr, *(u32 *) from.mAddr, (u8 *) pkt, len, ifno) < 0) {
            return -1;
        }
        return -1;
    }
    if (pkt->mFrag & ~0x4000) {
        list = (IoList *) fn_80093B3C(pkt, hlen, dlen, pkt->mTtl, pkt->mId, &from, pkt->mFrag & 0x1FFF,
                                      (pkt->mFrag & 0x2000) ? 1 : 0, ifno);
        if (list == 0) {
            return 0;
        }
        reasm = 1;
    } else {
        list = (IoList *) fn_80081C44();
        if (list == 0) {
            return -0x101;
        }
        list->mCount = 0;
        list->unk8 = total;
        list->mVecs[list->mCount].mLen = hlen;
        fn_800818FC(&list->mVecs[list->mCount].mCur, pkt);
        list->mCount++;
        list->mVecs[list->mCount].mLen = dlen;
        fn_800818FC(&list->mVecs[list->mCount].mCur, (u8 *) pkt + hlen);
        list->mCount++;
        reasm = 0;
    }
    switch (pkt->mProto) {
    case 1:
        handled = 1;
        if (fn_80087D08(list, *(u32 *) from.mAddr, *(u32 *) to.mAddr) < 0) {
            FREE_LIST(list, reasm);
            return -1;
        }
        FREE_LIST(list, reasm);
        break;
    case 6:
        if (fn_80096910(list, &from, &to) < 0) {
            FREE_LIST(list, reasm);
            return -1;
        }
        FREE_LIST(list, reasm);
        return 0;
    case 0x11:
        rc = fn_8009C528(list, &from, &to, ifno);
        if (rc < 0) {
            switch (rc) {
            case -2:
                err.mType = 3;
                err.mCode = 3;
                err.m4 = 0;
                rc2 = fn_8008801C(&err, pkt, len, ifno);
                FREE_LIST(list, reasm);
                return rc2;
            }
            FREE_LIST(list, reasm);
            return -1;
        }
        FREE_LIST(list, reasm);
        return 0;
    default:
        handled = 0;
        break;
    }
    ip = (IpState *) lbl_804A2278;
    e = ip->mRaw;
    for (i = 0; i < ip->mRawCount; i++, e++) {
        if (e->mUsed == 1 && (e->mAddr == 0 || e->mAddr == *(u32 *) from.mAddr) && e->mProto == pkt->mProto &&
            e->mCallback != 0) {
            fn_8009D678(list, *(u32 *) from.mAddr, *(u32 *) to.mAddr, e->mCallback, i);
            handled = 1;
        }
    }
    if (handled == 1) {
        FREE_LIST(list, reasm);
        return 0;
    }
    err.mType = 3;
    err.mCode = 2;
    err.m4 = 0;
    fn_8008801C(&err, pkt, len, ifno);
    FREE_LIST(list, reasm);
    return -1;
}

s16 fn_80089518(s32 arg0, s32 arg1, u8 *arg2, s32 arg3, s32 arg4) {
    u16 sp2E;
    s16 sp2C;
    s16 sp24;
    s16 sp22;
    s16 temp_r21;
    s16 temp_r25;
    s16 temp_r6;
    s16 var_r17;
    s16 var_r19;
    s16 var_r20;
    s16 var_r26;
    s16 var_r29;
    s16 var_r31;
    s32 temp_r29;
    s32 temp_r3_6;
    s32 temp_r3_9;
    s32 var_r24;
    u16 temp_r0;
    u16 temp_r22;
    u16 temp_r30;
    u16 temp_r3_4;
    u16 temp_r3_7;
    u32 temp_r3_5;
    u32 temp_r3_8;
    u8 temp_r3;
    u8 var_r27;
    u8 var_r28;
    u8 *temp_r3_10;
    u8 *temp_r3_2;
    u8 *temp_r3_3;
    u8 *var_r17_2;

    if ((var_r28 = (FIELD(arg2, u8 *, 0) * 4) & 0x3C) == 0x14) {
        var_r17 = arg3 - 0x14;
    } else {
        var_r17 = arg3 - var_r28;
    }
    if (var_r17 <= 0) {
        return -1;
    }
    fn_80074960(&sp2E, arg2 + 6, 2);
    temp_r0 = sp2E;
    temp_r22 = temp_r0 & 0xFFFFE000;
    sp2E = temp_r22;
    var_r27 = (u8) temp_r0;
    if ((temp_r3 = FIELD(arg2, u8 *, 8) - 1) < 1U) {
        return -1;
    }
    FIELD(arg2, u8 *, 8) = temp_r3;
    temp_r3_2 = fn_8008AC98(arg0, arg1);
    if (temp_r3_2 == NULL) {
        return -6;
    }
    temp_r25 = FIELD(temp_r3_2, s16 *, 2);
    if ((s16) FIELD(temp_r3_2, s16 *, 0x12) == 1) {
        var_r24 = arg0;
    } else {
        var_r24 = FIELD(temp_r3_2, s32 *, 0xC);
    }
    var_r26 = fn_8008A42C(temp_r25);
    if (var_r26 < 0) {
        return var_r26;
    }
    if (var_r26 < (s32) (var_r28 + var_r17)) {
        if ((u8) (temp_r0 & 0x4000) != 0) {
            return -1;
        }
        temp_r3_3 = fn_80081C44();
        if (temp_r3_3 == NULL) {
            return -0x101;
        }
        var_r19 = var_r17;
        var_r17_2 = arg2 + var_r28;
        temp_r21 = (s16) ((s32) (var_r26 - var_r28) / 8);
loop_20:
        if (var_r26 > (s32) (var_r19 + var_r28)) {
            sp2E = temp_r22;
            var_r26 = var_r19;
            var_r29 = var_r19 % 8;
            var_r20 = (s16) (var_r19 / 8);
        } else {
            var_r20 = temp_r21;
            var_r29 = 0;
            sp2E |= 0x2000;
        }
        sp24 = (s16) var_r27;
        temp_r6 = sp24;
        sp24 = temp_r6 | sp2E;
        fn_80074960(arg2 + 6, &sp24, 2);
        temp_r29 = var_r20 * 8;
        temp_r30 = var_r29 + temp_r29;
        sp22 = var_r28 + temp_r30;
        fn_80074960(arg2 + 2, &sp22, 2);
        fn_80074940(arg2 + 0xA, 0, 2);
        temp_r3_4 = fn_80094760(arg2, (s16) ((s32) var_r28 / 2));
        temp_r3_5 = (temp_r3_4 >> 0x10U) + temp_r3_4;
        temp_r3_6 = temp_r3_5 + (temp_r3_5 >> 0x10U);
        sp2C = ~(temp_r3_6 | temp_r3_6);
        fn_80074960(arg2 + 0xA, &sp2C, 2);
        FIELD(temp_r3_3, s32 *, 4) = 0;
        FIELD(temp_r3_3, s32 *, 8) = (s32) temp_r30;
        *(temp_r3_3 + ((FIELD(temp_r3_3, s32 *, 4) * 0xC) + 0xC)) = (s16) temp_r30;
        fn_800818FC(temp_r3_3 + ((FIELD(temp_r3_3, s32 *, 4) * 0xC) + 0x10), var_r17_2, (s16) temp_r30);
        FIELD(temp_r3_3, s32 *, 4) += 1;
        FIELD(temp_r3_3, s32 *, 8) += var_r28;
        *(temp_r3_3 + ((FIELD(temp_r3_3, s32 *, 4) * 0xC) + 0xC)) = (s16) var_r28;
        fn_800818FC(temp_r3_3 + ((FIELD(temp_r3_3, s32 *, 4) * 0xC) + 0x10), arg2, (s16) var_r28);
        FIELD(temp_r3_3, s32 *, 4) += 1;
        var_r31 = fn_8008A310(temp_r3_3, var_r24, temp_r25);
        if (var_r31 < 0) {
            fn_80081BF8(temp_r3_3);
        } else {
            var_r27 += var_r20;
            var_r17_2 += temp_r29;
            var_r28 = 0x14;
            if (var_r26 == var_r19) {
                var_r19 = 0;
            } else {
                var_r19 -= temp_r30;
            }
            if (var_r19 > 0) {
                goto loop_20;
            }
        }
        fn_80081BF8(temp_r3_3);
        goto block_33;
    }
    fn_80074940(arg2 + 0xA, 0, 2);
    temp_r3_7 = fn_80094760(arg2, (s16) ((s32) var_r28 / 2));
    temp_r3_8 = (temp_r3_7 >> 0x10U) + temp_r3_7;
    temp_r3_9 = temp_r3_8 + (temp_r3_8 >> 0x10U);
    sp2C = ~(temp_r3_9 | temp_r3_9);
    fn_80074960(arg2 + 0xA, &sp2C, 2);
    temp_r3_10 = fn_80081C44();
    if (temp_r3_10 == NULL) {
        return -0x101;
    }
    FIELD(temp_r3_10, s32 *, 4) = 0;
    FIELD(temp_r3_10, s32 *, 8) = (s32) var_r17;
    FIELD((temp_r3_10 + (FIELD(temp_r3_10, s32 *, 4) * 0xC)), s16 *, 0xC) = var_r17;
    fn_800818FC(temp_r3_10 + ((FIELD(temp_r3_10, s32 *, 4) * 0xC) + 0x10), arg2 + var_r28);
    FIELD(temp_r3_10, s32 *, 4) += 1;
    FIELD(temp_r3_10, s32 *, 8) += var_r28;
    FIELD((temp_r3_10 + (FIELD(temp_r3_10, s32 *, 4) * 0xC)), s16 *, 0xC) = (s16) var_r28;
    fn_800818FC(temp_r3_10 + ((FIELD(temp_r3_10, s32 *, 4) * 0xC) + 0x10), arg2);
    FIELD(temp_r3_10, s32 *, 4) += 1;
    var_r31 = fn_8008A310(temp_r3_10, var_r24, temp_r25);
    fn_80081BF8(temp_r3_10);
block_33:
    return var_r31;
}

s16 fn_80089944(IoList *list, s16 arg1, u32 arg2, u32 arg3, u8 arg4, u8 arg5, u8 arg6) {
    RawSock *e;

    if (arg1 >= gIp->mRawCount || arg1 < 0) {
        return -4;
    }
    e = gIp->mRaw;
    e += arg1;
    if (e->mUsed == 0) {
        return -4;
    }
    if (fn_8008B2D8(e->mC) == 0) {
        arg2 = e->mC;
    }
    if (fn_8008B2D8(e->mAddr) == 0) {
        arg3 = e->mAddr;
    }
    return fn_80089A10(list, arg3, arg2, arg6, arg4, arg5, e->mProto);
}

s16 fn_80089A10(IoList *list, u32 arg1, u32 arg2, u8 arg3, u8 arg4, u8 arg5, s8 arg6) {
    FragList frag;
    s32 pad0;
    s32 pad1;
    IpState *ip;
    IpHdr *hdr;
    IpRoute *route;
    u32 sum;
    s16 rc;
    s16 ifno;
    s16 units;
    s16 len;
    s16 mtu;
    s16 chunk;
    s16 off;
    u32 hop;
    s16 n;
    s16 rem;
    s32 i;
    s16 last;
    s32 j;

    ip = (IpState *) lbl_804A2278;
    route = (IpRoute *) fn_8008AC98(arg1, arg2);
    if (route == 0) {
        return -6;
    }
    if (arg2 == 0) {
        rc = fn_8008A47C(&arg2, route->mGateway, route->mIf);
        if (rc < 0) {
            return rc;
        }
    }
    if (fn_8008B250(arg2, route->mIf) != 0) {
        rc = fn_8008A47C(&arg2, route->mGateway, route->mIf);
        if (rc < 0) {
            return rc;
        }
    }
    ifno = route->mIf;
    if (route->mDirect == 1) {
        hop = arg1;
    } else {
        hop = route->mGateway;
    }
    hdr = &ip->mHdr;
    hdr->mVhl = 0x40;
    hdr->mVhl |= 5;
    if (arg4 != 0) {
        hdr->mTos = arg4;
    } else {
        hdr->mTos = ip->mTos;
    }
    if (arg3 != 0) {
        hdr->mTtl = arg3;
    } else {
        hdr->mTtl = ip->mTtl;
    }
    len = (s16) list->unk8;
    if (len == 0) {
        return 0;
    }
    len += 0x14;
    hdr->mLen = len;
    ip->mId++;
    hdr->mProto = arg6;
    hdr->mId = ip->mId;
    fn_80074960(&hdr->mSrc, &arg2, 4);
    fn_80074960(&hdr->mDst, &arg1, 4);
    mtu = fn_8008A42C(ifno);
    if (mtu < 0) {
        return mtu;
    }
    if (len <= mtu) {
        hdr->mFrag = 0;
        if (arg5 != 0) {
            hdr->mFrag = 0x4000;
        }
        hdr->mSum = 0;
        sum = fn_80094760(hdr, 10);
        sum = (sum >> 16) + sum;
        sum += sum >> 16;
        hdr->mSum = ~sum;
        list->unk8 += 0x14;
        list->mVecs[list->mCount].mLen = 0x14;
        fn_800818FC(&list->mVecs[list->mCount].mCur, hdr);
        list->mCount++;
        return fn_8008A310(list, hop, ifno);
    }
    if (arg5 != 0) {
        return -2;
    }
    off = 0;
    chunk = (s16) ((mtu - 0x14) / 8) << 3;
    units = chunk / 8;
    hdr->mFrag = 0;
    do {
        frag.mCount = 0;
        frag.mTotal = 0;
        rem = chunk;
        n = 0;
        for (i = list->mCount - 1; rem > 0 && i >= 0; i--) {
            rem -= list->mVecs[i].mLen;
            n++;
        }
        i = list->mCount - 1;
        j = n - 1;
        rem = chunk;
        last = 0;
        while (rem > 0 && j >= 0) {
            fn_80074960(&frag.mVecs[j].mCur, &list->mVecs[i].mCur, 8);
            if (list->mVecs[i].mLen > rem) {
                frag.mVecs[j].mLen = rem;
                frag.mTotal += rem;
                list->mVecs[i].mLen -= rem;
                list->unk8 -= rem;
                fn_800817EC(&list->mVecs[i].mCur, rem);
                rem = 0;
            } else {
                frag.mVecs[j].mLen = list->mVecs[i].mLen;
                frag.mTotal += list->mVecs[i].mLen;
                list->unk8 -= list->mVecs[i].mLen;
                rem -= list->mVecs[i].mLen;
                if (i == 0) {
                    rem = list->mVecs[i].mLen;
                    last = 1;
                    i--;
                    j--;
                } else {
                    i--;
                    list->mCount--;
                    j--;
                }
            }
            frag.mCount++;
        }
        if (last == 1) {
            hdr->mFrag = 0;
        } else {
            hdr->mFrag = 0x2000;
        }
        hdr->mFrag |= off;
        hdr->mLen = frag.mTotal + 0x14;
        hdr->mSum = 0;
        sum = fn_80094760(hdr, 10);
        sum = sum + (sum >> 16);
        sum += sum >> 16;
        hdr->mSum = ~sum;
        frag.mTotal += 0x14;
        frag.mVecs[frag.mCount].mLen = 0x14;
        fn_800818FC(&frag.mVecs[frag.mCount].mCur, hdr);
        frag.mCount++;
        rc = fn_8008A310((IoList *) &frag, hop, ifno);
        if (rc < 0) {
            return rc;
        }
        off += units;
    } while (last != 1);
    return 0;
}

u16 fn_80089EC8(s32 arg0, s32 arg1, s8 arg2, u8 *arg3, s16 arg4) {
    PseudoHdr ph;
    u32 sum;

    ph.mSrc = arg0;
    ph.mDst = arg1;
    ph.mZero = 0;
    ph.mProto = arg2;
    if (arg4 == 0) {
        ph.mLen = ((IoList *) arg3)->unk8 - ((IoList *) arg3)->mVecs[0].mLen;
    } else {
        ph.mLen = ((IoList *) arg3)->unk8;
    }
    sum = fn_80094760(&ph, 6);
    sum += fn_8008150C((IoList *) arg3, arg4);
    sum = (sum >> 16) + (sum & 0xFFFF);
    sum += sum >> 16;
    return ~sum;
}

u16 fn_80089F7C(IoList *list, s16 reverse) {
    u32 sum;

    sum = fn_8008150C(list, reverse);
    sum = (sum >> 16) + (sum & 0xFFFF);
    sum += sum >> 16;
    return ~sum;
}

s32 fn_80089FB8(s16 arg0) {
    u8 *temp_r31;

    if ((arg0 >= (s16) FIELD(lbl_804A2278, s16 *, 0)) || (arg0 < 0)) {
        return -4;
    }
    temp_r31 = (u8 *) (FIELD(lbl_804A2278, s32 *, 4) + (arg0 * 0x1C));
    if ((u16) FIELD(temp_r31, u16 *, 4) == 0) {
        return -4;
    }
    fn_8009F018(arg0, FIELD(temp_r31, s32 *, 0x14), 1, 0xFF);
    FIELD(temp_r31, u16 *, 4) = 0U;
    return 0;
}

s32 fn_8008A040(arg0, arg1, arg2, arg3)
s16 arg0;
s32 arg1;
s32 arg2;
u32 arg3;
{
    struct RawEnt { u8 pad0[4]; u16 m4; u8 pad6[2]; s32 m8; u8 padC[4]; u32 m10; s32 m14; u8 pad18[4]; } *e;
    struct RawTab { s16 mCount; u8 pad2[2]; struct RawEnt *mEnts; } *t;

    t = (struct RawTab *)lbl_804A2278;
    if ((arg0 >= t->mCount) || (arg0 < 0)) {
        return -4;
    }
    e = t->mEnts;
    e += arg0;
    if (e->m4 == 0) {
        return -4;
    }
    if (e->m10 != 0U) {
        return -4;
    }
    e->m8 = arg1;
    e->m14 = arg2;
    e->m10 = arg3;
    return 0;
}

s32 fn_8008A0B0(arg0, arg1, arg2)
s16 arg0;
u32 arg1;
u8 arg2;
{
    IpState *ip;
    RawSock *sock;
    s16 i;
    s16 n;
    RawSock *e;

    ip = gIp;
    if (arg0 >= ip->mRawCount || arg0 < 0) {
        return -4;
    }
    if (arg2 == 6 || arg2 == 0x11) {
        return -3;
    }
    if (arg1 != 0 && fn_8008B19C(arg1) < 0) {
        return -4;
    }
    sock = &ip->mRaw[arg0];
    if (sock->mUsed == 0) {
        return -4;
    }
    n = ip->mRawCount;
    e = ip->mRaw;
    for (i = 0; i < n; i++, e++) {
        if (e->mUsed != 0 && e->mProto == arg2) {
            return -3;
        }
    }
    sock->mC = arg1;
    sock->mProto = arg2;
    return 0;
}

s16 fn_8008A1D4(void) {
    RawSock *e;
    s16 n;
    s16 i;

    e = gIp->mRaw;
    n = gIp->mRawCount;
    for (i = 0; i < n; i++) {
        if (e->mUsed == 0) {
            e->mTag[0] = 'I';
            e->mTag[1] = 'P';
            e->mTag[2] = '4';
            e->mTag[3] = i;
            e->mUsed = 1;
            e->mAddr = 0;
            e->mC = 0;
            e->mProto = 0;
            e->mCallback = 0;
            e->m14 = 0;
            return i;
        }
        e++;
    }
    return -0x105;
}
