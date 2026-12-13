/* AVE-TCP: unk_8008B3BC (m2c draft; see docs/avetcp.md). Names are placeholders.
 * NONMATCHING: m2c draft. */
#include "avetcp/avetcp.h"

/* still largely m2c output: fields are reached by offset */
#define FIELD(expr, type_ptr, offset) (((type_ptr)(expr))[(offset) / sizeof(*(type_ptr)0)])
#define FIELD_B(expr, type_ptr, offset) (*(type_ptr)((s8*)(expr) + (offset)))

extern u8 lbl_804A22B8[];
extern u8 lbl_804A22F8[];

s32 fn_800732BC();
s32 fn_800732C0();
s32 fn_80073344();
s32 fn_80073348();
s32 fn_800734B8();
s32 fn_800734BC();
s32 fn_800738A0();
u32 fn_800738D8();
s32 fn_80074920();
s32 fn_80074940();
u16 fn_8008150C();
s32 fn_800818FC();
s32 fn_80081BF8();
void * fn_80081C44();
s16 fn_80084B30(s16 n, s32 a, s32 b, s32 c, s32 d);
s32 fn_80084CC8();
s32 fn_80084D64();
s32 fn_80084E00();
s16 fn_80084E84();
s16 fn_80084F54();
s32 fn_80085010();
s16 fn_80085090();
s16 fn_8008510C();
s32 fn_80085188(s16 n);
s16 fn_800851E8();
s16 fn_80085248();
s32 fn_800852A8();
s16 fn_800882E4();
s32 fn_800886D4();
s16 fn_80090C08();
s16 fn_80090F04();
s32 fn_80090FB8();
s32 fn_80093AD4();
void * fn_80093B3C();
u16 fn_80094760();
s32 fn_80094C80(void (*task)(void));
s32 fn_80094D08();
s32 fn_80094F64();
s32 fn_80094FD4();
s16 fn_80096910();
s16 fn_8009C528();
s32 fn_8009D138();
s16 fn_8009F444();

s32 fn_8008B3BC(void);
s32 fn_8008B408(void);
s32 fn_8008B4A8(u8 *arg0, s16 arg1, s16 arg2);
s16 fn_8008BA90();
s16 fn_8008BE08();
s16 fn_8008BF48(s32 arg0, u8 *dst, u8 *src, u8 *opts, s8 next);
s16 fn_8008C058(IoList *list, struct Ip6SendOpt *o, s16 ifn, s32 arg3);
// IPv6 fragmentation: the fragment header and one fragment's piece list.
typedef struct Frag6Hdr {
    u8 mNext;
    u8 mRes;
    u16 mOff;
    u32 mId;
} Frag6Hdr;

typedef struct Frag6List {
    u32 unk0;
    s32 mCount;
    u32 mTotal;
    IoVec mVecs[12];
} Frag6List;

s16 fn_8008C21C(u8 *arg0, u8 *arg1, s16 arg2, s32 arg3, u32 arg4);
u16 fn_8008C4F0(u8 *src, u8 *dst, s8 nh, u8 *l, s16 flag);
s32 fn_8008C5DC(void);
s32 fn_8008C63C(void);
s16 fn_8008C6EC(s32 arg0, s32 arg1, s16 arg2);
s16 fn_8008C768(s32 arg0, s32 arg1, s16 arg2);
void fn_8008C7E4(void);
s32 fn_8008CAB4(s16 arg0, u32 arg1, u8 *arg2);
void fn_8008D098(void);
s16 fn_8008D0F4();
s32 fn_8008D29C(u8 *addr, s16 mtu);
s16 fn_8008D37C(s16 arg0);
s32 fn_8008D3CC(u8 *out, u8 *dst, s16 n);
s32 fn_8008D508();
s32 fn_8008D6C0(s16 arg0);
s16 fn_8008DAC8();
s16 fn_8008E154(u8 *arg0, s16 arg1, s16 arg2, s16 arg3, s32 arg4);
s32 fn_8008E6E0(u8 *arg0, s32 arg1);
u8 *fn_8008E714(u8 *arg0, s32 arg1);
s16 fn_8008E92C(s32 arg0, s16 arg1, u8 *arg2, s16 arg3, s16 arg4, s16 arg5);
s16 fn_8008EB5C(s32 n);
s32 fn_8008EB7C(s32 n);
s16 fn_8008EB9C(s32 arg0);
s16 fn_8008ECAC(s32 arg0, s16 arg1);
s32 fn_8008EDE4(s32 arg0, s16 arg1);
s32 fn_8008EF50(s32 arg0, s16 arg1);
s32 fn_8008F0BC(s32 arg0, s16 arg1);
s32 fn_8008F228(u8 *arg0, s16 arg1);
s32 fn_8008F3BC(u8 *arg0, s16 arg1);
s32 fn_8008F540(u8 *arg0, s16 arg1);
s32 fn_8008F6C8(u8 *arg0, u8 *arg1);
s16 fn_8008F86C(u8 *arg0);
s16 fn_8008F9B4(s32 arg0, s16 arg1, s16 arg2);
s32 fn_8008FA84(u8 *arg0, s16 arg1);
u8 *fn_8008FBCC();
s32 fn_8008FC14(u8 *arg0, u8 *arg1);
s32 fn_8008FC78(u8 *arg0, s8 arg1);
s32 fn_8008FCCC(u8 *arg0, s8 arg1);
s32 fn_8008FD20(u8 *arg0);
s16 fn_8008FD58(u8 *arg0);
s16 fn_8008FEA0(u8 *arg0);
s16 fn_8008FEBC(u8 *arg0);
s16 fn_80090004(s32 unused0, s32 unused1);
void fn_80090048(u8 *arg0, s16 arg1, u8 *arg2);
s16 fn_80090204(u8 *arg0, u8 *arg1, s16 arg2);
s16 fn_800903A8(u8 *arg0, u8 *arg1, s16 arg2);
s32 fn_8009054C(void);
s32 fn_8009058C(void);
s32 fn_80090698(u8 *arg0);
s32 fn_80090850(u8 *arg0, s32 arg1, s16 arg2);

s32 fn_8008B3BC(void) {
    fn_80094F64(0x86DD);
    fn_800732BC(lbl_804A22B8);
    FIELD(lbl_804A22B8, s16 *, 0) = 0;
    return 0;
}

s32 fn_8008B408(void) {
    u8 *g = lbl_804A22B8;
    s16 i;
    u8 *e;

    fn_800732C0(g);
    e = *(u8 **)(g + 4);
    for (i = 0; i < *(s16 *)g; i++) {
        e[0] = 0x49;
        e[1] = 0x50;
        e[2] = 0x36;
        e[3] = (u8)i;
        *(s16 *)(e + 4) = 0;
        e += 0x34;
    }
    *(s32 *)(g + 8) = 1;
    fn_80094FD4(0x86DD, fn_8008B4A8);
    return 0;
}

#ifndef MIN
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#endif
/* An ICMPv6 error to send back: type, code and the pointer parameter. */
typedef struct Ip6InErr {
    /* 0x0 */ u8 mType;
    /* 0x1 */ u8 mCode;
    /* 0x2 */ u8 unk2[2];
    /* 0x4 */ s32 mParam;
} Ip6InErr;

/* One piece of a received datagram's buffer list. */
typedef struct Ip6InPiece {
    /* 0x0 */ s16 mLen;
    /* 0x2 */ u8 unk2[2];
    /* 0x4 */ BufCursor mCur;
} Ip6InPiece;

typedef struct Ip6InBuf {
    /* 0x0 */ u8 unk0[4];
    /* 0x4 */ s32 mCount;
    /* 0x8 */ s32 mLen;
    /* 0xC */ Ip6InPiece mPieces[1];
} Ip6InBuf;

/* A raw IPv6 socket (0x34 bytes) and their table (lbl_804A22B8). */
typedef struct Ip6InRaw {
    /* 0x00 */ u8 unk0[4];
    /* 0x04 */ u16 mUsed;
    /* 0x06 */ u8 mLocal[0x10];
    /* 0x16 */ u8 mRemote[0x10];
    /* 0x26 */ u8 unk26[2];
    /* 0x28 */ u32 mRecv;
    /* 0x2C */ u8 unk2C[4];
    /* 0x30 */ u8 mProto;
    /* 0x31 */ u8 unk31[3];
} Ip6InRaw;

typedef struct Ip6InRawTab {
    /* 0x0 */ s16 mCount;
    /* 0x2 */ u8 unk2[2];
    /* 0x4 */ Ip6InRaw *mTable;
} Ip6InRawTab;

/* Hop-by-hop options: only right after the header; then the options. */
static inline s16 Ip6InHopOpts(u8 *ext, s16 left, s16 plen, u8 *ip, s32 ifp, u8 *nxtp) {
    Ip6InErr err;
    s16 n;
    if (plen != left + 0x28) {
        err.mType = 4;
        err.mCode = 1;
        err.mParam = nxtp - ip;
        fn_800886D4(&err, ip, plen, ifp);
        return -1;
    }
    n = (ext[1] + 1) * 8 - 2;
    if (n > left) {
        return -1;
    }
    if (fn_8008BE08(ext + 2, n, (s32)ip, plen, ifp) < 0) {
        return -1;
    }
    return 0;
}

/* Destination options. */
static inline s16 Ip6InDstOpts(u8 *ext, s16 left, s16 plen, u8 *ip, s32 ifp) {
    s16 n = (ext[1] + 1) * 8 - 2;
    if (n > left) {
        return -1;
    }
    if (fn_8008BE08(ext + 2, n, (s32)ip, plen, ifp) < 0) {
        return -1;
    }
    return 0;
}

/* A fragment: into reassembly (the whole datagram when it's complete). */
static inline Ip6InBuf *Ip6InFrag(u8 *ext, s16 left, s16 plen, u8 *ip, s32 ifp, AveAddr *src) {
    Ip6InErr err;
    u16 off = *(u16 *)(ext + 2);
    u16 more = off & 1;
    u16 offset = (off >> 3) & 0x1FFF;
    s32 junk1, junk2;
    if (more && ((left - 8) & 7)) {
        if (offset == 0) {
            err.mType = 4;
            err.mCode = 0;
            err.mParam = 4;
            fn_800886D4(&err, ip, plen, ifp);
        }
        return NULL;
    }
    return (Ip6InBuf *)fn_80093B3C(ip, plen - (left - 8), left - 8, 0x3C, *(u32 *)(ext + 4), src, junk1, junk2, ifp);
}

/* The datagram as a two-piece list: the headers, then the payload. */
static inline Ip6InBuf *Ip6InWrap(u8 *ip, u8 *ext, s16 left, s16 plen) {
    Ip6InBuf *b = (Ip6InBuf *)fn_80081C44();
    if (b == NULL) {
        return NULL;
    }
    b->mCount = 0;
    b->mLen = plen;
    b->mPieces[b->mCount].mLen = plen - left;
    fn_800818FC(&b->mPieces[b->mCount].mCur, ip, plen - left);
    b->mCount++;
    b->mPieces[b->mCount].mLen = left;
    fn_800818FC(&b->mPieces[b->mCount].mCur, ext);
    b->mCount++;
    return b;
}

/* IPv6 input: checks the header, walks the extension headers (hop-by-hop,
 * routing, fragment, destination options), and hands the payload to
 * ICMPv6, TCP, UDP and the raw sockets; ICMPv6 errors for what it can't
 * take. */
s32 fn_8008B4A8(u8 *ip, s16 len, s16 ifp){
    AveAddr src;
    AveAddr dst;
    Ip6InErr err;
    u8 *ext;
    u8 nxt;
    s16 left;
    s16 plen;
    u8 *nxtp;
    s16 frag;
    s16 delivered;
    Ip6InBuf *m;

    if (len < 0x28 || fn_8008FBCC(ifp) == NULL) {
        goto bad;
    }
    if ((ip[0] & 0xF0) != 0x60) {
        return -1;
    }
    plen = MIN(*(u16 *)(ip + 4) + 0x28, len);
    if ((s16)fn_8008EB7C(ifp) == 0 && fn_8008EB9C((s32)(ip + 0x18)) < 0 && fn_8008FEA0(ip + 0x18) == 0) {
        if (fn_8008BA90(ip, (s32)ip, plen, ifp) == 0) {
            return 0;
        }
        return -1;
    }
    src.mFamily = 6;
    fn_80074960(src.mAddr, ip + 8, 0x10);
    dst.mFamily = 6;
    fn_80074960(dst.mAddr, ip + 0x18, 0x10);
    nxt = ip[6];
    left = plen - 0x28;
    ext = ip + 0x28;
    nxtp = ip + 6;
    frag = 0;
    delivered = 0;
    for (;;) {
        if (nxt == 0x3B) {
            return 0;
        }
        if (left < 8) {
            err.mType = 4;
            err.mCode = 1;
            err.mParam = nxtp - ip;
            fn_800886D4(&err, ip, plen, ifp);
            goto bad;
        }
        switch (nxt) {
        case 0:
            if (Ip6InHopOpts(ext, left, plen, ip, ifp, nxtp) < 0) {
                goto bad;
            }
            break;
        case 0x2B:
            break;
        case 0x2C:
            m = Ip6InFrag(ext, left, plen, ip, ifp, &src);
            if (m == NULL) {
                return -1;
            }
            nxt = ext[0];
            frag = 1;
            goto deliver;
        case 0x3C:
            if (Ip6InDstOpts(ext, left, plen, ip, ifp) < 0) {
                goto bad;
            }
            break;
        case 1:
        case 4:
        case 0x32:
        case 0x33:
            goto bad;
        case 6:
        case 0x11:
        case 0x3A:
        default:
            goto deliver;
        }
        nxtp = ext;
        nxt = ext[0];
        {
            s32 n = (ext[1] + 1) * 8;
            left -= n;
            ext += n;
        }
    }

deliver:
    if (frag == 0) {
        if ((m = Ip6InWrap(ip, ext, left, plen)) == NULL) {
            return -0x101;
        }
    }
    switch (nxt) {
    case 0x3A:
        if (fn_800882E4(m, src.mAddr, dst.mAddr, ip[7], ifp) < 0) {
            goto fail;
        }
        delivered = 1;
        break;
    case 6:
        if (fn_80096910(m, &src, &dst) < 0) {
            goto fail;
        }
        goto done;
    case 0x11: {
        s16 r = fn_8009C528(m, &src, &dst, ifp);
        if (r >= 0) {
            goto done;
        }
        if (r == -2) {
            err.mType = 1;
            err.mCode = 4;
            err.mParam = 0;
            fn_800886D4(&err, ip, plen, ifp);
        }
        goto fail;
    }
    }
    {
        Ip6InRawTab *g = (Ip6InRawTab *)lbl_804A22B8;
        Ip6InRaw *r = g->mTable;
        s16 k;
        for (k = 0; k < g->mCount; k++, r++) {
            if (r->mUsed == 1 && r->mProto == nxt && r->mRecv != 0 &&
                (fn_8008FEBC(r->mLocal) != 0 || fn_80090004((s32)r->mLocal, (s32)src.mAddr) == 0) &&
                (fn_8008FEBC(r->mRemote) != 0 || fn_80090004((s32)r->mRemote, (s32)dst.mAddr) == 0)) {
                fn_8009D138(m, src.mAddr, dst.mAddr, r->mRecv, k);
                delivered = 1;
            }
        }
    }
    if (delivered == 1) {
    done:
        if (frag == 1) {
            fn_80093AD4(m);
        }
        fn_80081BF8(m);
        return 0;
    }
    if (frag != 1) {
        err.mType = 4;
        err.mCode = 1;
        err.mParam = nxtp - ip;
        fn_800886D4(&err, ip, plen, ifp);
    }
fail:
    if (frag == 1) {
        fn_80093AD4(m);
    }
    fn_80081BF8(m);
bad:
    return -1;
}

/* An ICMPv6 error to send back (8 bytes): type, code, pointer/MTU. */
typedef struct Icmp6Err {
    /* 0x0 */ u8 mType;
    /* 0x1 */ u8 mCode;
    /* 0x2 */ u8 unk2[2];
    /* 0x4 */ s32 mParam;
} Icmp6Err;

/* Forwards the IPv6 packet h (len bytes with its 0x28-byte header): runs
 * its hop-by-hop options, checks the hop limit, the route and the MTU
 * (answering with ICMPv6 errors unless it is a later fragment), then sends
 * the payload on. */
