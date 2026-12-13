/* AVE-TCP: mempool (m2c draft; see docs/avetcp.md).
 * NONMATCHING: m2c draft. */
#include "avetcp/avetcp.h"

/* still largely m2c output: fields are reached by offset */
#define FIELD(expr, type_ptr, offset) (((type_ptr)(expr))[(offset) / sizeof(*(type_ptr)0)])
#define FIELD_B(expr, type_ptr, offset) (*(type_ptr)((s8*)(expr) + (offset)))

extern u8 AT_Ip6Param[];
extern u8 AT_Ip6RouteParam[];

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
u16 AT_VP_ChksumBuffs();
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
s32 AT_IP6_NeedND(s32 n);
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

/* An ICMPv6 error to send back (8 bytes): type, code, pointer/MTU. */
typedef struct Icmp6Err {
    /* 0x0 */ u8 mType;
    /* 0x1 */ u8 mCode;
    /* 0x2 */ u8 unk2[2];
    /* 0x4 */ s32 mParam;
} Icmp6Err;

/* The addresses and options of one IPv6 send (passed on by address). */
typedef struct SendInfo {
    /* 0x00 */ u8 mSrc[16];
    /* 0x10 */ u8 mDst[16];
    /* 0x20 */ s32 mFlow;
    /* 0x24 */ s16 mClass;
    /* 0x26 */ u8 mHops;
    /* 0x27 */ s8 mNext;
} SendInfo;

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

#pragma explicit_zero_data on
__declspec(section ".data") static s32 sIp6Pad = 0; /* the zero word between two jump tables in the original .data */
#pragma explicit_zero_data off

/* a 0x16-byte entry of the table at AT_Ip6RouteParam + 0x24 */
typedef struct AgeEntry {
    /* 0x00 */ s16 mState;
    /* 0x02 */ u8 unk2[0x12];
    /* 0x14 */ s16 mTimer;
} AgeEntry;

/* the state at AT_Ip6RouteParam (only the fields named so far) */
typedef struct NdState {
    /* 0x00 */ u8 unk0[0x14];
    /* 0x14 */ s16 mAgeCount;
    /* 0x16 */ u8 unk16[0xE];
    /* 0x24 */ AgeEntry* mAges;
} NdState;
#define gNdState (*(NdState*)AT_Ip6RouteParam)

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
    s32 r = AT_memcmp(a, b, 0x10);
    if (r < 0) {
        return -1;
    }
    if (r > 0) {
        return 1;
    }
    return 0;
}

/* An IPv6 path MTU cache entry (0x16 bytes). */
typedef struct Pmtu6Ent {
    s16 mUsed;        /* 0x00 */
    u8 mAddr[0x10];   /* 0x02 */
    s16 mMtu;         /* 0x12 */
    s16 mTimer;       /* 0x14 */
} Pmtu6Ent;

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

/* The IPv6 state (AT_Ip6RouteParam) as AT_IP6_IfDown sees it. */
typedef struct Nd6State {
    /* 0x00 */ s16 mRouteCount;
    /* 0x02 */ s16 mIfCount;
    /* 0x04 */ s16 mAddrMax;
    /* 0x06 */ u8 unk6[0x12];
    /* 0x18 */ Nd6Route *mRoutes;
    /* 0x1C */ Nd6If *mIfs;
} Nd6State;

static __inline s16 AddrCmp(void *a, void *b) {
    s32 r = AT_memcmp(a, b, 0x10);
    return r < 0 ? -1 : (r > 0 ? 1 : 0);
}

/* The IPv6 route table (0x2A-byte entries at AT_Ip6RouteParam + 0x18). */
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

s32 AT_MP_Term(void) {
    AT_MP_Unassign(&gPktTable);
    gPktTable.mCount = 0;
    return 0;
}



s32 AT_MP_Init(void) {
    s32 unused0; /* frame filler */
    u8* b;
    u32 addr;
    s16 i;

    AT_MP_Assign(&gPktTable);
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



s32 AT_MP_Free(u8 *arg0) {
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
        AT_Free(FIELD(arg0, u32 *, 0));
        return 0;
    }
    temp_r3 = FIELD(arg0, u32 *, 0);
    temp_r0 = temp_r3 >> 0x18U;
    temp_r6 = (u8) (temp_r3 >> 0x10U);
    if (((s16) temp_r0 < 0) || ((s16) temp_r6 < 0)) {
        return -1;
    }
    if ((s16) temp_r0 > (s16) FIELD(&AT_MpParam, s16 *, 0)) {
        return -1;
    }
    if ((s16) temp_r6 > 8) {
        return -1;
    }
    temp_r4 = (s16) temp_r6 * 6;
    temp_r8 = (u8 *) (FIELD(&AT_MpParam, s32 *, 4) + ((s16) temp_r0 * 0x3C));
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


s32 AT_MP_Alloc(u8 *arg0, s32 arg1, s16 arg2) {
    PktRef *out = (PktRef *)arg0;
    PktTable *t;
    PktBlk *b;
    u32 h;
    s16 i;
    s16 k;

    if (arg2 == 1) {
        h = AT_Malloc(arg1);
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
