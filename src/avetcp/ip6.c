/* AVE-TCP: ip6 (m2c draft; see docs/avetcp.md).
 * NONMATCHING: m2c draft. */
#include "avetcp/avetcp.h"
#include "ip6.h"
#include "ip6route.h"

/* still largely m2c output: fields are reached by offset */
#define FIELD(expr, type_ptr, offset) (((type_ptr)(expr))[(offset) / sizeof(*(type_ptr)0)])
#define FIELD_B(expr, type_ptr, offset) (*(type_ptr)((s8*)(expr) + (offset)))

s32 AT_IP6_Unassign();
s32 AT_IP6_Assign();
s32 AT_IP6_ROUTE_Unassign();
s32 AT_IP6_ROUTE_Assign();
s32 AT_MP_Unassign();
s32 AT_MP_Assign();
s32 AT_Free();
u32 AT_Malloc();
s32 AT_memcmp();
s32 AT_memset();
u16 AT_VP_ChksumBuffs(void *list, s16 reverse);
s32 AT_VP_SetVptrLocal();
s32 AT_VP_FreeBuffs();
void * AT_VP_AllocBuffs();
s16 AT_DL_RawSend(s16 n, s32 a, s32 b, s32 c, s32 d);
s32 AT_DL_Ctl_MultiCast();
s32 AT_DL_Ctl_UniCast();
s32 AT_DL_Get_MacAddress();
s16 AT_DL_Get_MacAddressLen();
s16 AT_DL_Get_MTU();
s32 AT_DL_Close();
s16 AT_DL_Open();
s16 AT_DL_GetEUI64();
s32 AT_DL_NeedRD(s16 n);
s16 AT_DL_NeedND();
s16 AT_DL_NeedDAD();
s32 AT_DL_IsLoopback();
s16 AT_ICMP6_Recv();
s32 AT_ICMP6_SendError();
s16 AT_NDP_Resolve();
s16 AT_NDP_DAD();
s32 AT_NDP_RD();
s32 AT_REASM_FreeFragbuff();
void * AT_REASM_Reassemble();
u16 AT_sum();
s32 AT_TASK_ResetTimer(void (*task)(void));
s32 AT_TASK_SetTimer();
s32 AT_TASK_ResetReceiver();
s32 AT_TASK_SetReceiver();
s16 AT_TCP_Recv();
s16 AT_UDP_Recv();
s32 AT_API_Ip6Recv();
s16 AT_API_IERCall();

s32 AT_IP6_Term(void);
s32 AT_IP6_Init(void);
s32 AT_IP6_Recv(u8 *arg0, s16 arg1, s16 arg2);
s16 AT_IP6_Forward();
s16 AT_IP6_ProcOpt();
s16 AT_IP6_Send(s32 arg0, u8 *dst, u8 *src, u8 *opts, s8 next);
s16 AT_IP6_RawSend(IoList *list, struct Ip6SendOpt *o, s16 ifn, s32 arg3);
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