s16 fn_8008BA90(h, arg1, len, arg)
u8 * h;
s32 arg1;
s16 len;
s32 arg;
{
    volatile struct {
        u32 m0;
        u16 m4;
        u8 mHops;
        u8 mNext;
    } info;
    u8 addrs[0x20];
    Icmp6Err e2;
    Icmp6Err e1;
    u8 *pkt = (u8 *)arg1;
    s32 total;
    s32 plen;
    s16 rem;
    u8 *ext;
    u8 *prev;
    s16 frag;
    u32 fragoff;
    u8 nxt;
    s16 r;
    s16 hl;
    u8 *rt;
    u8 *hop;
    IoList *io;
    s32 res;

    total = len;
    plen = total - 0x28;
    rem = plen;
    ext = pkt + 0x28;
    prev = pkt + 6;
    frag = 0;
    info.m0 = *(u32 *)h;
    info.m4 = *(u16 *)h;
    info.mNext = h[6];
    info.mHops = h[7];
    nxt = h[6];
    while (rem >= 8) {
        switch (nxt) {
        case 0:
            if (rem + 0x28 != total) {
                e1.mType = 4;
                e1.mCode = 1;
                e1.mParam = prev - pkt;
                fn_800886D4(&e1, pkt, len, arg);
                r = -1;
            } else {
                hl = ((ext[1] + 1) << 3) - 2;
                if (hl > rem) {
                    r = -1;
                } else if (fn_8008BE08(ext + 2, hl, (s32)pkt, len, arg) < 0) {
                    r = -1;
                } else {
                    r = 0;
                }
            }
            if (r < 0) {
                return -1;
            }
            prev = ext;
            nxt = ext[0];
            rem -= (ext[1] + 1) << 3;
            ext += (ext[1] + 1) << 3;
            continue;
        case 0x2C:
            frag = 1;
            fragoff = *(u16 *)(ext + 2) & 0xFFF8;
            break;
        }
        rem = 0;
    }
    if (info.mHops == 0 || --info.mHops == 0) {
        if (frag == 0 || fragoff == 0) {
            e2.mType = 3;
            e2.mCode = 0;
            e2.mParam = 0;
            fn_800886D4(&e2, pkt, len, arg);
        }
        return -1;
    }
    if ((rt = fn_8008E714(h + 0x18, (s32)(h + 8))) == 0) {
        if (frag == 0 || fragoff == 0) {
            e2.mType = 1;
            e2.mCode = 0;
            e2.mParam = 0;
            fn_800886D4(&e2, pkt, len, arg);
        }
        return -1;
    }
    switch (*(s16 *)(rt + 2)) {
    case 1:
        hop = h + 0x18;
        break;
    case 2:
    case 3:
        hop = rt + 0x18;
        break;
    }
    r = fn_8008D37C(*(s16 *)(rt + 6));
    if (len > r) {
        if (frag == 0 || fragoff == 0) {
            e2.mType = 2;
            e2.mCode = 0;
            e2.mParam = r;
            fn_800886D4(&e2, pkt, len, arg);
        }
        return -1;
    }
    if ((io = (IoList *)fn_80081C44()) == 0) {
        return -1;
    }
    io->mCount = 0;
    io->unk8 = plen;
    io->mVecs[io->mCount].mLen = plen;
    fn_800818FC(&io->mVecs[io->mCount].mCur, pkt + 0x28);
    io->mCount++;
    fn_80074960(addrs, h + 8, 0x10);
    fn_80074960(addrs + 0x10, h + 0x18, 0x10);
    if ((s16)fn_8008FEA0(hop) == 0 && fn_8008EB5C(*(s16 *)(rt + 6)) != 0) {
        res = fn_80090C08(io, hop, addrs, *(s16 *)(rt + 6));
    } else {
        res = fn_8008C058(io, (struct Ip6SendOpt *)addrs, *(s16 *)(rt + 6), 0);
    }
    fn_80081BF8(io);
    return res;
}

/* Walks len bytes of IPv6 options at opt (pkt: the packet's IPv6 header):
 * pads are skipped, and so is an unknown option whose top bits say skip;
 * the others drop the packet, some with a parameter problem report
 * (code 2, pointing at the option). */
s16 fn_8008BE08(opt, len, pkt, arg3, arg4)
u8 * opt;
s16 len;
s32 pkt;
s32 arg3;
s32 arg4;
{
    struct {
        u8 mType;
        u8 mCode;
        s32 mPtr;
    } err;
    s32 n;

    while (len > 0) {
        switch (opt[0]) {
        case 0:
            len--;
            opt++;
            break;
        case 1:
            n = opt[1] + 2;
            len -= n;
            opt += n;
            break;
        default:
            switch (opt[0] & 0xC0) {
            case 0x00:
                n = opt[1] + 2;
                len -= n;
                opt += n;
                break;
            case 0xC0:
                if (fn_8008FEA0((u8 *)(pkt + 0x18)) != 0) {
                    return -1;
                }
            case 0x80:
                err.mType = 4;
                err.mCode = 2;
                err.mPtr = opt - (u8 *)pkt;
                fn_800886D4(&err, pkt, arg3, arg4);
            case 0x40:
            default:
                return -1;
            }
            break;
        }
    }
    if (len != 0) {
        return -1;
    }
    return 0;
}

/* The addresses and options of one IPv6 send (passed on by address). */
typedef struct SendInfo {
    /* 0x00 */ u8 mSrc[16];
    /* 0x10 */ u8 mDst[16];
    /* 0x20 */ s32 mFlow;
    /* 0x24 */ s16 mClass;
    /* 0x26 */ u8 mHops;
    /* 0x27 */ s8 mNext;
} SendInfo;

#pragma push
#pragma optimization_level 1
s16 fn_8008BF48(s32 arg0, u8 *dst, u8 *src, u8 *opts, s8 next) {
    u8 local[0xC];
    SendInfo info;
    u8 *route;
    u8 *hop;

    route = fn_8008E714(dst, (s32)src);
    if (route == NULL) {
        return -6;
    }
    if (FIELD(route, s16 *, 2) == 1) {
        hop = dst;
    } else {
        hop = route + 0x18;
    }
    if (opts == NULL) {
        fn_80074940(local, 0, 0xC);
        opts = local;
    }
    info.mFlow = FIELD(opts, s32 *, 4);
    info.mClass = FIELD(opts, u8 *, 0);
    info.mHops = FIELD(opts, u8 *, 8);
    info.mNext = next;
    fn_80074960(info.mSrc, src, 0x10);
    fn_80074960(info.mDst, dst, 0x10);
    if (fn_8008FEA0(hop) == 0 && fn_8008EB5C(FIELD(route, s16 *, 6)) != 0) {
        return fn_80090C08(arg0, hop, &info, FIELD(route, s16 *, 6));
    }
    return fn_8008C058((IoList *)arg0, (struct Ip6SendOpt *)&info, FIELD(route, s16 *, 6), 0);
}
#pragma pop

/* An IPv6 header (0x28 bytes). */
typedef struct Ip6Hdr {
    u32 mVtcFlow;      /* version, traffic class, flow label */
    u16 mPlen;         /* 0x04 */
    u8 mNxt;           /* 0x06 */
    u8 mHlim;          /* 0x07 */
    u8 mSrc[0x10];     /* 0x08 */
    u8 mDst[0x10];     /* 0x18 */
} Ip6Hdr;

/* A send's IPv6 options: the addresses, flow label, traffic class, hop
 * limit and next header (0 picks the defaults). */
typedef struct Ip6SendOpt {
    u8 mSrc[0x10];
    u8 mDst[0x10];     /* 0x10 */
    u32 mFlow;         /* 0x20 */
    u16 mTc;           /* 0x24 */
    u8 mHlim;          /* 0x26 */
    u8 mNxt;           /* 0x27 */
} Ip6SendOpt;

/* IPv6 output: puts the header before the payload in list and sends it
 * (fragmenting when it is over the path MTU), to a multicast group or a
 * neighbour. */
s16 fn_8008C058(IoList *list, Ip6SendOpt *o, s16 ifn, s32 arg3) {
    u8 *g = lbl_804A22B8;
    u32 plen = list->unk8;
    Ip6Hdr *h = (Ip6Hdr *)(g + 0x18);
    s16 mtu;
    u32 room;

    if (plen == 0) {
        return 0;
    }
    h->mVtcFlow = 0;
    if (o->mFlow != 0) {
        h->mVtcFlow = o->mFlow & 0xFFFFF;
    } else {
        h->mVtcFlow = FIELD(g, u32 *, 0x10);
    }
    if (o->mTc != 0) {
        *(u16 *)h |= o->mTc & 0xFF0;
    } else {
        *(u16 *)h |= FIELD(g, u16 *, 0xC);
    }
    *(u8 *)h = 0x60;
    h->mPlen = plen;
    h->mNxt = o->mNxt;
    if (o->mHlim != 0) {
        h->mHlim = o->mHlim;
    } else {
        h->mHlim = g[0x14];
    }
    fn_80074960(h->mSrc, o->mSrc, 0x10);
    fn_80074960(h->mDst, o->mDst, 0x10);
    mtu = fn_8008D0F4(o->mDst, ifn);
    if (mtu < 0) {
        return mtu;
    }
    room = mtu - 0x28;
    FIELD(g, s32 *, 8)++;
    if (plen > room) {
        return fn_8008C21C((u8 *)list, (u8 *)h, ifn, arg3, room);
    }
    list->unk8 += 0x28;
    list->mVecs[list->mCount].mLen = 0x28;
    fn_800818FC(&list->mVecs[list->mCount].mCur, h, 0x28);
    list->mCount++;
    if (fn_8008FEA0(o->mDst) != 0) {
        return fn_8008C768((s32)list, (s32)o->mDst, ifn);
    }
    return fn_8008C6EC((s32)list, arg3, ifn);
}

s16 fn_8008C21C(u8 *arg0, u8 *arg1, s16 arg2, s32 arg3, u32 arg4) {
    s16 j;
    IoVec *src;
    s16 k;
    Frag6List fl;
    s32 off;
    s16 i;
    Frag6Hdr fh;
    IoList *pkt = (IoList *)arg0;
    s16 left;
    IoVec *dst;
    u32 room;
    u32 t;
    s16 r;

    if (arg4 < 8) {
        return -6;
    }
    fh.mNext = arg1[6];
    fh.mRes = 0;
    room = (arg4 - 8) & 0xFFF8;
    fh.mOff = 0;
    off = 0;
    fh.mId = ((u32 *)lbl_804A22B8)[2];
    arg1[6] = 0x2C;
    while (pkt->unk8 != 0) {
        fl.mTotal = 0;
        fl.mCount = 0;
        i = pkt->mCount - 1;
        src = (IoVec *)((u8 *)pkt + i * 12);
        while (i >= 0) {
            t = fl.mTotal + src[1].mLen;
            if (t >= room) {
                fl.mTotal = room;
                fl.mCount++;
                break;
            }
            fl.mTotal = t;
            fl.mCount++;
            src--;
            i--;
        }
        j = fl.mCount - 1;
        k = pkt->mCount - 1;
        left = fl.mTotal;
        src = (IoVec *)((u8 *)pkt + k * 12);
        dst = (IoVec *)((u8 *)&fl + j * 12);
        while (j >= 0 && left > 0) {
            fn_80074960(&dst[1].mCur, &src[1].mCur, 8);
            if (left < src[1].mLen) {
                fl.mVecs[j].mLen = left;
                pkt->unk8 -= left;
                pkt->mVecs[k].mLen -= left;
                fn_800817EC(&pkt->mVecs[k].mCur, left);
                break;
            }
            dst[1].mLen = src[1].mLen;
            dst--;
            j--;
            k--;
            left -= src[1].mLen;
            pkt->unk8 -= src[1].mLen;
            src[1].mLen = 0;
            src--;
            pkt->mCount--;
        }
        fh.mOff = off & 0xFFF8;
        if (pkt->unk8 != 0) {
            fh.mOff |= 1;
        }
        t = fl.mTotal;
        fl.mTotal = t + 8;
        off += (s16)t;
        fl.mVecs[fl.mCount].mLen = 8;
        fn_800818FC(&fl.mVecs[fl.mCount].mCur, &fh, 8);
        fl.mCount++;
        *(s16 *)(arg1 + 4) = fl.mTotal;
        fl.mTotal += 0x28;
        fl.mVecs[fl.mCount].mLen = 0x28;
        fn_800818FC(&fl.mVecs[fl.mCount].mCur, arg1, 0x28);
        fl.mCount++;
        if (fn_8008FEA0(arg1 + 0x18) != 0) {
            r = fn_8008C768((s32)&fl, (s32)(arg1 + 0x18), arg2);
        } else {
            r = fn_8008C6EC((s32)&fl, arg3, arg2);
        }
        if (r < 0) {
            return r;
        }
    }
    return r;
}

u16 fn_8008C4F0(u8 *src, u8 *dst, s8 nh, u8 *l, s16 flag) {
    struct {
        u8 mSrc[0x10];
        u8 mDst[0x10];
        u32 mLen;
        u8 mZero[3];
        u8 mNext;
    } ph;
    u32 sum;

    fn_80074960(ph.mSrc, src, 0x10);
    fn_80074960(ph.mDst, dst, 0x10);
    ph.mZero[0] = 0;
    ph.mZero[1] = 0;
    ph.mZero[2] = 0;
    ph.mNext = nh;
    if (flag == 0) {
        ph.mLen = (u16)(*(s32 *)(l + 8) - *(s16 *)(l + 0xC));
    } else {
        ph.mLen = (u16)*(s32 *)(l + 8);
    }
    sum = fn_80094760(&ph, 0x14);
    sum += (u16)fn_8008150C(l, flag);
    sum = (sum >> 16) + (sum & 0xFFFF);
    sum += sum >> 16;
    return ~sum;
}

s32 fn_8008C5DC(void) {
    u8 *st = lbl_804A22F8;

    fn_80094C80(fn_8008C7E4);
    fn_80094C80(fn_8008D098);
    fn_80073344(st);
    FIELD(st, s16 *, 0) = 0;
    FIELD(st, s16 *, 2) = 0;
    FIELD(st, s16 *, 4) = 0;
    return 0;
}

s32 fn_8008C63C(void) {
    fn_80073348(lbl_804A22F8);
    fn_80074940(FIELD(lbl_804A22F8, s32 *, 0x18), 0, FIELD(lbl_804A22F8, s16 *, 0) * 0x2A);
    fn_80074940(FIELD(lbl_804A22F8, s32 *, 0x1C), 0, FIELD(lbl_804A22F8, s16 *, 2) * 0x2A);
    fn_80074940(FIELD(lbl_804A22F8, s32 *, 0x20), 0, FIELD(lbl_804A22F8, s16 *, 4) * 0x2C);
    fn_80074940(FIELD(lbl_804A22F8, s32 *, 0x24), 0, FIELD(lbl_804A22F8, s16 *, 0x14) * 0x16);
    fn_80094D08(0x3E8, 1, fn_8008C7E4);
    fn_80094D08(0x3E8, 1, fn_8008D098);
    return 0;
}

s16 fn_8008C6EC(s32 arg0, s32 arg1, s16 arg2) {
    u8 *temp_r3;

    if ((arg2 < 0) || (arg2 >= (s16) FIELD(lbl_804A22F8, s16 *, 2))) {
        return -0x10A;
    }
    temp_r3 = (u8 *) (FIELD(lbl_804A22F8, u8 **, 0x1C) + (arg2 * 0x30));
    if ((s16) FIELD(temp_r3, s16 *, 0) != 1) {
        return -6;
    }
    return fn_80084B30(arg2, FIELD(temp_r3, s16 *, 2), 0, arg1, arg0);
}

s16 fn_8008C768(s32 arg0, s32 arg1, s16 arg2) {
    u8 *temp_r3;

    if ((arg2 < 0) || (arg2 >= (s16) FIELD(lbl_804A22F8, s16 *, 2))) {
        return -0x10A;
    }
    temp_r3 = (u8 *) (FIELD(lbl_804A22F8, u8 **, 0x1C) + (arg2 * 0x30));
    if ((s16) FIELD(temp_r3, s16 *, 0) != 1) {
        return -6;
    }
    return fn_80084B30(arg2, FIELD(temp_r3, s16 *, 2), 2, arg1, arg0);
}

/* An IPv6 address of an interface (on its list): state 1 tentative, 3
 * preferred, 2 deprecated, 0 gone. */
typedef struct Nd6AddrEnt {
    s16 m0;
    u8 mAddr[0x10];   /* 0x02 */
    s16 mPLen;        /* 0x12 */
    s16 mState;       /* 0x14 */
    s16 mDup;         /* 0x16 */
    u8 pad18[2];
    s16 mScope;       /* 0x1A */
    s16 mProbes;      /* 0x1C */
    s16 mTimer;       /* 0x1E */
    u32 mValid;       /* 0x20 */
    u32 mPreferred;   /* 0x24 */
    struct Nd6AddrEnt *mNext; /* 0x28 */
} Nd6AddrEnt;
/* An interface's IPv6 state (0x30 bytes). */
typedef struct Nd6IfEnt {
    s16 mUsed;        /* 0x00 */
    u8 pad2[2];
    u8 mAddr[0x10];   /* 0x04 */
    s16 mPLen;        /* 0x14 */
    s16 mState;       /* 0x16 */
    s16 mDup;         /* 0x18 */
    u8 pad1A[2];
    s16 mScope;       /* 0x1C */
    s16 mProbes;      /* 0x1E */
    s16 mTimer;       /* 0x20 */
    s16 mSolicits;    /* 0x22 */
    s16 mSolTimer;    /* 0x24 */
    u8 pad26[6];
    Nd6AddrEnt *mAddrs; /* 0x2C */
} Nd6IfEnt;
typedef struct Nd6TickGlob {
    u8 pad0[2];
    s16 mIfCount;     /* 0x02 */
    s16 mMaxAddrs;    /* 0x04 */
    u8 pad6[4];
    s16 mProbeIvl;    /* 0x0A */
    u8 padC[4];
    s16 mSolIvl;      /* 0x10 */
    u8 pad12[0xA];
    Nd6IfEnt *mIfs;   /* 0x1C */
} Nd6TickGlob;
typedef struct Nd6Prefix {
    u8 *mAddr;
    s16 mLen;
} Nd6Prefix;

void fn_8008C7E4(void) {
    Nd6Prefix pf;
    s16 fn_80090F04(u8 *addr, s16 ifn);
    s32 fn_80090FB8(s16 ifn);
    Nd6TickGlob *g;
    s16 i;
    s16 k;
    Nd6IfEnt *e;
    Nd6AddrEnt *a;

    g = (Nd6TickGlob *)lbl_804A22F8;
    for (i = 0, e = g->mIfs; i < g->mIfCount; i++, e++) {
        if (e->mUsed != 1 || i == 0) {
            continue;
        }
        switch (e->mState) {
        case 1:
            if (e->mProbes > 0) {
                if (e->mTimer > 0) {
                    e->mTimer--;
                } else {
                    fn_80090F04(e->mAddr, i);
                    e->mProbes--;
                    e->mTimer = g->mProbeIvl;
                }
            } else {
                if (e->mDup == 0) {
                    e->mState = 4;
                } else {
                    e->mState = 3;
                }
                pf.mAddr = e->mAddr;
                pf.mLen = e->mPLen;
                fn_8008CAB4(i, 0, (u8 *)&pf);
            }
            break;
        }
        if (e->mSolicits > 0 && e->mState != 0) {
            if (e->mSolTimer > 0) {
                e->mSolTimer--;
            } else {
                fn_80090FB8(i);
                e->mSolicits--;
                e->mSolTimer = g->mSolIvl;
            }
        }
        for (a = e->mAddrs, k = 0; a != NULL && k < g->mMaxAddrs; a = a->mNext, k++) {
            switch (a->mState) {
            case 0:
            case 4:
                break;
            case 1:
                if (a->mProbes > 0) {
                    if (a->mTimer > 0) {
                        a->mTimer--;
                    } else {
                        fn_80090F04(a->mAddr, i);
                        a->mProbes--;
                        a->mTimer = g->mProbeIvl;
                    }
                } else {
                    if (a->mDup == 0) {
                        a->mState = 4;
                    } else {
                        a->mState = 3;
                    }
                    pf.mAddr = a->mAddr;
                    pf.mLen = a->mPLen;
                    fn_8008CAB4(i, 0, (u8 *)&pf);
                }
                break;
            case 3:
                if (a->mPreferred != 0xFFFFFFFF && a->mPreferred != 0) {
                    a->mPreferred--;
                    if (a->mPreferred == 0) {
                        a->mState = 2;
                    }
                }
                if (a->mValid != 0xFFFFFFFF && a->mValid != 0) {
                    a->mValid--;
                    if (a->mValid == 0) {
                        a->mState = 0;
                    }
                }
                break;
            case 2:
                if (a->mValid != 0xFFFFFFFF && a->mValid != 0) {
                    a->mValid--;
                    if (a->mValid == 0) {
                        a->mState = 0;
                    }
                }
                break;
            }
        }
    }
}

#pragma explicit_zero_data on
__declspec(section ".data") static s32 sIp6Pad = 0; /* the zero word between two jump tables in the original .data */
#pragma explicit_zero_data off

s32 fn_8008CAB4(s16 arg0, u32 arg1, u8 *arg2) {
    s32 *temp_r28;
    s32 sp24;
    s32 sp44;
    s32 sp34;
    s32 sp5C;
    s16 var_r0_10;
    u8 *gb = (u8 *)lbl_804A22F8;
    u8 *var_r28;
    u8 *var_r29;
    s16 var_r30;
    s32 *temp_r25_2;
    s16 temp_r3;
    s16 var_r0;
    s32 sp14;
    s16 var_r0_2;
    s16 var_r0_3;
    s16 var_r0_4;
    s16 var_r0_5;
    s16 var_r0_6;
    s16 var_r0_7;
    s16 var_r0_8;
    s16 var_r0_9;
    s16 var_r25;
    s16 var_r27;
    s16 var_r27_2;
    s16 var_r27_3;
    s32 *temp_r28_2;
    s16 var_r3;
    s32 temp_r3_10;
    s32 temp_r3_11;
    s32 temp_r3_2;
    s32 temp_r3_3;
    s32 temp_r3_4;
    s32 temp_r3_5;
    s32 temp_r3_6;
    s32 temp_r3_7;
    s32 temp_r3_8;
    s32 temp_r3_9;
    u8 *temp_r25;
    u8 *var_r26;
    u8 *var_r26_2;
    u8 *var_r26_3;
    s32 *temp_r26;
    s16 temp_r28_3;

    if ((arg0 < 0) || (arg0 >= (s16) FIELD_B(gb, s16 *, 2))) {
        return -0x10A;
    }
    temp_r25 = (u8 *) (FIELD_B(gb, u8 **, 0x1C) + (arg0 * 0x30));
    if ((s16) FIELD_B(temp_r25, s16 *, 0) != 1) {
        return -2;
    }
    var_r3 = 1;
    if ((u32) FIELD_B(temp_r25, u32 *, 0x28) != 0U) {
        var_r3 = fn_8009F444(arg0, arg1, arg2);
    }
    switch (arg1) {
    case 0:
        var_r26 = FIELD_B(gb, u8 **, 0x18);
        var_r25 = 0;
loop_29:
        if (var_r25 < (s16) FIELD_B(gb, s16 *, 0)) {
            if (((s16) FIELD_B(var_r26, s16 *, 0) == 1) && ((s16) FIELD_B(var_r26, s16 *, 2) == 0)) {
                temp_r3 = FIELD_B(var_r26, s16 *, 0x28);
                if (temp_r3 == (s16) FIELD_B(arg2, s16 *, 4)) {
                    temp_r3_2 = fn_80074920(var_r26 + 0x18, FIELD_B(arg2, s32 **, 0), 0x10);
                    if (temp_r3_2 < 0) {
                        var_r0 = -1;
                    } else if (temp_r3_2 > 0) {
                        var_r0 = 1;
                    } else {
                        var_r0 = 0;
                    }
                    if (var_r0 == 0) {
                        FIELD_B(var_r26, s16 *, 2) = 1;
                    }
                } else if (temp_r3 == 0x80) {
                    temp_r3_3 = fn_80074920(var_r26 + 8, FIELD_B(arg2, s32 **, 0), 0x10);
                    if (temp_r3_3 < 0) {
                        var_r0_2 = -1;
                    } else if (temp_r3_3 > 0) {
                        var_r0_2 = 1;
                    } else {
                        var_r0_2 = 0;
                    }
                    if (var_r0_2 == 0) {
                        FIELD_B(var_r26, s16 *, 2) = 1;
                    }
                }
            }
            var_r25 += 1;
            var_r26 += 0x2A;
            goto loop_29;
        }
        break;
    case 1:
        if ((s16) FIELD_B(temp_r25, s16 *, 0x20) > 0) {
            FIELD_B(temp_r25, s16 *, 0x20) = 0;
        }
        break;
    case 2:
        if (var_r3 == 1) {
            fn_8008DAC8(arg2, arg0);
        }
        break;
    case 3:
        FIELD_B(lbl_804A22B8, u8 *, 0x14) = (u8) FIELD_B(arg2, s16 *, 4);
        break;
    case 4:
        FIELD_B(temp_r25, s16 *, 0x26) = (s16) (s32) FIELD_B(arg2, s16 *, 4);
        break;
    case 5:
        if (var_r3 == 1) {
            fn_80074940(&sp5C, 0, 0x10);
            fn_8008E92C((s32)((u8*)&sp5C), (s16)(0), (u8 *)(FIELD_B(arg2, s32 **, 0)), (s16)(arg0), (s16)(2), (s16)(4));
        }
        break;
    case 6:
        if (var_r3 == 1) {
            fn_80074940(&sp5C, 0, 0x10);
            temp_r28 = FIELD_B(arg2, s32 **, 0);
            fn_80090048((u8 *)((u8*)&sp44), (s16)(0), (u8 *)((u8*)&sp5C));
            var_r30 = FIELD_B(gb, s16 *, 0);
            var_r29 = FIELD_B(gb, u8 **, 0x18);
loop_57:
            if (var_r30 <= 0) {

            } else if (((s16) FIELD_B(var_r29, s16 *, 0) == 1) && ((s16) FIELD_B(var_r29, s16 *, 0x28) == 0)) {
                temp_r3_4 = fn_80074920(var_r29 + 8, &sp44, 0x10);
                if (temp_r3_4 < 0) {
                    var_r0_3 = -1;
                } else if (temp_r3_4 > 0) {
                    var_r0_3 = 1;
                } else {
                    var_r0_3 = 0;
                }
                if (var_r0_3 == 0) {
                    temp_r3_5 = fn_80074920(var_r29 + 0x18, temp_r28, 0x10);
                    if (temp_r3_5 < 0) {
                        var_r0_4 = -1;
                    } else if (temp_r3_5 > 0) {
                        var_r0_4 = 1;
                    } else {
                        var_r0_4 = 0;
                    }
                    if (var_r0_4 == 0) {
                        FIELD_B(var_r29, s16 *, 0) = 0;
                    } else {
                        goto block_56;
                    }
                } else {
                    goto block_56;
                }
            } else {
block_56:
                var_r30 -= 1;
                var_r29 += 0x2A;
                goto loop_57;
            }
        }
        break;
    case 7:
        if (var_r3 == 1) {
            fn_80074940(&sp5C, 0, 0x10);
            temp_r26 = FIELD_B(arg2, s32 **, 0);
            fn_80090048((u8 *)((u8*)&sp34), (s16)(0), (u8 *)((u8*)&sp5C));
            var_r27 = FIELD_B(gb, s16 *, 0);
            var_r28 = FIELD_B(gb, u8 **, 0x18);
loop_77:
            if (var_r27 > 0) {
                if (((s16) FIELD_B(var_r28, s16 *, 0) == 1) && ((s16) FIELD_B(var_r28, s16 *, 0x28) == 0)) {
                    temp_r3_6 = fn_80074920(var_r28 + 8, &sp34, 0x10);
                    if (temp_r3_6 < 0) {
                        var_r0_5 = -1;
                    } else if (temp_r3_6 > 0) {
                        var_r0_5 = 1;
                    } else {
                        var_r0_5 = 0;
                    }
                    if (var_r0_5 == 0) {
                        temp_r3_7 = fn_80074920(var_r28 + 0x18, temp_r26, 0x10);
                        if (temp_r3_7 < 0) {
                            var_r0_6 = -1;
                        } else if (temp_r3_7 > 0) {
                            var_r0_6 = 1;
                        } else {
                            var_r0_6 = 0;
                        }
                        if (var_r0_6 == 0) {
                            FIELD_B(var_r28, s16 *, 0) = 0;
                        } else {
                            goto block_76;
                        }
                    } else {
                        goto block_76;
                    }
                } else {
block_76:
                    var_r27 -= 1;
                    var_r28 += 0x2A;
                    goto loop_77;
                }
            }
            fn_8008E92C((s32)((u8*)&sp5C), (s16)(0), (u8 *)((s32 *) FIELD_B(arg2, s16 *, 4)), (s16)(arg0), (s16)(2), (s16)(4));
        }
        break;
    case 9:
        if (var_r3 == 1) {
            fn_80074940(&sp5C, 0, 0x10);
            temp_r28_2 = FIELD_B(arg2, s32 **, 0);
            fn_80090048((u8 *)((u8*)&sp24), (s16)(0), (u8 *)((u8*)&sp5C));
            var_r27_2 = FIELD_B(gb, s16 *, 0);
            var_r26_2 = FIELD_B(gb, u8 **, 0x18);
loop_97:
            if (var_r27_2 <= 0) {

            } else if (((s16) FIELD_B(var_r26_2, s16 *, 0) == 1) && ((s16) FIELD_B(var_r26_2, s16 *, 0x28) == 0)) {
                temp_r3_8 = fn_80074920(var_r26_2 + 8, &sp24, 0x10);
                if (temp_r3_8 < 0) {
                    var_r0_7 = -1;
                } else if (temp_r3_8 > 0) {
                    var_r0_7 = 1;
                } else {
                    var_r0_7 = 0;
                }
                if (var_r0_7 == 0) {
                    temp_r3_9 = fn_80074920(var_r26_2 + 0x18, temp_r28_2, 0x10);
                    if (temp_r3_9 < 0) {
                        var_r0_8 = -1;
                    } else if (temp_r3_9 > 0) {
                        var_r0_8 = 1;
                    } else {
                        var_r0_8 = 0;
                    }
                    if (var_r0_8 == 0) {
                        FIELD_B(var_r26_2, s16 *, 0) = 0;
                    } else {
                        goto block_96;
                    }
                } else {
                    goto block_96;
                }
            } else {
block_96:
                var_r27_2 -= 1;
                var_r26_2 += 0x2A;
                goto loop_97;
            }
        }
        break;
    case 10:
        if (var_r3 == 1) {
            temp_r28_3 = FIELD_B(arg2, s16 *, 4);
            temp_r25_2 = FIELD_B(arg2, s32 **, 8);
            fn_80090048((u8 *)((u8*)&sp14), (s16)(temp_r28_3), (u8 *)(FIELD_B(arg2, s32 **, 0)));
            var_r27_3 = FIELD_B(gb, s16 *, 0);
            var_r26_3 = FIELD_B(gb, u8 **, 0x18);
loop_117:
            if (var_r27_3 > 0) {
                if (((s16) FIELD_B(var_r26_3, s16 *, 0) == 1) && ((s16) FIELD_B(var_r26_3, s16 *, 0x28) == temp_r28_3)) {
                    temp_r3_10 = fn_80074920(var_r26_3 + 8, &sp14, 0x10);
                    if (temp_r3_10 < 0) {
                        var_r0_9 = -1;
                    } else if (temp_r3_10 > 0) {
                        var_r0_9 = 1;
                    } else {
                        var_r0_9 = 0;
                    }
                    if (var_r0_9 == 0) {
                        temp_r3_11 = fn_80074920(var_r26_3 + 0x18, temp_r25_2, 0x10);
                        if (temp_r3_11 < 0) {
                            var_r0_10 = -1;
                        } else if (temp_r3_11 > 0) {
                            var_r0_10 = 1;
                        } else {
                            var_r0_10 = 0;
                        }
                        if (var_r0_10 == 0) {
                            FIELD_B(var_r26_3, s16 *, 0) = 0;
                        } else {
                            goto block_116;
                        }
                    } else {
                        goto block_116;
                    }
                } else {
block_116:
                    var_r27_3 -= 1;
                    var_r26_3 += 0x2A;
                    goto loop_117;
                }
            }
            fn_8008E92C((s32)(FIELD_B(arg2, s32 **, 0)), (s16)(0x80), (u8 *)(FIELD_B(arg2, s32 **, 0xC)), (s16)(arg0), (s16)(3), (s16)(4));
        }
        break;
    case 12:
        break;
    }
    return 0;
}