s16 AT_IP6_RawSendFrag(u8 *arg0, u8 *arg1, s16 arg2, s32 arg3, u32 arg4);
u16 AT_IP6_Chksum(u8 *src, u8 *dst, s8 nh, u8 *l, s16 flag);
s32 AT_IP6_Close(void);
s32 AT_IP6_Open(void);
s16 AT_IP6_PktSend(s32 arg0, s32 arg1, s16 arg2);
s16 AT_IP6_PktMultiSend(s32 arg0, s32 arg1, s16 arg2);
void AT_IP6_Timer(void);
s32 AT_IP6_RouteIer(s16 arg0, u32 arg1, u8 *arg2);
void AT_IP6_TimerPathMTU(void);
s16 AT_IP6_GetPathMTU();
s32 AT_IP6_SetPathMTU(u8 *addr, s16 mtu);
s16 AT_IP6_GetMTU(s16 arg0);
s32 AT_IP6_SrcAddrSel(u8 *out, u8 *dst, s16 n);
s32 AT_IP6_InfoList();
s32 AT_IP6_IfDown(s16 arg0);
s16 AT_IP6_AutoAlias();
s16 AT_IP6_IfUp(u8 *arg0, s16 arg1, s16 arg2, s16 arg3, s32 arg4);
s32 AT_IP6_IsReachable(u8 *arg0, s32 arg1);
u8 *AT_IP6_RouteSearch(u8 *arg0, s32 arg1);
s16 AT_IP6_RouteAdd(s32 arg0, s16 arg1, u8 *arg2, s16 arg3, s16 arg4, s16 arg5);
s16 AT_IP6_NeedRD(s32 n);
s16 AT_IP6_NeedND(s32 n);
s16 AT_IP6_IsMyAddr(s32 arg0);
s16 AT_IP6_IsMyIfAddr(s32 arg0, s16 arg1);
s32 AT_IP6_IsPreferred(s32 arg0, s16 arg1);
s32 AT_IP6_IsValid(s32 arg0, s16 arg1);
s32 AT_IP6_IsTentative(s32 arg0, s16 arg1);
s32 AT_IP6_IsAnycast(u8 *arg0, s16 arg1);
s32 AT_IP6_IsSolicited(u8 *arg0, s16 arg1);
s32 AT_IP6_IsIfSiteLocal(u8 *arg0, s16 arg1);
s32 AT_IP6_GetLongestMatchLen(u8 *arg0, u8 *arg1);
s16 AT_IP6_GetScope(u8 *arg0);
s16 AT_IP6_GetIfMacAddr(s32 arg0, s16 arg1, s16 arg2);
s32 AT_IP6_GetIfLinkLocal(u8 *arg0, s16 arg1);
u8 *AT_IP6_GetIpEntry();
s32 AT_IP6_GetSolicited(u8 *arg0, u8 *arg1);
s32 AT_IP6_GetAllRouter(u8 *arg0, s8 arg1);
s32 AT_IP6_GetAllNode(u8 *arg0, s8 arg1);
s32 AT_IP6_IsSiteLocal(u8 *arg0);
s16 AT_IP6_IsLoopbackAddr(u8 *arg0);
s16 AT_IP6_IsMulticast(u8 *arg0);
s16 AT_IP6_IsUnspecified(u8 *arg0);
s16 AT_IP6_AddrCmp(s32 unused0, s32 unused1);
void AT_IP6_MakeNetAddr(u8 *arg0, s16 arg1, u8 *arg2);
s16 AT_IP6_BitrnCmp(u8 *arg0, u8 *arg1, s16 arg2);
s16 AT_IP6_BitnCmp(u8 *arg0, u8 *arg1, s16 arg2);
s32 AT_MP_Term(void);
s32 AT_MP_Init(void);
s32 AT_MP_Free(u8 *arg0);
s32 AT_MP_Alloc(u8 *arg0, s32 arg1, s16 arg2);

u8 AT_Ip6Param[0x40];

s32 AT_IP6_Term(void) {
    AT_TASK_ResetReceiver(0x86DD);
    AT_IP6_Unassign(AT_Ip6Param);
    FIELD(AT_Ip6Param, s16 *, 0) = 0;
    return 0;
}



s32 AT_IP6_Init(void) {
    u8 *g = AT_Ip6Param;
    s16 i;
    u8 *e;

    AT_IP6_Assign(g);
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
    AT_TASK_SetReceiver(0x86DD, AT_IP6_Recv);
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

/* A raw IPv6 socket (0x34 bytes) and their table (AT_Ip6Param). */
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
        AT_ICMP6_SendError(&err, ip, plen, ifp);
        return -1;
    }
    n = (ext[1] + 1) * 8 - 2;
    if (n > left) {
        return -1;
    }
    if (AT_IP6_ProcOpt(ext + 2, n, (s32)ip, plen, ifp) < 0) {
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
    if (AT_IP6_ProcOpt(ext + 2, n, (s32)ip, plen, ifp) < 0) {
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
            AT_ICMP6_SendError(&err, ip, plen, ifp);
        }
        return NULL;
    }
    return (Ip6InBuf *)AT_REASM_Reassemble(ip, plen - (left - 8), left - 8, 0x3C, *(u32 *)(ext + 4), src, junk1, junk2, ifp);
}

/* The datagram as a two-piece list: the headers, then the payload. */
static inline Ip6InBuf *Ip6InWrap(u8 *ip, u8 *ext, s16 left, s16 plen) {
    Ip6InBuf *b = (Ip6InBuf *)AT_VP_AllocBuffs();
    if (b == NULL) {
        return NULL;
    }
    b->mCount = 0;
    b->mLen = plen;
    b->mPieces[b->mCount].mLen = plen - left;
    AT_VP_SetVptrLocal(&b->mPieces[b->mCount].mCur, ip, plen - left);
    b->mCount++;
    b->mPieces[b->mCount].mLen = left;
    AT_VP_SetVptrLocal(&b->mPieces[b->mCount].mCur, ext);
    b->mCount++;
    return b;
}