/* a 0x16-byte entry of the table at lbl_804A22F8 + 0x24 */
typedef struct AgeEntry {
    /* 0x00 */ s16 mState;
    /* 0x02 */ u8 unk2[0x12];
    /* 0x14 */ s16 mTimer;
} AgeEntry;

/* the state at lbl_804A22F8 (only the fields named so far) */
typedef struct NdState {
    /* 0x00 */ u8 unk0[0x14];
    /* 0x14 */ s16 mAgeCount;
    /* 0x16 */ u8 unk16[0xE];
    /* 0x24 */ AgeEntry* mAges;
} NdState;
#define gNdState (*(NdState*)lbl_804A22F8)

void fn_8008D098(void) {
    s16 i;
    AgeEntry* e = gNdState.mAges;

    for (i = 0; i < gNdState.mAgeCount; i++, e++) {
        if (e->mState == 1) {
            if (e->mTimer > 0) {
                e->mTimer--;
            } else {
                e->mState = 0;
            }
        }
    }
}

static inline s16 Ip6IsLinkLocalMtu(u8 *a) {
    if (a[0] != 0xFE) {
        return 0;
    }
    if (!(a[1] & 0x80) || (a[1] & 0x40)) {
        return 0;
    }
    return 1;
}

static inline s16 Ip6IsMcast(u8 *a) {
    s16 r;
    if (a[0] == 0xFF) {
        r = 1;
    } else {
        r = 0;
    }
    return r;
}

static inline s16 Ip6CmpMtu(u8 *a, u8 *b) {
    s32 r = fn_80074920(a, b, 0x10);
    if (r < 0) {
        return -1;
    }
    if (r > 0) {
        return 1;
    }
    return 0;
}

s16 fn_8008D0F4(arg0, arg1)
u8 * arg0;
s16 arg1;
{
    u8 *tbl;
    u8 *ifp;
    u8 *freeE;
    s16 mtu;
    s16 i;
    u8 *e;
    u8 *oldE;
    s32 fill[2];

    tbl = lbl_804A22F8;
    freeE = NULL;
    oldE = NULL;
    ifp = *(u8 **)(tbl + 0x1C) + arg1 * 0x30;
    if (Ip6IsLinkLocalMtu(arg0)) {
        return *(s16 *)(ifp + 0x26);
    }
    e = *(u8 **)(tbl + 0x24);
    for (i = 0; i < *(s16 *)(tbl + 0x14); i++, e += 0x16) {
        if (*(s16 *)e != 1) {
            if (freeE == NULL) {
                freeE = e;
            }
        } else if (Ip6CmpMtu(e + 2, arg0) == 0) {
            if (*(s16 *)(e + 0x12) > (mtu = *(s16 *)(ifp + 0x26))) {
                if (mtu < 0x28) {
                    return -6;
                }
                *(s16 *)(e + 0x12) = mtu;
            }
            *(s16 *)(e + 0x14) = *(s16 *)(tbl + 0x16);
            return *(s16 *)(e + 0x12);
        } else if (oldE == NULL) {
            oldE = e;
        } else if (*(s16 *)(e + 0x14) < *(s16 *)(oldE + 0x14)) {
            oldE = e;
        }
    }
    if (freeE == NULL) {
        freeE = oldE;
    }
    if (*(s16 *)(ifp + 0x26) < 0x28) {
        return -6;
    }
    *(s16 *)freeE = 1;
    *(s16 *)(freeE + 0x14) = *(s16 *)(tbl + 0x16);
    fn_80074960(freeE + 2, arg0, 0x10);
    *(s16 *)(freeE + 0x12) = *(s16 *)(ifp + 0x26);
    return *(s16 *)(freeE + 0x12);
}

/* An IPv6 path MTU cache entry (0x16 bytes). */
typedef struct Pmtu6Ent {
    s16 mUsed;        /* 0x00 */
    u8 mAddr[0x10];   /* 0x02 */
    s16 mMtu;         /* 0x12 */
    s16 mTimer;       /* 0x14 */
} Pmtu6Ent;

/* Lowers the path MTU cached for addr to mtu (a Packet Too Big) and
 * restarts its timer; -1 when the MTU is too small or addr is unknown. */
s32 fn_8008D29C(u8 *addr, s16 mtu) {
    u8 *g = lbl_804A22F8;
    s16 i;
    Pmtu6Ent *e;
    s16 c;
    s32 r;

    if (mtu < 0x28) {
        return -1;
    }
    e = FIELD(g, Pmtu6Ent **, 0x24);
    for (i = 0; i < FIELD(g, s16 *, 0x14); i++, e++) {
        if (e->mUsed == 1) {
            r = fn_80074920(e->mAddr, addr, 0x10);
            if (r < 0) {
                c = -1;
            } else if (r > 0) {
                c = 1;
            } else {
                c = 0;
            }
            if (c == 0) {
                if (mtu >= 0x500 && mtu < e->mMtu) {
                    e->mMtu = mtu;
                }
                e->mTimer = FIELD(g, s16 *, 0x16);
                return 0;
            }
        }
    }
    return -1;
}

s16 fn_8008D37C(s16 arg0) {
    u8 *temp_r3;

    if ((arg0 < 0) || (arg0 >= (s16) FIELD(lbl_804A22F8, s16 *, 2))) {
        return -0x10A;
    }
    temp_r3 = (u8 *) (FIELD(lbl_804A22F8, u8 **, 0x1C) + (arg0 * 0x30));
    if ((s16) FIELD(temp_r3, s16 *, 0) != 1) {
        return -2;
    }
    return FIELD(temp_r3, s16 *, 0x26);
}

/* Picks the source address for dst on interface n: of the interface's
 * addresses in dst's scope, the one sharing the longest prefix with it. */
s32 fn_8008D3CC(u8 *out, u8 *dst, s16 n) {
    Nd6TickGlob *g = (Nd6TickGlob *)lbl_804A22F8;
    u8 *best = NULL;
    s32 bestLen = 0;
    Nd6IfEnt *ifp;
    Nd6AddrEnt *a;
    s16 scope;
    s32 len;
    s16 k;

    if (n < 0 || n >= g->mIfCount) {
        return -6;
    }
    ifp = &g->mIfs[n];
    scope = fn_8008F86C(dst);
    if (ifp->mUsed == 1) {
        if (ifp->mScope == scope) {
            len = fn_8008F6C8(ifp->mAddr, dst);
            if ((s16)len > 0) {
                bestLen = len;
                best = ifp->mAddr;
            }
        } else {
            bestLen = 0;
            best = ifp->mAddr;
        }
        for (a = ifp->mAddrs, k = 0; a != NULL && k < g->mMaxAddrs; a = a->mNext, k++) {
            if (a->mScope == scope) {
                len = fn_8008F6C8(a->mAddr, dst);
                if ((s16)len > (s16)bestLen) {
                    bestLen = len;
                    best = a->mAddr;
                }
            }
        }
    }
    if (best == NULL) {
        return -6;
    }
    fn_80074960(out, best, 0x10);
    return 0;
}

/* The default-router list as 0x1C-byte records (type 6, address, the two
 * lifetimes and a flag word), written to the caller's cursor: the router
 * entry first, then its list of prefixes. */
typedef struct {
    s32 mType;
    u8 mAddr[16];
    s16 mA;
    s16 mB;
    s32 mC;
} Nd6Rec;
typedef struct Nd6PfxNode {
    u8 pad0[2];
    u8 mAddr[16];        /* 0x02 */
    s16 mA;              /* 0x12 */
    u8 pad14[4];
    s16 mB;              /* 0x18 */
    u8 pad1A[0x28 - 0x1A];
    struct Nd6PfxNode *mNext; /* 0x28 */
} Nd6PfxNode;
typedef struct {
    s16 mState;          /* 0x00 */
    s16 mIf;             /* 0x02 */
    u8 mAddr[16];        /* 0x04 */
    s16 mA;              /* 0x14 */
    u8 pad16[4];
    s16 mB;              /* 0x1A */
    u8 pad1C[0x28 - 0x1C];
    s32 mC;              /* 0x28 */
    Nd6PfxNode *mPfx;    /* 0x2C */
} Nd6RtrEnt;
typedef struct {
    u8 pad0[2];
    s16 mRtrCount;       /* 0x02 */
    s16 mPfxMax;         /* 0x04 */
    u8 pad6[0x1C - 6];
    Nd6RtrEnt *mRtrs;    /* 0x1C */
} Nd6RtrGlob;

s32 fn_8008D508(idx, cur, len, arg3)
    s16 idx;
    BufCursor *cur;
    s16 len;
    s32 arg3;
{
    Nd6RtrGlob *g;
    u8 *addr;
    s16 i;
    s32 count;
    Nd6RtrEnt *ent;
    Nd6PfxNode *node;
    Nd6Rec rec;
    BufCursor bc;

    g = (Nd6RtrGlob *)lbl_804A22F8;
    if (idx < 0 || idx >= g->mRtrCount) {
        return -0x10A;
    }
    ent = &g->mRtrs[idx];
    if (ent->mState != 1) {
        return -2;
    }
    if ((u32)len < 0x1C) {
        return -2;
    }
    addr = rec.mAddr;
    rec.mType = 6;
    fn_80074960(addr, ent->mAddr, 0x10);
    rec.mA = ent->mA;
    rec.mB = ent->mB;
    rec.mC = ent->mC;
    fn_800818FC(&bc, &rec);
    fn_8008190C(cur, &bc, 0x1C);
    fn_800817EC(cur, 0x1C);
    node = ent->mPfx;
    count = 1;
    i = 0;
    for (len -= 0x1C; (u32)len >= 0x1C && node != NULL && i < g->mPfxMax; len -= 0x1C) {
        rec.mType = 6;
        fn_80074960(addr, node->mAddr, 0x10);
        rec.mA = node->mA;
        rec.mB = node->mB;
        rec.mC = 0;
        fn_800818FC(&bc, &rec);
        fn_8008190C(cur, &bc, 0x1C);
        fn_800817EC(cur, 0x1C);
        node = node->mNext;
        count++;
        i++;
    }
    if (fn_80084E84(idx, ent->mIf) <= 6) {
        fn_80084E00(idx, ent->mIf, arg3);
    }
    return count;
}

/* An IPv6 interface address (0x2C bytes): in use, its prefix and a link. */
typedef struct Nd6Addr {
    /* 0x00 */ s16 mState;
    /* 0x02 */ u8 mAddr[0x10];
    /* 0x12 */ s16 m12;
    /* 0x14 */ u8 unk14[0x14];
    /* 0x28 */ struct Nd6Addr *mNext;
} Nd6Addr;

/* An IPv6 interface (0x30 bytes). */
typedef struct Nd6If {
    /* 0x00 */ s16 mState;
    /* 0x02 */ s16 mIf;
    /* 0x04 */ u8 mAddr[0x10];   /* the link-local address */
    /* 0x14 */ s16 m14;
    /* 0x16 */ u8 unk16[0x10];
    /* 0x26 */ s16 m26;
    /* 0x28 */ Nd6Addr *m28;
    /* 0x2C */ Nd6Addr *mAddrs;
} Nd6If;

/* A route (0x2A bytes): destination, gateway, interface, prefix length. */
typedef struct Nd6Route {
    /* 0x00 */ s16 mState;
    /* 0x02 */ u8 unk2[4];
    /* 0x06 */ s16 mIf;
    /* 0x08 */ u8 mDst[0x10];
    /* 0x18 */ u8 mGate[0x10];
    /* 0x28 */ s16 mPrefix;
} Nd6Route;

/* The IPv6 state (lbl_804A22F8) as fn_8008D6C0 sees it. */
typedef struct Nd6State {
    /* 0x00 */ s16 mRouteCount;
    /* 0x02 */ s16 mIfCount;
    /* 0x04 */ s16 mAddrMax;
    /* 0x06 */ u8 unk6[0x12];
    /* 0x18 */ Nd6Route *mRoutes;
    /* 0x1C */ Nd6If *mIfs;
} Nd6State;

static __inline s16 AddrCmp(void *a, void *b) {
    s32 r = fn_80074920(a, b, 0x10);
    return r < 0 ? -1 : (r > 0 ? 1 : 0);
}

/* Removes interface idx's addresses, its routes and its multicast groups. */
s32 fn_8008D6C0(s16 idx) {
    s16 k;
    u8 dst2[0x10];
    Nd6Route *r;
    u8 gate[0x10];
    Nd6State *st = (Nd6State *)lbl_804A22F8;
    Nd6If *ifp;
    Nd6Addr *a;
    Nd6Addr *next;
    u8 grp[0x10];
    s16 n;
    u8 dst[0x10];
    s16 ok;

    if (idx < 0 || idx >= st->mIfCount) {
        return -0x10A;
    }
    ifp = &st->mIfs[idx];
    if (ifp->mState != 1) {
        return 0;
    }
    a = ifp->mAddrs;
    k = 0;
    while (a != 0 && k < st->mAddrMax) {
        if (fn_800852A8(idx) == 0) {
            if (st->mIfCount <= 0) {
                ok = 0;
            } else if (st->mIfs[0].mState != 1) {
                ok = 0;
            } else {
                fn_80074960(gate, st->mIfs[0].mAddr, 0x10);
                ok = 1;
            }
            if (ok != 0) {
                fn_80090048(dst, 0x80, a->mAddr);
                n = st->mRouteCount;
                r = st->mRoutes;
                while (n > 0) {
                    if (r->mState == 1 && r->mPrefix == 0x80 && AddrCmp(r->mDst, dst) == 0 && AddrCmp(r->mGate, gate) == 0) {
                        r->mState = 0;
                        break;
                    }
                    n--;
                    r++;
                }
            }
        }
        fn_80084D64(idx, ifp->mIf, 2, a->mAddr);
        fn_8008FC14(grp, a->mAddr);
        fn_80084CC8(idx, ifp->mIf, 2, grp);
        next = a->mNext;
        a->mState = 0;
        fn_80074940(a->mAddr, 0, 0x10);
        a->m12 = 0;
        k++;
        a->mNext = 0;
        a = next;
    }
    if (fn_800852A8(idx) == 0) {
        if (st->mIfCount <= 0) {
            ok = 0;
        } else if (st->mIfs[0].mState != 1) {
            ok = 0;
        } else {
            fn_80074960(gate, st->mIfs[0].mAddr, 0x10);
            ok = 1;
        }
        if (ok != 0) {
            fn_80090048(dst2, 0x80, ifp->mAddr);
            n = st->mRouteCount;
            r = st->mRoutes;
            while (n > 0) {
                if (r->mState == 1 && r->mPrefix == 0x80 && AddrCmp(r->mDst, dst2) == 0 && AddrCmp(r->mGate, gate) == 0) {
                    r->mState = 0;
                    break;
                }
                n--;
                r++;
            }
        }
    }
    n = st->mRouteCount;
    r = st->mRoutes;
    while (n > 0) {
        if (r->mState == 1 && r->mIf == idx) {
            r->mState = 0;
        }
        r++;
        n--;
    }
    fn_8008FC14(grp, ifp->mAddr);
    fn_80084CC8(idx, ifp->mIf, 2, grp);
    fn_8008FCCC(grp, 2);
    fn_80084CC8(idx, ifp->mIf, 2, grp);
    fn_8008FCCC(grp, 1);
    fn_80084CC8(idx, ifp->mIf, 2, grp);
    fn_80085010(idx, ifp->mIf);
    ifp->mState = 0;
    ifp->mIf = 0;
    ifp->m26 = 0;
    fn_80074940(ifp->mAddr, 0, 0x10);
    ifp->m14 = 0;
    ifp->mAddrs = 0;
    ifp->m28 = 0;
    return 0;
}

s16 fn_8008DAC8(arg0, arg1)
u8 * arg0;
s16 arg1;
{
    s32 sp5C;
    s32 sp54;
    s32 sp44;
    s32 sp34;
    s32 sp20;
    s32 sp10;
    s32 *temp_r20;
    s32 var_r21_2;
    s16 temp_r0_2;
    s16 temp_r21;
    s16 temp_r23;
    s16 temp_r3;
    s16 var_r0;
    s16 var_r0_2;
    s16 var_r0_3;
    s16 var_r0_4;
    s16 var_r0_5;
    s16 var_r0_6;
    s16 var_r0_7;
    s16 var_r21;
    s16 var_r21_3;
    s16 var_r21_4;
    s16 var_r22;
    s16 var_r22_2;
    s16 var_r4;
    s16 var_r4_2;
    s32 temp_r0;
    s32 temp_r3_2;
    s32 temp_r3_3;
    s32 temp_r3_6;
    s32 temp_r3_7;
    s32 temp_r3_8;
    s32 temp_r3_9;
    s32 temp_r4;
    u32 temp_r0_4;
    u32 temp_r3_4;
    u8 *temp_r6;
    u8 *temp_r0_3;
    u8 *temp_r0_5;
    u8 *temp_r0_6;
    u8 *temp_r30;
    u8 *temp_r3_5;
    u8 *var_r20;
    u8 *var_r20_2;
    u8 *var_r25;
    u8 *var_r29;
    u8 *var_r31;

    var_r29 = 0 /* saved_reg_r29: uninitialized in the original too (checked, tools/linkall/check.py) */;
    if ((arg1 <= 0) || (arg1 >= (s16) FIELD(lbl_804A22F8, s16 *, 2))) {
        return -0x10A;
    }
    temp_r30 = FIELD(lbl_804A22F8, u8 **, 0x1C) + (arg1 * 0x30);
    if ((s16) FIELD(temp_r30, s16 *, 0) != 1) {
        return -2;
    }
    fn_80074940(&sp54, 0, 8);
    temp_r3 = fn_8008510C(arg1, &sp5C);
    if (temp_r3 < 0) {
        return temp_r3;
    }
    temp_r21 = FIELD(arg0, s16 *, 4);
    temp_r20 = FIELD(arg0, s32 **, 0);
    if (temp_r21 > 0) {
        temp_r0 = temp_r21 / 8;
        fn_80074960(&sp54, temp_r20, (s16) temp_r0);
        if ((temp_r0_2 = FIELD(arg0, s16 *, 4) % 8) != 0) {
            temp_r6 = (u8*)&sp54 + (s16) temp_r0;
            temp_r4 = 0xFF >> temp_r0_2;
            *temp_r6 = ((u8) temp_r4 & *temp_r6) | (*(temp_r20 + (s16) temp_r0) & ~(u8) temp_r4);
        }
    }
    temp_r3_2 = fn_80074920(&sp54, temp_r30 + 4, 0x10);
    if (temp_r3_2 < 0) {
        var_r0 = -1;
    } else if (temp_r3_2 > 0) {
        var_r0 = 1;
    } else {
        var_r0 = 0;
    }
    if (var_r0 == 0) {
        return 0;
    }
    temp_r0_3 = FIELD(temp_r30, u8 **, 0x2C);
    if (temp_r0_3 != NULL) {
        var_r25 = temp_r0_3;
        var_r21 = 0;
        var_r22_2 = 0;
loop_36:
        if ((var_r25 != NULL) && (var_r22_2 < (s16) FIELD(lbl_804A22F8, s16 *, 4))) {
            if ((s16) FIELD(var_r25, s16 *, 0x16) == 0) {
                temp_r3_3 = fn_80074920(&sp54, var_r25 + 2, 0x10);
                if (temp_r3_3 < 0) {
                    var_r0_2 = -1;
                } else if (temp_r3_3 > 0) {
                    var_r0_2 = 1;
                } else {
                    var_r0_2 = 0;
                }
                if (var_r0_2 == 0) {
                    var_r21 = 1;
                }
            } else if (((s16) FIELD(arg0, s16 *, 4) == (s16) FIELD(var_r25, s16 *, 0x12)) && (fn_800903A8(FIELD(arg0, u8 **, 0), var_r25 + 2, FIELD(arg0, s16 *, 4)) == 0)) {
                temp_r0_4 = FIELD(arg0, u32 *, 0xC);
                var_r21 = 1;
                if ((temp_r0_4 > 0x1C20U) || (temp_r3_4 = FIELD(var_r25, u32 *, 0x20), ((temp_r0_4 > temp_r3_4) != 0))) {
                    FIELD(var_r25, u32 *, 0x20) = temp_r0_4;
                    FIELD(var_r25, s32 *, 0x24) = (s32) FIELD(arg0, s32 *, 8);
                } else if ((temp_r3_4 > 0x1C20U) || (temp_r0_4 > temp_r3_4)) {
                    FIELD(var_r25, u32 *, 0x20) = 0x1C20U;
                }
            }
            var_r25 = FIELD(var_r25, u8 **, 0x28);
            var_r22_2 += 1;
            goto loop_36;
        }
        if (var_r21 != 0) {
            return 0;
        }
        goto block_40;
    }
block_40:
    var_r31 = FIELD(lbl_804A22F8, u8 **, 0x20);
    var_r4 = 0;
loop_44:
    if (var_r4 < (s16) FIELD(lbl_804A22F8, s16 *, 4)) {
        if ((s16) FIELD(var_r31, s16 *, 0) == 0) {
            FIELD(var_r31, s16 *, 0) = 1;
        } else {
            var_r4 += 1;
            var_r31 += 0x2C;
            goto loop_44;
        }
    }
    if (var_r4 >= (s16) FIELD(lbl_804A22F8, s16 *, 4)) {
        return -0x10A;
    }
    var_r22 = fn_80084D64(arg1, FIELD(temp_r30, s16 *, 2), 1, &sp54);
    if (var_r22 < 0) {
        FIELD(var_r31, s16 *, 0) = 0;
        return var_r22;
    }
    fn_80074960(var_r31 + 2, &sp54, 0x10);
    FIELD(var_r31, s16 *, 0x12) = (s16) FIELD(arg0, s16 *, 4);
    FIELD(var_r31, s16 *, 0x16) = 1;
    FIELD(var_r31, s16 *, 0x18) = 0;
    FIELD(var_r31, s16 *, 0x1A) = fn_8008F86C((u8 *)((u8*)&sp54));
    if (fn_80085248(arg1) != 0) {
        FIELD(var_r31, s16 *, 0x14) = 1;
        var_r21_2 = 0;
        FIELD(var_r31, s16 *, 0x1C) = (s16) FIELD(lbl_804A22F8, s16 *, 8);
        FIELD(var_r31, s16 *, 0x1E) = (s16) FIELD(lbl_804A22F8, s16 *, 6);
    } else {
        FIELD(var_r31, s16 *, 0x14) = 3;
        var_r21_2 = 1;
        FIELD(var_r31, s16 *, 0x1C) = 0;
        FIELD(var_r31, s16 *, 0x1E) = 0;
    }
    var_r4_2 = 0;
    FIELD(var_r31, u32 *, 0x20) = (u32) FIELD(arg0, u32 *, 0xC);
    FIELD(var_r31, s32 *, 0x24) = (s32) FIELD(arg0, s32 *, 8);
    FIELD(var_r31, s32 *, 0x28) = 0;
    temp_r0_5 = FIELD(temp_r30, u8 **, 0x2C);
    if (temp_r0_5 == NULL) {
        FIELD(temp_r30, u8 **, 0x2C) = var_r31;
    } else {
        var_r29 = temp_r0_5;
loop_57:
        if (var_r4_2 < (s16) FIELD(lbl_804A22F8, s16 *, 4)) {
            temp_r0_6 = FIELD(var_r29, u8 **, 0x28);
            if (temp_r0_6 != NULL) {
                var_r29 = temp_r0_6;
                var_r4_2 += 1;
                goto loop_57;
            }
        }
        if ((void *) FIELD(var_r29, u8 **, 0x28) == NULL) {
            FIELD(var_r29, u8 **, 0x28) = var_r31;
        }
    }
    if ((s16) FIELD(lbl_804A22F8, s16 *, 2) <= 0) {
        var_r0_3 = 0;
    } else if ((s16) *FIELD(lbl_804A22F8, s16 **, 0x1C) != 1) {
        var_r0_3 = 0;
    } else {
        fn_80074960(&sp44, FIELD(lbl_804A22F8, s16 **, 0x1C) + 4, 0x10);
        var_r0_3 = 1;
    }
    if ((var_r0_3 == 0) || (var_r22 = fn_8008E92C((s32)((u8*)&sp54), (s16)(0x80), (u8 *)((u8*)&sp44), (s16)(0), (s16)(3), (s16)(1)), ((var_r22 < 0) == 0))) {
        temp_r3_5 = fn_8008E714((u8 *)((u8*)&sp54), (s32)((u8*)&sp54));
        if ((temp_r3_5 != NULL) && ((s16) FIELD(temp_r3_5, s16 *, 0x28) == (s16) FIELD(arg0, s16 *, 4))) {
            if ((s16) FIELD(temp_r3_5, s16 *, 6) == arg1) {
                goto block_72;
            }
            goto block_92;
        }
        var_r22 = fn_8008E92C((s32)((u8*)&sp54), (s16)(FIELD(arg0, s16 *, 4)), (u8 *)((u8*)&sp54), (s16)(arg1), (s16)(var_r21_2), (s16)(1));
        if (var_r22 >= 0) {
block_72:
            fn_8008FC14((u8 *)((u8*)&sp34), (u8 *)((u8*)&sp54));
            var_r22 = fn_80084CC8(arg1, FIELD(temp_r30, s16 *, 2), 1, &sp34);
            if (var_r22 >= 0) {
                return 0;
            }
            temp_r23 = FIELD(arg0, s16 *, 4);
            fn_80090048((u8 *)((u8*)&sp20), (s16)(temp_r23), (u8 *)((u8*)&sp54));
            var_r21_3 = FIELD(lbl_804A22F8, s16 *, 0);
            var_r20 = FIELD(lbl_804A22F8, u8 **, 0x18);
loop_91:
            if (var_r21_3 > 0) {
                if (((s16) FIELD(var_r20, s16 *, 0) == 1) && ((s16) FIELD(var_r20, s16 *, 0x28) == temp_r23)) {
                    temp_r3_6 = fn_80074920(var_r20 + 8, &sp20, 0x10);
                    if (temp_r3_6 < 0) {
                        var_r0_4 = -1;
                    } else if (temp_r3_6 > 0) {
                        var_r0_4 = 1;
                    } else {
                        var_r0_4 = 0;
                    }
                    if (var_r0_4 == 0) {
                        temp_r3_7 = fn_80074920(var_r20 + 0x18, &sp54, 0x10);
                        if (temp_r3_7 < 0) {
                            var_r0_5 = -1;
                        } else if (temp_r3_7 > 0) {
                            var_r0_5 = 1;
                        } else {
                            var_r0_5 = 0;
                        }
                        if (var_r0_5 == 0) {
                            FIELD(var_r20, s16 *, 0) = 0;
                        } else {
                            goto block_90;
                        }
                    } else {
                        goto block_90;
                    }
                } else {
block_90:
                    var_r21_3 -= 1;
                    var_r20 += 0x2A;
                    goto loop_91;
                }
            }
            goto block_92;
        }
block_92:
        if (fn_800852A8(arg1) == 0) {
            fn_80090048((u8 *)((u8*)&sp10), (s16)(0x80), (u8 *)((u8*)&sp54));
            var_r21_4 = FIELD(lbl_804A22F8, s16 *, 0);
            var_r20_2 = FIELD(lbl_804A22F8, u8 **, 0x18);
loop_110:
            if (var_r21_4 > 0) {
                if (((s16) FIELD(var_r20_2, s16 *, 0) == 1) && ((s16) FIELD(var_r20_2, s16 *, 0x28) == 0x80)) {
                    temp_r3_8 = fn_80074920(var_r20_2 + 8, &sp10, 0x10);
                    if (temp_r3_8 < 0) {
                        var_r0_6 = -1;
                    } else if (temp_r3_8 > 0) {
                        var_r0_6 = 1;
                    } else {
                        var_r0_6 = 0;
                    }
                    if (var_r0_6 == 0) {
                        temp_r3_9 = fn_80074920(var_r20_2 + 0x18, &sp44, 0x10);
                        if (temp_r3_9 < 0) {
                            var_r0_7 = -1;
                        } else if (temp_r3_9 > 0) {
                            var_r0_7 = 1;
                        } else {
                            var_r0_7 = 0;
                        }
                        if (var_r0_7 == 0) {
                            FIELD(var_r20_2, s16 *, 0) = 0;
                        } else {
                            goto block_109;
                        }
                    } else {
                        goto block_109;
                    }
                } else {
block_109:
                    var_r21_4 -= 1;
                    var_r20_2 += 0x2A;
                    goto loop_110;
                }
            }
        }
        goto block_111;
    }
block_111:
    fn_80084D64(arg1, FIELD(temp_r30, s16 *, 2), 2, &sp54);
    if ((void *) FIELD(temp_r30, u8 **, 0x2C) == var_r31) {
        FIELD(temp_r30, u8 **, 0x2C) = NULL;
    } else {
        FIELD(var_r29, s32 *, 0x28) = 0;
    }
    return var_r22;
}