/* IPv6 input: checks the header, walks the extension headers (hop-by-hop,
 * routing, fragment, destination options), and hands the payload to
 * ICMPv6, TCP, UDP and the raw sockets; ICMPv6 errors for what it can't
 * take. */
s32 AT_IP6_Recv(u8 *ip, s16 len, s16 ifp){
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

    if (len < 0x28 || AT_IP6_GetIpEntry(ifp) == NULL) {
        goto bad;
    }
    if ((ip[0] & 0xF0) != 0x60) {
        return -1;
    }
    plen = MIN(*(u16 *)(ip + 4) + 0x28, len);
    if ((s16)AT_IP6_NeedND(ifp) == 0 && AT_IP6_IsMyAddr((s32)(ip + 0x18)) < 0 && AT_IP6_IsMulticast(ip + 0x18) == 0) {
        if (AT_IP6_Forward(ip, (s32)ip, plen, ifp) == 0) {
            return 0;
        }
        return -1;
    }
    src.mFamily = 6;
    AT_memcpy(src.mAddr, ip + 8, 0x10);
    dst.mFamily = 6;
    AT_memcpy(dst.mAddr, ip + 0x18, 0x10);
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
            AT_ICMP6_SendError(&err, ip, plen, ifp);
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
        if (AT_ICMP6_Recv(m, src.mAddr, dst.mAddr, ip[7], ifp) < 0) {
            goto fail;
        }
        delivered = 1;
        break;
    case 6:
        if (AT_TCP_Recv(m, &src, &dst) < 0) {
            goto fail;
        }
        goto done;
    case 0x11: {
        s16 r = AT_UDP_Recv(m, &src, &dst, ifp);
        if (r >= 0) {
            goto done;
        }
        if (r == -2) {
            err.mType = 1;
            err.mCode = 4;
            err.mParam = 0;
            AT_ICMP6_SendError(&err, ip, plen, ifp);
        }
        goto fail;
    }
    }
    {
        Ip6InRawTab *g = (Ip6InRawTab *)AT_Ip6Param;
        Ip6InRaw *r = g->mTable;
        s16 k;
        for (k = 0; k < g->mCount; k++, r++) {
            if (r->mUsed == 1 && r->mProto == nxt && r->mRecv != 0 &&
                (AT_IP6_IsUnspecified(r->mLocal) != 0 || AT_IP6_AddrCmp((s32)r->mLocal, (s32)src.mAddr) == 0) &&
                (AT_IP6_IsUnspecified(r->mRemote) != 0 || AT_IP6_AddrCmp((s32)r->mRemote, (s32)dst.mAddr) == 0)) {
                AT_API_Ip6Recv(m, src.mAddr, dst.mAddr, r->mRecv, k);
                delivered = 1;
            }
        }
    }
    if (delivered == 1) {
    done:
        if (frag == 1) {
            AT_REASM_FreeFragbuff(m);
        }
        AT_VP_FreeBuffs(m);
        return 0;
    }
    if (frag != 1) {
        err.mType = 4;
        err.mCode = 1;
        err.mParam = nxtp - ip;
        AT_ICMP6_SendError(&err, ip, plen, ifp);
    }