s16 fn_8008E154(u8 *arg0, s16 arg1, s16 arg2, s16 arg3, s32 arg4) {
    s32 sp3C;
    s32 sp6B;
    s32 sp64;
    s32 sp5C;
    s32 sp4C;
    u8 *gb = (u8 *)lbl_804A22F8;
    s32 sp28;
    s32 sp18;
    s32 temp_r0;
    s16 temp_r0_2;
    s16 temp_r3;
    s16 temp_r3_2;
    s16 var_r0;
    s16 var_r0_2;
    s16 var_r0_3;
    s16 var_r0_4;
    s16 var_r23;
    s16 var_r24_2;
    s16 var_r25_2;
    s16 var_r26;
    s32 var_r25;
    s32 temp_r3_3;
    s32 temp_r3_4;
    s32 temp_r3_5;
    s32 temp_r3_6;
    s32 temp_r4;
    u8 *temp_r6;
    u8 *temp_r31;
    u8 *var_r23_2;
    u8 *var_r24;
    s32 unused0; /* frame filler */
    s32 unused1; /* frame filler */

    if ((arg3 < 0) || (arg3 >= (s16) FIELD(gb, s16 *, 2))) {
        return -0x10A;
    }
    temp_r31 = FIELD(gb, u8 **, 0x1C) + (arg3 * 0x30);
    if ((s16) FIELD(temp_r31, s16 *, 0) == 1) {
        return -2;
    }
    FIELD(temp_r31, s16 *, 0) = 1;
    fn_80074940(&sp5C, 0, 0x10);
    if (fn_80090204((u8 *)((u8*)&sp6B), (u8 *)(arg0 + 0xF), (s16)(0x80 - arg1)) != 0) {
        fn_80074960(&sp5C, arg0, 0x10);
        goto block_12;
    }
    temp_r3 = fn_8008510C(arg3, &sp64);
    if (temp_r3 < 0) {
        FIELD(temp_r31, s16 *, 0) = 0;
        return temp_r3;
    }
    if (arg1 > 0) {
        temp_r0 = arg1 / 8;
        fn_80074960(&sp5C, arg0, (s16) temp_r0);
        temp_r0_2 = arg1 % 8;
        if (temp_r0_2 != 0) {
            temp_r6 = (u8*)&sp5C + (s16) temp_r0;
            temp_r4 = 0xFF >> temp_r0_2;
            *temp_r6 = ((u8) temp_r4 & *temp_r6) | (*(arg0 + (s16) temp_r0) & ~(u8) temp_r4);
        }
    }
block_12:
    FIELD(temp_r31, s16 *, 2) = fn_80085090(arg3, 0x86DD, 0x10, &sp5C);
    if ((s16) FIELD(temp_r31, s16 *, 2) < 0) {
        FIELD(temp_r31, s16 *, 0) = 0;
        return FIELD(temp_r31, s16 *, 2);
    }
    temp_r3_2 = fn_80084F54(arg3);
    if (temp_r3_2 < (s16) FIELD(gb, s16 *, 0x12)) {
        FIELD(temp_r31, s16 *, 0) = 0;
        return -6;
    }
    FIELD(temp_r31, s16 *, 0x26) = temp_r3_2;
    fn_80074960(temp_r31 + 4, &sp5C, 0x10);
    FIELD(temp_r31, s16 *, 0x14) = arg1;
    FIELD(temp_r31, s16 *, 0x18) = 0;
    FIELD(temp_r31, s16 *, 0x1A) = arg2;
    FIELD(temp_r31, s16 *, 0x1C) = fn_8008F86C((u8 *)((u8*)&sp5C));
    if (fn_80085248(arg3) != 0) {
        FIELD(temp_r31, s16 *, 0x16) = 1;
        var_r25 = 0;
        FIELD(temp_r31, s16 *, 0x1E) = (s16) FIELD(gb, s16 *, 8);
        FIELD(temp_r31, s16 *, 0x20) = (s16) FIELD(gb, s16 *, 6);
    } else {
        FIELD(temp_r31, s16 *, 0x16) = 4;
        var_r25 = 1;
        FIELD(temp_r31, s16 *, 0x1E) = 0;
        FIELD(temp_r31, s16 *, 0x20) = 0;
    }
    if (fn_80085188(arg3) != 0) {
        FIELD(temp_r31, s16 *, 0x22) = (s16) FIELD(gb, s16 *, 0xE);
        FIELD(temp_r31, s16 *, 0x24) = (s16) FIELD(gb, s16 *, 0xC);
    } else {
        FIELD(temp_r31, s16 *, 0x22) = 0;
        FIELD(temp_r31, s16 *, 0x24) = 0;
    }
    FIELD(temp_r31, s32 *, 0x28) = arg4;
    var_r23 = 0;
    FIELD(temp_r31, s32 *, 0x2C) = 0;
    if (fn_800852A8(arg3) == 0) {
        if ((s16) FIELD(gb, s16 *, 2) <= 0) {

        } else if ((s16) *FIELD(gb, s16 **, 0x1C) != 1) {

        } else {
            fn_80074960(&sp4C, FIELD(gb, s16 **, 0x1C) + 4, 0x10);
            var_r23 = 1;
        }
        if ((var_r23 == 0) || (var_r26 = fn_8008E92C((s32)((u8*)&sp5C), (s16)(0x80), (u8 *)((u8*)&sp4C), (s16)(0), (s16)(3), (s16)(1)), ((var_r26 < 0) == 0))) {
            var_r26 = fn_8008E92C((s32)((u8*)&sp5C), (s16)(arg1), (u8 *)((u8*)&sp5C), (s16)(arg3), (s16)(var_r25), (s16)(1));
            if (var_r26 >= 0) {
                goto block_33;
            }
            goto block_55;
        }
        goto block_74;
    }
    var_r26 = fn_8008E92C((s32)((u8*)&sp5C), (s16)(arg1), (u8 *)((u8*)&sp5C), (s16)(arg3), (s16)(var_r25), (s16)(1));
    if (var_r26 >= 0) {
block_33:
        fn_8008FCCC((u8 *)((u8*)&sp3C), (s8)(1));
        var_r26 = fn_80084CC8(arg3, FIELD(temp_r31, s16 *, 2), 1, &sp3C);
        if (var_r26 >= 0) {
            fn_8008FCCC((u8 *)((u8*)&sp3C), (s8)(2));
            var_r26 = fn_80084CC8(arg3, FIELD(temp_r31, s16 *, 2), 1, &sp3C);
            if (var_r26 >= 0) {
                fn_8008FC14((u8 *)((u8*)&sp3C), (u8 *)((u8*)&sp5C));
                var_r26 = fn_80084CC8(arg3, FIELD(temp_r31, s16 *, 2), 1, &sp3C);
                if (var_r26 >= 0) {
                    return 0;
                }
            }
        }
        fn_80090048((u8 *)((u8*)&sp28), (s16)(arg1), (u8 *)((u8*)&sp5C));
        var_r25_2 = FIELD(gb, s16 *, 0);
        var_r24 = FIELD(gb, u8 **, 0x18);
loop_54:
        if (var_r25_2 > 0) {
            if (((s16) FIELD(var_r24, s16 *, 0) == 1) && ((s16) FIELD(var_r24, s16 *, 0x28) == arg1)) {
                temp_r3_3 = fn_80074920(var_r24 + 8, &sp28, 0x10);
                if (temp_r3_3 < 0) {
                    var_r0 = -1;
                } else if (temp_r3_3 > 0) {
                    var_r0 = 1;
                } else {
                    var_r0 = 0;
                }
                if (var_r0 == 0) {
                    temp_r3_4 = fn_80074920(var_r24 + 0x18, &sp5C, 0x10);
                    if (temp_r3_4 < 0) {
                        var_r0_2 = -1;
                    } else if (temp_r3_4 > 0) {
                        var_r0_2 = 1;
                    } else {
                        var_r0_2 = 0;
                    }
                    if (var_r0_2 == 0) {
                        FIELD(var_r24, s16 *, 0) = 0;
                    } else {
                        goto block_53;
                    }
                } else {
                    goto block_53;
                }
            } else {
block_53:
                var_r25_2 -= 1;
                var_r24 += 0x2A;
                goto loop_54;
            }
        }
        goto block_55;
    }
block_55:
    if (fn_800852A8(arg3) == 0) {
        fn_80090048((u8 *)((u8*)&sp18), (s16)(0x80), (u8 *)((u8*)&sp5C));
        var_r24_2 = FIELD(gb, s16 *, 0);
        var_r23_2 = FIELD(gb, u8 **, 0x18);
loop_73:
        if (var_r24_2 > 0) {
            if (((s16) FIELD(var_r23_2, s16 *, 0) == 1) && ((s16) FIELD(var_r23_2, s16 *, 0x28) == 0x80)) {
                temp_r3_5 = fn_80074920(var_r23_2 + 8, &sp18, 0x10);
                if (temp_r3_5 < 0) {
                    var_r0_3 = -1;
                } else if (temp_r3_5 > 0) {
                    var_r0_3 = 1;
                } else {
                    var_r0_3 = 0;
                }
                if (var_r0_3 == 0) {
                    temp_r3_6 = fn_80074920(var_r23_2 + 0x18, &sp4C, 0x10);
                    if (temp_r3_6 < 0) {
                        var_r0_4 = -1;
                    } else if (temp_r3_6 > 0) {
                        var_r0_4 = 1;
                    } else {
                        var_r0_4 = 0;
                    }
                    if (var_r0_4 == 0) {
                        FIELD(var_r23_2, s16 *, 0) = 0;
                    } else {
                        goto block_72;
                    }
                } else {
                    goto block_72;
                }
            } else {
block_72:
                var_r24_2 -= 1;
                var_r23_2 += 0x2A;
                goto loop_73;
            }
        }
    }
block_74:
    fn_80085010(arg3, FIELD(temp_r31, s16 *, 2));
    FIELD(temp_r31, s16 *, 0) = 0;
    FIELD(temp_r31, s16 *, 2) = 0;
    FIELD(temp_r31, s16 *, 0x26) = 0;
    fn_80074940(temp_r31 + 4, 0, 0x10);
    FIELD(temp_r31, s16 *, 0x14) = 0;
    return var_r26;
}

s32 fn_8008E6E0(u8 *arg0, s32 arg1) {
    if (fn_8008E714(arg0, arg1) != 0U) {
        return 1;
    }
    return 0;
}

/* The IPv6 route table (0x2A-byte entries at lbl_804A22F8 + 0x18). */
typedef struct {
    s16 mUsed;      /* 0x00 */
    s16 mType;      /* 0x02: 1 on-link, 2 router, 3 host */
    u8 pad4[2];
    s16 mIf;        /* 0x06 */
    u8 mAddr[0x20]; /* 0x08 */
    s16 mPrefix;    /* 0x28 */
} Rt6Ent;
typedef struct {
    s16 mCount;     /* 0x00 */
    u8 pad2[0x18 - 2];
    Rt6Ent *mRoutes; /* 0x18 */
} Rt6Glob;

static inline s16 Rt6IsLinkLocal(u8 *a) {
    s16 r;
    u8 b;
    if (a[0] != 0xFE) {
        r = 0;
    } else {
        b = a[1];
        if (!(b & 0x80) || (b & 0x40)) {
            r = 0;
        } else {
            r = 1;
        }
    }
    return r;
}

/* The route for dst: a host route at once, else the longest on-link
 * prefix, the longest router prefix, then the default router. */
u8 *fn_8008E714(u8 *dst, s32 ifp) {
    Rt6Glob *g;
    s16 i;
    Rt6Ent *e;
    Rt6Ent *link;
    Rt6Ent *rtr;
    Rt6Ent *def;
    s32 fill; /* the original's frame has one more word */

    g = (Rt6Glob *)lbl_804A22F8;
    link = NULL;
    rtr = NULL;
    def = NULL;
    i = 0;
    for (e = g->mRoutes; i < g->mCount; i++, e++) {
        if (e->mUsed != 1) {
            continue;
        }
        switch (e->mType) {
        case 3:
            if (fn_800903A8(e->mAddr, dst, e->mPrefix) == 0) {
                return (u8 *)e;
            }
            break;
        case 1:
            if (Ip6IsMcast(dst)) {
                if (fn_8008ECAC(ifp, e->mIf) != 0) {
                    link = e;
                }
            } else if (fn_800903A8(e->mAddr, dst, e->mPrefix) == 0) {
                if (Rt6IsLinkLocal(dst)) {
                    if (fn_8008ECAC(ifp, e->mIf) != 0) {
                        link = e;
                    }
                } else if (link == NULL) {
                    link = e;
                } else if (e->mPrefix > link->mPrefix) {
                    link = e;
                }
            }
            break;
        case 2:
            if (fn_8008FEBC(e->mAddr) != 0) {
                if (def == NULL) {
                    def = e;
                }
            } else if (fn_800903A8(e->mAddr, dst, e->mPrefix) == 0) {
                if (rtr == NULL) {
                    rtr = e;
                } else if (e->mPrefix > rtr->mPrefix) {
                    rtr = e;
                }
            }
            break;
        }
    }
    if (link != NULL) {
        return (u8 *)link;
    }
    if (rtr != NULL) {
        return (u8 *)rtr;
    }
    if (def != NULL) {
        return (u8 *)def;
    }
    return NULL;
}

s16 fn_8008E92C(s32 arg0, s16 arg1, u8 *arg2, s16 arg3, s16 arg4, s16 arg5) {
    u8 sp1C;
    s16 var_r0;
    s16 var_r0_2;
    s16 var_r0_3;
    s16 var_r29;
    s32 temp_r3;
    s32 temp_r3_2;
    u8 *var_r27;
    u8 *var_r28;

    if ((arg1 < 0) || (arg1 > 0x80)) {
        return -2;
    }
    if ((arg3 < 0) || (arg3 >= (s16) FIELD(lbl_804A22F8, s16 *, 2))) {
        return -2;
    }
    if ((arg4 != 1) && (arg4 != 2) && (arg4 != 3) && (arg4 != 0)) {
        return -2;
    }
    if ((arg5 != 1) && (arg5 != 2) && (arg5 != 3) && (arg5 != 4)) {
        return -2;
    }
    fn_80090048((u8 *)((u8*)&sp1C), (s16)(arg1), (u8 *)(arg0));
    var_r28 = FIELD(lbl_804A22F8, u8 **, 0x18);
    var_r27 = NULL;
    var_r29 = 0;
loop_41:
    if (var_r29 >= (s16) FIELD(lbl_804A22F8, s16 *, 0)) {
        goto block_42;
    }
    if ((s16) FIELD(var_r28, s16 *, 0) == 1) {
        if ((s16) FIELD(var_r28, s16 *, 0x28) == arg1) {
            temp_r3 = fn_80074920(var_r28 + 8, &sp1C, 0x10);
            if (temp_r3 < 0) {
                var_r0 = -1;
            } else if (temp_r3 > 0) {
                var_r0 = 1;
            } else {
                var_r0 = 0;
            }
            if (var_r0 == 0) {
                if (sp1C != 0xFE) {
                    var_r0_2 = 0;
                } else if (!(((u8*)&sp1C)[1] & 0x80) || (((u8*)&sp1C)[1] & 0x40)) {
                    var_r0_2 = 0;
                } else {
                    var_r0_2 = 1;
                }
                if (var_r0_2 != 0) {
                    temp_r3_2 = fn_80074920(var_r28 + 0x18, arg2, 0x10);
                    if (temp_r3_2 < 0) {
                        var_r0_3 = -1;
                    } else if (temp_r3_2 > 0) {
                        var_r0_3 = 1;
                    } else {
                        var_r0_3 = 0;
                    }
                    if (var_r0_3 == 0) {
                        goto block_38;
                    }
                    goto block_40;
                }
block_38:
                return -2;
            }
            goto block_40;
        }
block_40:
        var_r29 += 1;
        var_r28 += 0x2A;
        goto loop_41;
    }
    var_r27 = var_r28;
block_42:
    if (var_r27 == NULL) {
        return -0x108;
    }
    FIELD(var_r27, s16 *, 0) = 1;
    fn_80074960(var_r27 + 8, &sp1C, 0x10);
    fn_80074960(var_r27 + 0x18, arg2, 0x10);
    FIELD(var_r27, s16 *, 2) = arg4;
    FIELD(var_r27, s16 *, 4) = arg5;
    FIELD(var_r27, s16 *, 0x28) = arg1;
    FIELD(var_r27, s16 *, 6) = arg3;
    return 0;
}

s16 fn_8008EB5C(s32 n) {
    return fn_800851E8(n);
}

s32 fn_8008EB7C(s32 n) {
    return fn_800852A8(n);
}

s16 fn_8008EB9C(s32 arg0) {
    u8 *st;
    s16 i;
    s16 j;
    u8 *ifp;
    u8 *a;

    st = lbl_804A22F8;
    ifp = *(u8 **)(st + 0x1C);
    for (i = 0; i < *(s16 *)(st + 2); i++, ifp += 0x30) {
        if (*(s16 *)ifp == 1) {
            if (Ip6CmpMtu(ifp + 4, (u8 *)arg0) == 0) {
                return i;
            }
            for (a = *(u8 **)(ifp + 0x2C), j = 0; a != NULL && j < *(s16 *)(st + 4); a = *(u8 **)(a + 0x28), j++) {
                if (Ip6CmpMtu(a + 2, (u8 *)arg0) == 0) {
                    return i;
                }
            }
        }
    }
    return -6;
}

s16 fn_8008ECAC(s32 arg0, s16 arg1) {
    u8 *st;
    u8 *ifp;
    s16 j;
    u8 *a;

    st = lbl_804A22F8;
    if (arg1 < 0 || arg1 >= *(s16 *)(st + 2)) {
        return 0;
    }
    ifp = *(u8 **)(st + 0x1C);
    ifp += arg1 * 0x30;
    if (*(s16 *)ifp != 1) {
        return 0;
    }
    if (Ip6CmpMtu(ifp + 4, (u8 *)arg0) == 0) {
        return 1;
    }
    for (a = *(u8 **)(ifp + 0x2C), j = 0; a != NULL && j < *(s16 *)(st + 4); a = *(u8 **)(a + 0x28), j++) {
        if (Ip6CmpMtu(a + 2, (u8 *)arg0) == 0) {
            return 1;
        }
    }
    return 0;
}

s32 fn_8008EDE4(s32 arg0, s16 arg1) {
    u8 *st;
    u8 *ifp;
    s16 j;
    u8 *a;

    st = lbl_804A22F8;
    if (arg1 < 0 || arg1 >= *(s16 *)(st + 2)) {
        ifp = NULL;
    } else {
        ifp = *(u8 **)(st + 0x1C);
        ifp += arg1 * 0x30;
        if (*(s16 *)ifp != 1) {
            ifp = NULL;
        }
    }
    if (ifp == NULL) {
        return 0;
    }
    if (Ip6CmpMtu(ifp + 4, (u8 *)arg0) == 0) {
        if (*(s16 *)(ifp + 0x16) < 3) {
            return 0;
        }
        return 1;
    }
    for (a = *(u8 **)(ifp + 0x2C), j = 0; a != NULL && j < *(s16 *)(st + 4); a = *(u8 **)(a + 0x28), j++) {
        if (Ip6CmpMtu(a + 2, (u8 *)arg0) == 0) {
            if (*(s16 *)(a + 0x14) < 3) {
                return 0;
            }
            return 1;
        }
    }
    return 0;
}

s32 fn_8008EF50(s32 arg0, s16 arg1) {
    u8 *st;
    u8 *ifp;
    s16 j;
    u8 *a;

    st = lbl_804A22F8;
    if (arg1 < 0 || arg1 >= *(s16 *)(st + 2)) {
        ifp = NULL;
    } else {
        ifp = *(u8 **)(st + 0x1C);
        ifp += arg1 * 0x30;
        if (*(s16 *)ifp != 1) {
            ifp = NULL;
        }
    }
    if (ifp == NULL) {
        return 0;
    }
    if (Ip6CmpMtu(ifp + 4, (u8 *)arg0) == 0) {
        if (*(s16 *)(ifp + 0x16) < 2) {
            return 0;
        }
        return 1;
    }
    for (a = *(u8 **)(ifp + 0x2C), j = 0; a != NULL && j < *(s16 *)(st + 4); a = *(u8 **)(a + 0x28), j++) {
        if (Ip6CmpMtu(a + 2, (u8 *)arg0) == 0) {
            if (*(s16 *)(a + 0x14) < 2) {
                return 0;
            }
            return 1;
        }
    }
    return 0;
}

s32 fn_8008F0BC(s32 arg0, s16 arg1) {
    u8 *st;
    u8 *ifp;
    s16 j;
    u8 *a;

    st = lbl_804A22F8;
    if (arg1 < 0 || arg1 >= *(s16 *)(st + 2)) {
        ifp = NULL;
    } else {
        ifp = *(u8 **)(st + 0x1C);
        ifp += arg1 * 0x30;
        if (*(s16 *)ifp != 1) {
            ifp = NULL;
        }
    }
    if (ifp == NULL) {
        return 0;
    }
    if (Ip6CmpMtu(ifp + 4, (u8 *)arg0) == 0) {
        if (*(s16 *)(ifp + 0x16) == 1) {
            return 1;
        }
        return 0;
    }
    for (a = *(u8 **)(ifp + 0x2C), j = 0; a != NULL && j < *(s16 *)(st + 4); a = *(u8 **)(a + 0x28), j++) {
        if (Ip6CmpMtu(a + 2, (u8 *)arg0) == 0) {
            if (*(s16 *)(a + 0x14) == 1) {
                return 1;
            }
            return 0;
        }
    }
    return 0;
}

s32 fn_8008F228(u8 *arg0, s16 arg1) {
    u8 *st;
    u8 *ifp;
    s16 j;
    u8 *a;

    st = lbl_804A22F8;
    if (Ip6IsMcast(arg0) != 0) {
        return 0;
    }
    if (arg1 < 0 || arg1 >= *(s16 *)(st + 2)) {
        ifp = NULL;
    } else {
        ifp = *(u8 **)(st + 0x1C);
        ifp += arg1 * 0x30;
        if (*(s16 *)ifp != 1) {
            ifp = NULL;
        }
    }
    if (ifp == NULL) {
        return 0;
    }
    if (Ip6CmpMtu(ifp + 4, arg0) == 0) {
        if (!(*(s16 *)(ifp + 0x1A) & 1)) {
            return 0;
        }
        return 1;
    }
    for (a = *(u8 **)(ifp + 0x2C), j = 0; a != NULL && j < *(s16 *)(st + 4); a = *(u8 **)(a + 0x28), j++) {
        if (Ip6CmpMtu(a + 2, arg0) == 0) {
            if (!(*(s16 *)(a + 0x18) & 1)) {
                return 0;
            }
            return 1;
        }
    }
    return 0;
}

s32 fn_8008F3BC(u8 *arg0, s16 arg1) {
    u8 grp[0x10];
    u8 *st;
    u8 *ifp;
    s16 j;
    u8 *a;

    st = lbl_804A22F8;
    if (Ip6IsMcast(arg0) == 0) {
        return 0;
    }
    if (arg1 < 0 || arg1 >= *(s16 *)(st + 2)) {
        ifp = NULL;
    } else {
        ifp = *(u8 **)(st + 0x1C);
        ifp += arg1 * 0x30;
        if (*(s16 *)ifp != 1) {
            ifp = NULL;
        }
    }
    if (ifp == NULL) {
        return 0;
    }
    fn_8008FC14(grp, ifp + 4);
    if (Ip6CmpMtu(grp, arg0) == 0) {
        return 1;
    }
    for (a = *(u8 **)(ifp + 0x2C), j = 0; a != NULL && j < *(s16 *)(st + 4); a = *(u8 **)(a + 0x28), j++) {
        fn_8008FC14(grp, a + 2);
        if (Ip6CmpMtu(grp, arg0) == 0) {
            return 1;
        }
    }
    return 0;
}

static inline s16 Ip6IsLinkLocal(u8 *a) {
    s16 r;
    u8 b;
    if (a[0] != 0xFE) {
        r = 0;
    } else {
        b = a[1];
        if (!(b & 0x80) || (b & 0x40)) {
            r = 0;
        } else {
            r = 1;
        }
    }
    return r;
}

s32 fn_8008F540(u8 *arg0, s16 arg1) {
    s32 fill;
    u8 *st;
    u8 *ifp;
    s16 j;
    u8 *a;

    st = lbl_804A22F8;
    if (Ip6IsLinkLocal(arg0) == 0) {
        return 0;
    }
    if (arg1 < 0 || arg1 >= *(s16 *)(st + 2)) {
        ifp = NULL;
    } else {
        ifp = *(u8 **)(st + 0x1C);
        ifp += arg1 * 0x30;
        if (*(s16 *)ifp != 1) {
            ifp = NULL;
        }
    }
    if (ifp == NULL) {
        return 0;
    }
    if (Ip6CmpMtu(ifp + 4, arg0) == 0) {
        return 1;
    }
    for (a = *(u8 **)(ifp + 0x2C), j = 0; a != NULL && j < *(s16 *)(st + 4); a = *(u8 **)(a + 0x28), j++) {
        if (Ip6CmpMtu(a + 2, arg0) == 0) {
            return 1;
        }
    }
    return 0;
}

s32 fn_8008F6C8(u8 *a, u8 *b) {
    s16 i;
    s16 k;
    s32 n;

    n = 0;
    for (i = 0; i < 0x10; i++, a++, b++) {
        for (k = 0; k < 8; k++) {
            switch (k) {
            case 0:
                if ((*a & 0x80) != (*b & 0x80)) {
                    return n;
                }
                n++;
                break;
            case 1:
                if ((*a & 0x40) != (*b & 0x40)) {
                    return n;
                }
                n++;
                break;
            case 2:
                if ((*a & 0x20) != (*b & 0x20)) {
                    return n;
                }
                n++;
                break;
            case 3:
                if ((*a & 0x10) != (*b & 0x10)) {
                    return n;
                }
                n++;
                break;
            case 4:
                if ((*a & 0x8) != (*b & 0x8)) {
                    return n;
                }
                n++;
                break;
            case 5:
                if ((*a & 0x4) != (*b & 0x4)) {
                    return n;
                }
                n++;
                break;
            case 6:
                if ((*a & 0x2) != (*b & 0x2)) {
                    return n;
                }
                n++;
                break;
            case 7:
                if ((*a & 0x1) != (*b & 0x1)) {
                    return n;
                }
                n++;
                break;
            }
        }
    }
    return n;
}

s16 fn_8008F86C(u8 *arg0) {
    s16 var_r0;
    s16 var_r0_2;
    s16 var_r0_3;
    s16 var_r0_4;
    s32 temp_r0;
    u8 temp_r4;
    u8 temp_r4_2;
    u8 temp_r5;

    if ((temp_r5 = FIELD(arg0, u8 *, 0)) != 0xFE) {
        var_r0 = 0;
    } else {
        temp_r4 = FIELD(arg0, u8 *, 1);
        if (!(temp_r4 & 0x80) || (temp_r4 & 0x40)) {
            var_r0 = 0;
        } else {
            var_r0 = 1;
        }
    }
    if (var_r0 != 0) {
        return 2;
    }
    if (temp_r5 != 0xFE) {
        var_r0_2 = 0;
    } else {
        temp_r4_2 = FIELD(arg0, u8 *, 1);
        if (!(temp_r4_2 & 0x80) || !(temp_r4_2 & 0x40)) {
            var_r0_2 = 0;
        } else {
            var_r0_2 = 1;
        }
    }
    if (var_r0_2 != 0) {
        return 3;
    }
    if ((s32) (temp_r5 & 0xE0) != 0x20) {
        var_r0_3 = 0;
    } else {
        var_r0_3 = 1;
    }
    if (var_r0_3 != 0) {
        return 4;
    }
    if (temp_r5 == 0xFF) {
        var_r0_4 = 1;
    } else {
        var_r0_4 = 0;
    }
    if (var_r0_4 != 0) {
        temp_r0 = FIELD(arg0, u8 *, 1) & 0xF;
        switch (temp_r0) {                          /* irregular */
        case 2:
            return 2;
        case 5:
            return 3;
        case 1:
            return 1;
        default:
            return 4;
        }
    } else {
        if (fn_8008FD58(arg0 /* arity */) != 0) {
            return 1;
        }
        return 0;
    }
}

s16 fn_8008F9B4(s32 arg0, s16 arg1, s16 arg2) {
    s16 n;
    u8 *ifp;

    if (arg2 < 0 || arg2 >= *(s16 *)(lbl_804A22F8 + 2)) {
        ifp = NULL;
    } else {
        ifp = *(u8 **)(lbl_804A22F8 + 0x1C);
        ifp += arg2 * 0x30;
        if (*(s16 *)ifp != 1) {
            ifp = NULL;
        }
    }
    if (ifp == NULL) {
        return -0x10A;
    }
    n = fn_80084E84(arg2, *(s16 *)(ifp + 2));
    if (n < 0) {
        return n;
    }
    if (n > arg1) {
        return -2;
    }
    fn_80084E00(arg2, *(s16 *)(ifp + 2), arg0);
    return n;
}

s32 fn_8008FA84(u8 *arg0, s16 arg1) {
    u8 *st;
    u8 *ifp;
    s16 j;
    u8 *a;
    s16 n;

    st = lbl_804A22F8;
    if (arg1 < 0 || arg1 >= *(s16 *)(st + 2)) {
        ifp = NULL;
    } else {
        ifp = *(u8 **)(st + 0x1C);
        ifp += arg1 * 0x30;
        if (*(s16 *)ifp != 1) {
            ifp = NULL;
        }
    }
    if (ifp == NULL) {
        return -0x10A;
    }
    if (Ip6IsLinkLocal(ifp + 4) != 0) {
        fn_80074960(arg0, ifp + 4, 0x10);
        return 0;
    }
    a = *(u8 **)(ifp + 0x2C);
    j = 0;
    n = *(s16 *)(st + 4);
    for (; a != NULL && j < n; a = *(u8 **)(a + 0x28), j++) {
        if (Ip6IsLinkLocal(a + 2) != 0) {
            fn_80074960(arg0, a + 2, 0x10);
            return 0;
        }
    }
    return -0x10A;
}

u8 *fn_8008FBCC(arg0)
s16 arg0;
{
    u8 * temp_r3;

    if ((arg0 < 0) || (arg0 >= (s16) FIELD(lbl_804A22F8, s16 *, 2))) {
        return NULL;
    }
    temp_r3 = FIELD(lbl_804A22F8, u8 **, 0x1C) + (arg0 * 0x30);
    if (*(s16 *)temp_r3 != 1) {
        return NULL;
    }
    return temp_r3;
}

s32 fn_8008FC14(u8 *arg0, u8 *arg1) {
    FIELD(arg0, u8 *, 0) = 0xFF;
    FIELD(arg0, s8 *, 1) = 2;
    FIELD(arg0, s8 *, 2) = 0;
    FIELD(arg0, s8 *, 3) = 0;
    FIELD(arg0, s8 *, 4) = 0;
    FIELD(arg0, s8 *, 5) = 0;
    FIELD(arg0, s8 *, 6) = 0;
    FIELD(arg0, s8 *, 7) = 0;
    FIELD(arg0, s8 *, 8) = 0;
    FIELD(arg0, s8 *, 9) = 0;
    FIELD(arg0, s8 *, 0xA) = 0;
    FIELD(arg0, s8 *, 0xB) = 1;
    FIELD(arg0, u8 *, 0xC) = 0xFF;
    FIELD(arg0, u8 *, 0xD) = (u8) FIELD(arg1, u8 *, 0xD);
    FIELD(arg0, u8 *, 0xE) = (u8) FIELD(arg1, u8 *, 0xE);
    FIELD(arg0, u8 *, 0xF) = (u8) FIELD(arg1, u8 *, 0xF);
    return 0;
}

s32 fn_8008FC78(u8 *arg0, s8 arg1) {
    FIELD(arg0, u8 *, 0) = 0xFF;
    FIELD(arg0, s8 *, 1) = arg1;
    FIELD(arg0, s8 *, 2) = 0;
    FIELD(arg0, s8 *, 3) = 0;
    FIELD(arg0, s8 *, 4) = 0;
    FIELD(arg0, s8 *, 5) = 0;
    FIELD(arg0, s8 *, 6) = 0;
    FIELD(arg0, s8 *, 7) = 0;
    FIELD(arg0, s8 *, 8) = 0;
    FIELD(arg0, s8 *, 9) = 0;
    FIELD(arg0, s8 *, 0xA) = 0;
    FIELD(arg0, s8 *, 0xB) = 0;
    FIELD(arg0, s8 *, 0xC) = 0;
    FIELD(arg0, s8 *, 0xD) = 0;
    FIELD(arg0, s8 *, 0xE) = 0;
    FIELD(arg0, s8 *, 0xF) = 2;
    return 0;
}

s32 fn_8008FCCC(u8 *arg0, s8 arg1) {
    FIELD(arg0, u8 *, 0) = 0xFF;
    FIELD(arg0, s8 *, 1) = arg1;
    FIELD(arg0, s8 *, 2) = 0;
    FIELD(arg0, s8 *, 3) = 0;
    FIELD(arg0, s8 *, 4) = 0;
    FIELD(arg0, s8 *, 5) = 0;
    FIELD(arg0, s8 *, 6) = 0;
    FIELD(arg0, s8 *, 7) = 0;
    FIELD(arg0, s8 *, 8) = 0;
    FIELD(arg0, s8 *, 9) = 0;
    FIELD(arg0, s8 *, 0xA) = 0;
    FIELD(arg0, s8 *, 0xB) = 0;
    FIELD(arg0, s8 *, 0xC) = 0;
    FIELD(arg0, s8 *, 0xD) = 0;
    FIELD(arg0, s8 *, 0xE) = 0;
    FIELD(arg0, s8 *, 0xF) = 1;
    return 0;
}

s32 fn_8008FD20(u8 *arg0) {
    u8 temp_r3;

    if ((u8) FIELD(arg0, u8 *, 0) != 0xFE) {
        return 0;
    }
    temp_r3 = FIELD(arg0, u8 *, 1);
    if (!(temp_r3 & 0x80) || (temp_r3 & 0x40)) {
        return 0;
    }
    return 1;
}

s16 fn_8008FD58(u8 *arg0) {
    if ((u8) FIELD(arg0, u8 *, 0) != 0) {
        return 0;
    }
    if ((u8) FIELD(arg0, u8 *, 1) != 0) {
        return 0;
    }
    if ((u8) FIELD(arg0, u8 *, 2) != 0) {
        return 0;
    }
    if ((u8) FIELD(arg0, u8 *, 3) != 0) {
        return 0;
    }
    if ((u8) FIELD(arg0, u8 *, 4) != 0) {
        return 0;
    }
    if ((u8) FIELD(arg0, u8 *, 5) != 0) {
        return 0;
    }
    if ((u8) FIELD(arg0, u8 *, 6) != 0) {
        return 0;
    }
    if ((u8) FIELD(arg0, u8 *, 7) != 0) {
        return 0;
    }
    if ((u8) FIELD(arg0, u8 *, 8) != 0) {
        return 0;
    }
    if ((u8) FIELD(arg0, u8 *, 9) != 0) {
        return 0;
    }
    if ((u8) FIELD(arg0, u8 *, 0xA) != 0) {
        return 0;
    }
    if ((u8) FIELD(arg0, u8 *, 0xB) != 0) {
        return 0;
    }
    if ((u8) FIELD(arg0, u8 *, 0xC) != 0) {
        return 0;
    }
    if ((u8) FIELD(arg0, u8 *, 0xD) != 0) {
        return 0;
    }
    if ((u8) FIELD(arg0, u8 *, 0xE) != 0) {
        return 0;
    }
    if ((u8) FIELD(arg0, u8 *, 0xF) == 1) {
        return 1;
    }
    return 0;
}