fail:
    if (frag == 1) {
        AT_REASM_FreeFragbuff(m);
    }
    AT_VP_FreeBuffs(m);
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
s16 AT_IP6_Forward(h, arg1, len, arg)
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
                AT_ICMP6_SendError(&e1, pkt, len, arg);
                r = -1;
            } else {
                hl = ((ext[1] + 1) << 3) - 2;
                if (hl > rem) {
                    r = -1;
                } else if (AT_IP6_ProcOpt(ext + 2, hl, (s32)pkt, len, arg) < 0) {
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
            AT_ICMP6_SendError(&e2, pkt, len, arg);
        }
        return -1;
    }
    if ((rt = AT_IP6_RouteSearch(h + 0x18, (s32)(h + 8))) == 0) {
        if (frag == 0 || fragoff == 0) {
            e2.mType = 1;
            e2.mCode = 0;
            e2.mParam = 0;
            AT_ICMP6_SendError(&e2, pkt, len, arg);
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
    r = AT_IP6_GetMTU(*(s16 *)(rt + 6));
    if (len > r) {
        if (frag == 0 || fragoff == 0) {
            e2.mType = 2;
            e2.mCode = 0;
            e2.mParam = r;
            AT_ICMP6_SendError(&e2, pkt, len, arg);
        }
        return -1;
    }
    if ((io = (IoList *)AT_VP_AllocBuffs()) == 0) {
        return -1;
    }
    io->mCount = 0;
    io->unk8 = plen;
    io->mVecs[io->mCount].mLen = plen;
    AT_VP_SetVptrLocal(&io->mVecs[io->mCount].mCur, pkt + 0x28);
    io->mCount++;
    AT_memcpy(addrs, h + 8, 0x10);
    AT_memcpy(addrs + 0x10, h + 0x18, 0x10);
    if ((s16)AT_IP6_IsMulticast(hop) == 0 && AT_IP6_NeedRD(*(s16 *)(rt + 6)) != 0) {
        res = AT_NDP_Resolve(io, hop, addrs, *(s16 *)(rt + 6));
    } else {
        res = AT_IP6_RawSend(io, (struct Ip6SendOpt *)addrs, *(s16 *)(rt + 6), 0);
    }
    AT_VP_FreeBuffs(io);
    return res;
}



/* Walks len bytes of IPv6 options at opt (pkt: the packet's IPv6 header):
 * pads are skipped, and so is an unknown option whose top bits say skip;
 * the others drop the packet, some with a parameter problem report
 * (code 2, pointing at the option). */
s16 AT_IP6_ProcOpt(opt, len, pkt, arg3, arg4)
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
                if (AT_IP6_IsMulticast((u8 *)(pkt + 0x18)) != 0) {
                    return -1;
                }
            case 0x80:
                err.mType = 4;
                err.mCode = 2;
                err.mPtr = opt - (u8 *)pkt;
                AT_ICMP6_SendError(&err, pkt, arg3, arg4);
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
s16 AT_IP6_Send(s32 arg0, u8 *dst, u8 *src, u8 *opts, s8 next) {
    u8 local[0xC];
    SendInfo info;
    u8 *route;
    u8 *hop;

    route = AT_IP6_RouteSearch(dst, (s32)src);
    if (route == NULL) {
        return -6;
    }
    if (FIELD(route, s16 *, 2) == 1) {
        hop = dst;
    } else {
        hop = route + 0x18;
    }
    if (opts == NULL) {
        AT_memset(local, 0, 0xC);
        opts = local;
    }
    info.mFlow = FIELD(opts, s32 *, 4);
    info.mClass = FIELD(opts, u8 *, 0);
    info.mHops = FIELD(opts, u8 *, 8);
    info.mNext = next;
    AT_memcpy(info.mSrc, src, 0x10);
    AT_memcpy(info.mDst, dst, 0x10);
    if (AT_IP6_IsMulticast(hop) == 0 && AT_IP6_NeedRD(FIELD(route, s16 *, 6)) != 0) {
        return AT_NDP_Resolve(arg0, hop, &info, FIELD(route, s16 *, 6));
    }
    return AT_IP6_RawSend((IoList *)arg0, (struct Ip6SendOpt *)&info, FIELD(route, s16 *, 6), 0);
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
s16 AT_IP6_RawSend(IoList *list, Ip6SendOpt *o, s16 ifn, s32 arg3) {
    u8 *g = AT_Ip6Param;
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
    AT_memcpy(h->mSrc, o->mSrc, 0x10);
    AT_memcpy(h->mDst, o->mDst, 0x10);
    mtu = AT_IP6_GetPathMTU(o->mDst, ifn);
    if (mtu < 0) {
        return mtu;
    }
    room = mtu - 0x28;
    FIELD(g, s32 *, 8)++;
    if (plen > room) {
        return AT_IP6_RawSendFrag((u8 *)list, (u8 *)h, ifn, arg3, room);
    }
    list->unk8 += 0x28;
    list->mVecs[list->mCount].mLen = 0x28;
    AT_VP_SetVptrLocal(&list->mVecs[list->mCount].mCur, h, 0x28);
    list->mCount++;
    if (AT_IP6_IsMulticast(o->mDst) != 0) {
        return AT_IP6_PktMultiSend((s32)list, (s32)o->mDst, ifn);
    }
    return AT_IP6_PktSend((s32)list, arg3, ifn);
}



s16 AT_IP6_RawSendFrag(u8 *arg0, u8 *arg1, s16 arg2, s32 arg3, u32 arg4) {
    s16 j;
    IoVec *src;
    s16 k;
    Frag6List fl;
    s32 off;
    s16 i;
    Frag6Hdr fh;
    IoList *pkt = (IoList *)arg0;
    u8 *vecs;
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
    vecs = (u8 *)&fl;
    off = 0;
    fh.mId = ((u32 *)AT_Ip6Param)[2];
    arg1[6] = 0x2C;
    while (pkt->unk8 != 0) {
        fl.mTotal = 0;
        fl.mCount = 0;
        i = pkt->mCount - 1;
        src = (IoVec *)((u8 *)pkt + i * 12);
        while (i >= 0) {
            t = fl.mTotal + src[1].mLen;
            if (t < room) {
                fl.mTotal = t;
                fl.mCount++;
            } else {
                fl.mTotal = room;
                fl.mCount++;
                break;
            }
            src--;
            i--;
        }
        j = fl.mCount - 1;
        k = pkt->mCount - 1;
        left = fl.mTotal;
        src = (IoVec *)((u8 *)pkt + k * 12);
        dst = (IoVec *)(vecs + j * 12);
        while (j >= 0 && left > 0) {
            AT_memcpy(&dst[1].mCur, &src[1].mCur, 8);
            if (left < src[1].mLen) {
                fl.mVecs[j].mLen = left;
                pkt->unk8 -= left;
                pkt->mVecs[k].mLen -= left;
                AT_VP_IncVptr(&pkt->mVecs[k].mCur, left);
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
        AT_VP_SetVptrLocal(&fl.mVecs[fl.mCount].mCur, &fh, 8);
        fl.mCount++;
        *(s16 *)(arg1 + 4) = fl.mTotal;
        fl.mTotal += 0x28;
        fl.mVecs[fl.mCount].mLen = 0x28;
        AT_VP_SetVptrLocal(&fl.mVecs[fl.mCount].mCur, arg1, 0x28);
        fl.mCount++;
        if (AT_IP6_IsMulticast(arg1 + 0x18) != 0) {
            r = AT_IP6_PktMultiSend((s32)&fl, (s32)(arg1 + 0x18), arg2);
        } else {
            r = AT_IP6_PktSend((s32)&fl, arg3, arg2);
        }
        if (r < 0) {
            return r;
        }
    }
    return r;
}



u16 AT_IP6_Chksum(u8 *src, u8 *dst, s8 nh, u8 *l, s16 flag) {
    struct {
        u8 mSrc[0x10];
        u8 mDst[0x10];
        u32 mLen;
        u8 mZero[3];
        u8 mNext;
    } ph;
    u32 sum;

    AT_memcpy(ph.mSrc, src, 0x10);
    AT_memcpy(ph.mDst, dst, 0x10);
    ph.mZero[0] = 0;
    ph.mZero[1] = 0;
    ph.mZero[2] = 0;
    ph.mNext = nh;
    if (flag == 0) {
        ph.mLen = (u16)(*(s32 *)(l + 8) - *(s16 *)(l + 0xC));
    } else {
        ph.mLen = (u16)*(s32 *)(l + 8);
    }
    sum = AT_sum(&ph, 0x14);
    sum += (u16)AT_VP_ChksumBuffs(l, flag);
    sum = (sum >> 16) + (sum & 0xFFFF);
    sum += sum >> 16;
    return ~sum;
}



s32 AT_IP6_Close(void) {
    u8 *st = AT_Ip6RouteParam;

    AT_TASK_ResetTimer(AT_IP6_Timer);
    AT_TASK_ResetTimer(AT_IP6_TimerPathMTU);
    AT_IP6_ROUTE_Unassign(st);
    FIELD(st, s16 *, 0) = 0;
    FIELD(st, s16 *, 2) = 0;
    FIELD(st, s16 *, 4) = 0;
    return 0;
}



s32 AT_IP6_Open(void) {
    AT_IP6_ROUTE_Assign(AT_Ip6RouteParam);
    AT_memset(FIELD(AT_Ip6RouteParam, s32 *, 0x18), 0, FIELD(AT_Ip6RouteParam, s16 *, 0) * 0x2A);
    AT_memset(FIELD(AT_Ip6RouteParam, s32 *, 0x1C), 0, FIELD(AT_Ip6RouteParam, s16 *, 2) * 0x2A);
    AT_memset(FIELD(AT_Ip6RouteParam, s32 *, 0x20), 0, FIELD(AT_Ip6RouteParam, s16 *, 4) * 0x2C);
    AT_memset(FIELD(AT_Ip6RouteParam, s32 *, 0x24), 0, FIELD(AT_Ip6RouteParam, s16 *, 0x14) * 0x16);
    AT_TASK_SetTimer(0x3E8, 1, AT_IP6_Timer);
    AT_TASK_SetTimer(0x3E8, 1, AT_IP6_TimerPathMTU);
    return 0;
}