s16 fn_8008FEA0(u8 *arg0) {
    if ((u8) *arg0 == 0xFF) {
        return 1;
    }
    return 0;
}

s16 fn_8008FEBC(u8 *arg0) {
    if ((u8) FIELD(arg0, u8 *, 0) != 0) {
        return 0;
    }
    if ((u8) FIELD(arg0, u8 *, 1) != 0) {
        return 0;
    }
    if ((u8) FIELD(arg0, u8 *, 2) != 0) {
        return 0;
    }
    if ((u8) FIELD(arg0, u8 *, 3) != 0) {
        return 0;
    }
    if ((u8) FIELD(arg0, u8 *, 4) != 0) {
        return 0;
    }
    if ((u8) FIELD(arg0, u8 *, 5) != 0) {
        return 0;
    }
    if ((u8) FIELD(arg0, u8 *, 6) != 0) {
        return 0;
    }
    if ((u8) FIELD(arg0, u8 *, 7) != 0) {
        return 0;
    }
    if ((u8) FIELD(arg0, u8 *, 8) != 0) {
        return 0;
    }
    if ((u8) FIELD(arg0, u8 *, 9) != 0) {
        return 0;
    }
    if ((u8) FIELD(arg0, u8 *, 0xA) != 0) {
        return 0;
    }
    if ((u8) FIELD(arg0, u8 *, 0xB) != 0) {
        return 0;
    }
    if ((u8) FIELD(arg0, u8 *, 0xC) != 0) {
        return 0;
    }
    if ((u8) FIELD(arg0, u8 *, 0xD) != 0) {
        return 0;
    }
    if ((u8) FIELD(arg0, u8 *, 0xE) != 0) {
        return 0;
    }
    if ((u8) FIELD(arg0, u8 *, 0xF) != 0) {
        return 0;
    }
    return 1;
}

s16 fn_80090004(s32 a, s32 b) {
    s32 temp_r3;

    temp_r3 = fn_80074920(a, b, 0x10); /* memcmp */
    if (temp_r3 < 0) {
        return -1;
    }
    if (temp_r3 > 0) {
        return 1;
    }
    return 0;
}

void fn_80090048(u8 *arg0, s16 arg1, u8 *arg2) {
    s16 temp_r6;
    s16 var_r4;
    s16 var_r7;
    u8 *var_r3;
    u8 *var_r5;
    u8 temp_r0;
    u8 temp_r6_2;

    var_r3 = arg0;
    var_r5 = arg2;
    if (arg1 >= 0) {
        if (arg1 > 0x80) {
            return;
        }
        var_r4 = (s16) (arg1 / 8);
        temp_r6 = arg1 % 8;
        var_r7 = 0;
        if (var_r4 > 0) {
            if (var_r4 > 8) {
loop_7:
                if (var_r7 < (s16) (var_r4 - 8)) {
                    var_r7 += 8;
                    FIELD(var_r3, u8 *, 0) = FIELD(var_r5, u8 *, 0);
                    FIELD(var_r3, u8 *, 1) = (u8) FIELD(var_r5, u8 *, 1);
                    FIELD(var_r3, u8 *, 2) = (u8) FIELD(var_r5, u8 *, 2);
                    FIELD(var_r3, u8 *, 3) = (u8) FIELD(var_r5, u8 *, 3);
                    FIELD(var_r3, u8 *, 4) = (u8) FIELD(var_r5, u8 *, 4);
                    FIELD(var_r3, u8 *, 5) = (u8) FIELD(var_r5, u8 *, 5);
                    FIELD(var_r3, u8 *, 6) = (u8) FIELD(var_r5, u8 *, 6);
                    temp_r6_2 = FIELD(var_r5, u8 *, 7);
                    var_r5 += 8;
                    FIELD(var_r3, u8 *, 7) = temp_r6_2;
                    var_r3 += 8;
                    goto loop_7;
                }
            }
loop_10:
            if (var_r7 < var_r4) {
                temp_r0 = *var_r5;
                var_r5 += 1;
                var_r7 += 1;
                *var_r3 = temp_r0;
                var_r3 += 1;
                goto loop_10;
            }
        }
        if ((u32) temp_r6 <= 7U) {
            switch (temp_r6) {
            case 7:
                var_r4 += 1;
                *var_r3 = *var_r5 & 0xFE;
                var_r3 += 1;
                break;
            case 6:
                var_r4 += 1;
                *var_r3 = *var_r5 & 0xFC;
                var_r3 += 1;
                break;
            case 5:
                var_r4 += 1;
                *var_r3 = *var_r5 & 0xF8;
                var_r3 += 1;
                break;
            case 4:
                var_r4 += 1;
                *var_r3 = *var_r5 & 0xF0;
                var_r3 += 1;
                break;
            case 3:
                var_r4 += 1;
                *var_r3 = *var_r5 & 0xE0;
                var_r3 += 1;
                break;
            case 2:
                var_r4 += 1;
                *var_r3 = *var_r5 & 0xC0;
                var_r3 += 1;
                break;
            case 1:
                var_r4 += 1;
                *var_r3 = *var_r5 & 0x80;
                var_r3 += 1;
                break;
            }
        }
loop_22:
        if (var_r4 < 0x10) {
            *var_r3 = 0;
            var_r3 += 1;
            var_r4 += 1;
            goto loop_22;
        }
    }
}

s16 fn_80090204(u8 *a, u8 *b, s16 bits) {
    s16 n;
    s16 rem;
    s32 x;
    s32 y;

    if (bits <= 0) {
        return 0;
    }
    rem = bits % 8;
    n = bits / 8;
    while (n > 0) {
        if (*a != *b) {
            return *a - *b;
        }
        a--;
        b--;
        n--;
    }
    switch (rem) {
    case 1:
        x = *a & 0x1;
        y = *b & 0x1;
        if (x != y) {
            return x - y;
        }
        return 0;
    case 2:
        x = *a & 0x3;
        y = *b & 0x3;
        if (x != y) {
            return x - y;
        }
        return 0;
    case 3:
        x = *a & 0x7;
        y = *b & 0x7;
        if (x != y) {
            return x - y;
        }
        return 0;
    case 4:
        x = *a & 0xF;
        y = *b & 0xF;
        if (x != y) {
            return x - y;
        }
        return 0;
    case 5:
        x = *a & 0x1F;
        y = *b & 0x1F;
        if (x != y) {
            return x - y;
        }
        return 0;
    case 6:
        x = *a & 0x3F;
        y = *b & 0x3F;
        if (x != y) {
            return x - y;
        }
        return 0;
    case 7:
        x = *a & 0x7F;
        y = *b & 0x7F;
        if (x != y) {
            return x - y;
        }
        return 0;
    }
    return 0;
}

s16 fn_800903A8(u8 *a, u8 *b, s16 bits) {
    s16 n;
    s16 rem;
    s32 x;
    s32 y;

    if (bits <= 0) {
        return 0;
    }
    rem = bits % 8;
    n = bits / 8;
    while (n > 0) {
        if (*a != *b) {
            return *a - *b;
        }
        a++;
        b++;
        n--;
    }
    switch (rem) {
    case 1:
        x = *a & 0x80;
        y = *b & 0x80;
        if (x != y) {
            return x - y;
        }
        return 0;
    case 2:
        x = *a & 0xC0;
        y = *b & 0xC0;
        if (x != y) {
            return x - y;
        }
        return 0;
    case 3:
        x = *a & 0xE0;
        y = *b & 0xE0;
        if (x != y) {
            return x - y;
        }
        return 0;
    case 4:
        x = *a & 0xF0;
        y = *b & 0xF0;
        if (x != y) {
            return x - y;
        }
        return 0;
    case 5:
        x = *a & 0xF8;
        y = *b & 0xF8;
        if (x != y) {
            return x - y;
        }
        return 0;
    case 6:
        x = *a & 0xFC;
        y = *b & 0xFC;
        if (x != y) {
            return x - y;
        }
        return 0;
    case 7:
        x = *a & 0xFE;
        y = *b & 0xFE;
        if (x != y) {
            return x - y;
        }
        return 0;
    }
    return 0;
}

s32 fn_8009054C(void) {
    fn_800734B8(&gPktTable);
    gPktTable.mCount = 0;
    return 0;
}

s32 fn_8009058C(void) {
    s32 unused0; /* frame filler */
    u8* b;
    u32 addr;
    s16 i;

    fn_800734BC(&gPktTable);
    addr = gPktTable.mPool;
    b = gPktTable.mBufs;
    for (i = 0; i < gPktTable.mCount; i++, b += 0x3C) {
        FIELD(b, u32 *, 0) = addr;
        FIELD(b, s32 *, 4) = 8;
        addr += (u16) gPktTable.mBufSize;
        FIELD(b, s32 *, 8) = gPktTable.mBufSize;
        FIELD(b, s16 *, 0xC) = -1;
        FIELD(b, s16 *, 0xE) = 0;
        FIELD(b, u16 *, 0x10) = gPktTable.mBufSize;
        FIELD(b, s16 *, 0x12) = 0;
        FIELD(b, u16 *, 0x14) = gPktTable.mBufSize;
        FIELD(b, s16 *, 0x16) = 0;
        FIELD(b, s16 *, 0x18) = 0;
        FIELD(b, u16 *, 0x1A) = gPktTable.mBufSize;
        FIELD(b, s16 *, 0x1C) = 0;
        FIELD(b, s16 *, 0x1E) = 0;
        FIELD(b, u16 *, 0x20) = gPktTable.mBufSize;
        FIELD(b, s16 *, 0x22) = 0;
        FIELD(b, s16 *, 0x24) = 0;
        FIELD(b, u16 *, 0x26) = gPktTable.mBufSize;
        FIELD(b, s16 *, 0x28) = 0;
        FIELD(b, s16 *, 0x2A) = 0;
        FIELD(b, u16 *, 0x2C) = gPktTable.mBufSize;
        FIELD(b, s16 *, 0x2E) = 0;
        FIELD(b, s16 *, 0x30) = 0;
        FIELD(b, u16 *, 0x32) = gPktTable.mBufSize;
        FIELD(b, s16 *, 0x34) = 0;
        FIELD(b, s16 *, 0x36) = 0;
        FIELD(b, u16 *, 0x38) = gPktTable.mBufSize;
        FIELD(b, s16 *, 0x3A) = 0;
    }
    return 0;
}

s32 fn_80090698(u8 *arg0) {
    s16 temp_r3_4;
    s16 var_r7;
    s32 temp_r4;
    u32 temp_r0;
    u32 temp_r3;
    u8 temp_r6;
    u8 var_r0;
    u8 *temp_r3_2;
    u8 *temp_r3_3;
    u8 *temp_r8;
    u8 *var_r5;
    u8 *var_r6;

    if ((u8) FIELD(arg0, u8 *, 4) == 4) {
        fn_800738A0(FIELD(arg0, u32 *, 0));
        return 0;
    }
    temp_r3 = FIELD(arg0, u32 *, 0);
    temp_r0 = temp_r3 >> 0x18U;
    temp_r6 = (u8) (temp_r3 >> 0x10U);
    if (((s16) temp_r0 < 0) || ((s16) temp_r6 < 0)) {
        return -1;
    }
    if ((s16) temp_r0 > (s16) FIELD(&lbl_804A2320, s16 *, 0)) {
        return -1;
    }
    if ((s16) temp_r6 > 8) {
        return -1;
    }
    temp_r4 = (s16) temp_r6 * 6;
    temp_r8 = (u8 *) (FIELD(&lbl_804A2320, s32 *, 4) + ((s16) temp_r0 * 0x3C));
    temp_r3_2 = temp_r8 + temp_r4;
    if ((s16) FIELD(temp_r3_2, s16 *, 0xC) == -1) {
        return -1;
    }
    FIELD(temp_r3_2, s16 *, 0xC) = -1;
    temp_r3_3 = temp_r8 + temp_r4;
    FIELD(temp_r8, s32 *, 4) += 1;
    FIELD(temp_r8, s32 *, 8) += FIELD(temp_r3_3, u16 *, 0x10);
    if (((s16) temp_r6 == 7) || ((s16) FIELD(temp_r3_3, s16 *, 0x12) != -1)) {
        var_r0 = temp_r6;
    } else {
        var_r0 = (s16) temp_r6 + 1;
    }
    var_r7 = (s16) var_r0 - 1;
    var_r5 = temp_r8 + (var_r7 * 6);
    var_r6 = temp_r8 + ((s16) var_r0 * 6);
loop_21:
    if (var_r7 >= 0) {
        temp_r3_4 = FIELD(var_r5, s16 *, 0xC);
        if (temp_r3_4 <= 0) {
            if (temp_r3_4 == 0) {
                FIELD(var_r5, s16 *, 0xC) = -1;
                FIELD(var_r6, s16 *, 0xC) = 0;
                FIELD(var_r5, u16 *, 0xE) = (u16) FIELD(var_r6, u16 *, 0xE);
                FIELD(var_r5, u16 *, 0x10) = (u16) FIELD(var_r6, u16 *, 0x10);
                FIELD(var_r6, u16 *, 0xE) += FIELD(var_r5, u16 *, 0x10);
                FIELD(var_r6, u16 *, 0x10) = 0U;
                goto block_20;
            }
            if (temp_r3_4 == -1) {
                FIELD(var_r6, s16 *, 0xC) = 0;
                FIELD(var_r5, u16 *, 0x10) += FIELD(var_r6, u16 *, 0x10);
                FIELD(var_r6, u16 *, 0x10) = 0U;
                FIELD(var_r6, u16 *, 0xE) = (u16) (FIELD(var_r5, u16 *, 0xE) + FIELD(var_r5, u16 *, 0x10));
block_20:
                var_r6 -= 6;
                var_r5 -= 6;
                var_r7 -= 1;
                goto loop_21;
            }
        }
    }
    return 0;
}

/* A packet buffer (0x3C bytes) of gPktTable: its free counts and 8 slots. */
typedef struct PktSlot {
    s16 mState; /* 0: unused, -1: free */
    u16 mOff;
    u16 mLen;
} PktSlot;
typedef struct PktBlk {
    u8 unk0[4];
    s32 mFree;      /* 0x04 */
    s32 mFreeBytes; /* 0x08 */
    PktSlot mSlot[8]; /* 0x0C */
} PktBlk;
typedef struct PktRef {
    u32 mId;  /* 0x0 */
    s8 mKind; /* 0x4 */
} PktRef;

s32 fn_80090850(u8 *arg0, s32 arg1, s16 arg2) {
    PktRef *out = (PktRef *)arg0;
    PktTable *t;
    PktBlk *b;
    u32 h;
    s16 i;
    s16 k;

    if (arg2 == 1) {
        h = fn_800738D8(arg1);
        if (h == 0U) {
            return -1;
        }
        out->mKind = 4;
        out->mId = h;
        return 0;
    }
    if (arg1 < 0x400) {
        arg1 = 0x400;
    }
    t = &gPktTable;
    b = (PktBlk *)t->mBufs;
    for (i = 0; i < t->mCount; i++, b++) {
        if (b->mFree == 0 || arg1 > b->mFreeBytes) {
            continue;
        }
        for (k = 0; k < 8; k++) {
            if (b->mSlot[k].mState != 0 && b->mSlot[k].mState == -1 && b->mSlot[k].mLen >= (u16)arg1) {
                out->mId = (i << 24) + (k << 16);
                out->mKind = 2;
                b->mSlot[k].mState = arg2;
                if (k + 1 < 8 && b->mSlot[k].mLen - (u16)arg1 != 0 && b->mSlot[k + 1].mState == 0) {
                    b->mSlot[k + 1].mOff = b->mSlot[k].mOff + arg1;
                    b->mSlot[k + 1].mLen = b->mSlot[k].mLen - arg1;
                    b->mSlot[k + 1].mState = -1;
                    b->mSlot[k].mLen = (u16)arg1;
                }
                b->mFree--;
                b->mFreeBytes -= b->mSlot[k].mLen;
                return 0;
            }
        }
    }
    return -1;
}
