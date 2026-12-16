/* AVE-TCP: ip6route (m2c draft; see docs/avetcp.md).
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
u16 AT_VP_ChksumBuffs();
s32 AT_VP_SetVptrLocal();
s32 AT_VP_FreeBuffs();
void * AT_VP_AllocBuffs();
s16 AT_DL_RawSend(s16 n, s32 a, s32 b, s32 c, s32 d);
s16 AT_DL_Ctl_MultiCast();
s16 AT_DL_Ctl_UniCast();
s32 AT_DL_Get_MacAddress(s16 n, s32 a, s32 b);
s16 AT_DL_Get_MacAddressLen(s16 n, s32 a);
s16 AT_DL_Get_MTU();
s32 AT_DL_Close();
s16 AT_DL_Open();
s16 AT_DL_GetEUI64();
s16 AT_DL_NeedRD(s16 n);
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

u8 AT_Ip6RouteParam[0x28];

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

s16 AT_IP6_PktSend(s32 arg0, s32 arg1, s16 arg2) {
    u8 *temp_r3;

    if ((arg2 < 0) || (arg2 >= (s16) FIELD(AT_Ip6RouteParam, s16 *, 2))) {
        return -0x10A;
    }
    temp_r3 = (u8 *) (FIELD(AT_Ip6RouteParam, u8 **, 0x1C) + (arg2 * 0x30));
    if ((s16) FIELD(temp_r3, s16 *, 0) != 1) {
        return -6;
    }
    return AT_DL_RawSend(arg2, FIELD(temp_r3, s16 *, 2), 0, arg1, arg0);
}



s16 AT_IP6_PktMultiSend(s32 arg0, s32 arg1, s16 arg2) {
    u8 *temp_r3;

    if ((arg2 < 0) || (arg2 >= (s16) FIELD(AT_Ip6RouteParam, s16 *, 2))) {
        return -0x10A;
    }
    temp_r3 = (u8 *) (FIELD(AT_Ip6RouteParam, u8 **, 0x1C) + (arg2 * 0x30));
    if ((s16) FIELD(temp_r3, s16 *, 0) != 1) {
        return -6;
    }
    return AT_DL_RawSend(arg2, FIELD(temp_r3, s16 *, 2), 2, arg1, arg0);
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


void AT_IP6_Timer(void) {
    Nd6Prefix pf;
    s16 AT_NDP_DAD(u8 *addr, s16 ifn);
    s32 AT_NDP_RD(s16 ifn);
    Nd6TickGlob *g;
    s16 i;
    s16 k;
    Nd6IfEnt *e;
    Nd6AddrEnt *a;

    g = (Nd6TickGlob *)AT_Ip6RouteParam;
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
                    AT_NDP_DAD(e->mAddr, i);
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
                AT_IP6_RouteIer(i, 0, (u8 *)&pf);
            }
            break;
        }
        if (e->mSolicits > 0 && e->mState != 0) {
            if (e->mSolTimer > 0) {
                e->mSolTimer--;
            } else {
                AT_NDP_RD(i);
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
                        AT_NDP_DAD(a->mAddr, i);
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
                    AT_IP6_RouteIer(i, 0, (u8 *)&pf);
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


s32 AT_IP6_RouteIer(s16 arg0, u32 arg1, u8 *arg2) {
    s32 *temp_r28;
    s32 sp24;
    s32 sp44;
    s32 sp34;
    s32 sp5C;
    s16 var_r0_10;
    u8 *gb = (u8 *)AT_Ip6RouteParam;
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
        var_r3 = AT_API_IERCall(arg0, arg1, arg2);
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
                    temp_r3_2 = AT_memcmp(var_r26 + 0x18, FIELD_B(arg2, s32 **, 0), 0x10);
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
                    temp_r3_3 = AT_memcmp(var_r26 + 8, FIELD_B(arg2, s32 **, 0), 0x10);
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
            AT_IP6_AutoAlias(arg2, arg0);
        }
        break;
    case 3:
        FIELD_B(AT_Ip6Param, u8 *, 0x14) = (u8) FIELD_B(arg2, s16 *, 4);
        break;
    case 4:
        FIELD_B(temp_r25, s16 *, 0x26) = (s16) (s32) FIELD_B(arg2, s16 *, 4);
        break;
    case 5:
        if (var_r3 == 1) {
            AT_memset(&sp5C, 0, 0x10);
            AT_IP6_RouteAdd((s32)((u8*)&sp5C), (s16)(0), (u8 *)(FIELD_B(arg2, s32 **, 0)), (s16)(arg0), (s16)(2), (s16)(4));
        }
        break;
    case 6:
        if (var_r3 == 1) {
            AT_memset(&sp5C, 0, 0x10);
            temp_r28 = FIELD_B(arg2, s32 **, 0);
            AT_IP6_MakeNetAddr((u8 *)((u8*)&sp44), (s16)(0), (u8 *)((u8*)&sp5C));
            var_r30 = FIELD_B(gb, s16 *, 0);
            var_r29 = FIELD_B(gb, u8 **, 0x18);
loop_57:
            if (var_r30 <= 0) {

            } else if (((s16) FIELD_B(var_r29, s16 *, 0) == 1) && ((s16) FIELD_B(var_r29, s16 *, 0x28) == 0)) {
                temp_r3_4 = AT_memcmp(var_r29 + 8, &sp44, 0x10);
                if (temp_r3_4 < 0) {
                    var_r0_3 = -1;
                } else if (temp_r3_4 > 0) {
                    var_r0_3 = 1;
                } else {
                    var_r0_3 = 0;
                }
                if (var_r0_3 == 0) {
                    temp_r3_5 = AT_memcmp(var_r29 + 0x18, temp_r28, 0x10);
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
            AT_memset(&sp5C, 0, 0x10);
            temp_r26 = FIELD_B(arg2, s32 **, 0);
            AT_IP6_MakeNetAddr((u8 *)((u8*)&sp34), (s16)(0), (u8 *)((u8*)&sp5C));
            var_r27 = FIELD_B(gb, s16 *, 0);
            var_r28 = FIELD_B(gb, u8 **, 0x18);
loop_77:
            if (var_r27 > 0) {
                if (((s16) FIELD_B(var_r28, s16 *, 0) == 1) && ((s16) FIELD_B(var_r28, s16 *, 0x28) == 0)) {
                    temp_r3_6 = AT_memcmp(var_r28 + 8, &sp34, 0x10);
                    if (temp_r3_6 < 0) {
                        var_r0_5 = -1;
                    } else if (temp_r3_6 > 0) {
                        var_r0_5 = 1;
                    } else {
                        var_r0_5 = 0;
                    }
                    if (var_r0_5 == 0) {
                        temp_r3_7 = AT_memcmp(var_r28 + 0x18, temp_r26, 0x10);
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
            AT_IP6_RouteAdd((s32)((u8*)&sp5C), (s16)(0), (u8 *)((s32 *) FIELD_B(arg2, s16 *, 4)), (s16)(arg0), (s16)(2), (s16)(4));
        }
        break;
    case 9:
        if (var_r3 == 1) {
            AT_memset(&sp5C, 0, 0x10);
            temp_r28_2 = FIELD_B(arg2, s32 **, 0);
            AT_IP6_MakeNetAddr((u8 *)((u8*)&sp24), (s16)(0), (u8 *)((u8*)&sp5C));
            var_r27_2 = FIELD_B(gb, s16 *, 0);
            var_r26_2 = FIELD_B(gb, u8 **, 0x18);
loop_97:
            if (var_r27_2 <= 0) {

            } else if (((s16) FIELD_B(var_r26_2, s16 *, 0) == 1) && ((s16) FIELD_B(var_r26_2, s16 *, 0x28) == 0)) {
                temp_r3_8 = AT_memcmp(var_r26_2 + 8, &sp24, 0x10);
                if (temp_r3_8 < 0) {
                    var_r0_7 = -1;
                } else if (temp_r3_8 > 0) {
                    var_r0_7 = 1;
                } else {
                    var_r0_7 = 0;
                }
                if (var_r0_7 == 0) {
                    temp_r3_9 = AT_memcmp(var_r26_2 + 0x18, temp_r28_2, 0x10);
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
            AT_IP6_MakeNetAddr((u8 *)((u8*)&sp14), (s16)(temp_r28_3), (u8 *)(FIELD_B(arg2, s32 **, 0)));
            var_r27_3 = FIELD_B(gb, s16 *, 0);
            var_r26_3 = FIELD_B(gb, u8 **, 0x18);
loop_117:
            if (var_r27_3 > 0) {
                if (((s16) FIELD_B(var_r26_3, s16 *, 0) == 1) && ((s16) FIELD_B(var_r26_3, s16 *, 0x28) == temp_r28_3)) {
                    temp_r3_10 = AT_memcmp(var_r26_3 + 8, &sp14, 0x10);
                    if (temp_r3_10 < 0) {
                        var_r0_9 = -1;
                    } else if (temp_r3_10 > 0) {
                        var_r0_9 = 1;
                    } else {
                        var_r0_9 = 0;
                    }
                    if (var_r0_9 == 0) {
                        temp_r3_11 = AT_memcmp(var_r26_3 + 0x18, temp_r25_2, 0x10);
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
            AT_IP6_RouteAdd((s32)(FIELD_B(arg2, s32 **, 0)), (s16)(0x80), (u8 *)(FIELD_B(arg2, s32 **, 0xC)), (s16)(arg0), (s16)(3), (s16)(4));
        }
        break;
    case 12:
        break;
    }
    return 0;
}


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


void AT_IP6_TimerPathMTU(void) {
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
    s32 r = AT_memcmp(a, b, 0x10);
    if (r < 0) {
        return -1;
    }
    if (r > 0) {
        return 1;
    }
    return 0;
}


s16 AT_IP6_GetPathMTU(arg0, arg1)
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

    tbl = AT_Ip6RouteParam;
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
    AT_memcpy(freeE + 2, arg0, 0x10);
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
s32 AT_IP6_SetPathMTU(u8 *addr, s16 mtu) {
    u8 *g = AT_Ip6RouteParam;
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
            r = AT_memcmp(e->mAddr, addr, 0x10);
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



s16 AT_IP6_GetMTU(s16 arg0) {
    u8 *temp_r3;

    if ((arg0 < 0) || (arg0 >= (s16) FIELD(AT_Ip6RouteParam, s16 *, 2))) {
        return -0x10A;
    }
    temp_r3 = (u8 *) (FIELD(AT_Ip6RouteParam, u8 **, 0x1C) + (arg0 * 0x30));
    if ((s16) FIELD(temp_r3, s16 *, 0) != 1) {
        return -2;
    }
    return FIELD(temp_r3, s16 *, 0x26);
}



/* Picks the source address for dst on interface n: of the interface's
 * addresses in dst's scope, the one sharing the longest prefix with it. */
s32 AT_IP6_SrcAddrSel(u8 *out, u8 *dst, s16 n) {
    Nd6TickGlob *g = (Nd6TickGlob *)AT_Ip6RouteParam;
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
    scope = AT_IP6_GetScope(dst);
    if (ifp->mUsed == 1) {
        if (ifp->mScope == scope) {
            len = AT_IP6_GetLongestMatchLen(ifp->mAddr, dst);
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
                len = AT_IP6_GetLongestMatchLen(a->mAddr, dst);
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
    AT_memcpy(out, best, 0x10);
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


s32 AT_IP6_InfoList(idx, cur, len, arg3)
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

    g = (Nd6RtrGlob *)AT_Ip6RouteParam;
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
    AT_memcpy(addr, ent->mAddr, 0x10);
    rec.mA = ent->mA;
    rec.mB = ent->mB;
    rec.mC = ent->mC;
    AT_VP_SetVptrLocal(&bc, &rec);
    AT_VP_Vmemcpy(cur, &bc, 0x1C);
    AT_VP_IncVptr(cur, 0x1C);
    node = ent->mPfx;
    count = 1;
    i = 0;
    for (len -= 0x1C; (u32)len >= 0x1C && node != NULL && i < g->mPfxMax; len -= 0x1C) {
        rec.mType = 6;
        AT_memcpy(addr, node->mAddr, 0x10);
        rec.mA = node->mA;
        rec.mB = node->mB;
        rec.mC = 0;
        AT_VP_SetVptrLocal(&bc, &rec);
        AT_VP_Vmemcpy(cur, &bc, 0x1C);
        AT_VP_IncVptr(cur, 0x1C);
        node = node->mNext;
        count++;
        i++;
    }
    if (AT_DL_Get_MacAddressLen(idx, ent->mIf) <= 6) {
        AT_DL_Get_MacAddress(idx, ent->mIf, arg3);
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


/* Removes interface idx's addresses, its routes and its multicast groups. */
s32 AT_IP6_IfDown(s16 idx) {
    s16 k;
    u8 dst2[0x10];
    Nd6Route *r;
    u8 gate[0x10];
    Nd6State *st = (Nd6State *)AT_Ip6RouteParam;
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
        if (AT_DL_IsLoopback(idx) == 0) {
            if (st->mIfCount <= 0) {
                ok = 0;
            } else if (st->mIfs[0].mState != 1) {
                ok = 0;
            } else {
                AT_memcpy(gate, st->mIfs[0].mAddr, 0x10);
                ok = 1;
            }
            if (ok != 0) {
                AT_IP6_MakeNetAddr(dst, 0x80, a->mAddr);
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
        AT_DL_Ctl_UniCast(idx, ifp->mIf, 2, a->mAddr);
        AT_IP6_GetSolicited(grp, a->mAddr);
        AT_DL_Ctl_MultiCast(idx, ifp->mIf, 2, grp);
        next = a->mNext;
        a->mState = 0;
        AT_memset(a->mAddr, 0, 0x10);
        a->m12 = 0;
        k++;
        a->mNext = 0;
        a = next;
    }
    if (AT_DL_IsLoopback(idx) == 0) {
        if (st->mIfCount <= 0) {
            ok = 0;
        } else if (st->mIfs[0].mState != 1) {
            ok = 0;
        } else {
            AT_memcpy(gate, st->mIfs[0].mAddr, 0x10);
            ok = 1;
        }
        if (ok != 0) {
            AT_IP6_MakeNetAddr(dst2, 0x80, ifp->mAddr);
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
    AT_IP6_GetSolicited(grp, ifp->mAddr);
    AT_DL_Ctl_MultiCast(idx, ifp->mIf, 2, grp);
    AT_IP6_GetAllNode(grp, 2);
    AT_DL_Ctl_MultiCast(idx, ifp->mIf, 2, grp);
    AT_IP6_GetAllNode(grp, 1);
    AT_DL_Ctl_MultiCast(idx, ifp->mIf, 2, grp);
    AT_DL_Close(idx, ifp->mIf);
    ifp->mState = 0;
    ifp->mIf = 0;
    ifp->m26 = 0;
    AT_memset(ifp->mAddr, 0, 0x10);
    ifp->m14 = 0;
    ifp->mAddrs = 0;
    ifp->m28 = 0;
    return 0;
}



s16 AT_IP6_AutoAlias(arg0, arg1)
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
    if ((arg1 <= 0) || (arg1 >= (s16) FIELD(AT_Ip6RouteParam, s16 *, 2))) {
        return -0x10A;
    }
    temp_r30 = FIELD(AT_Ip6RouteParam, u8 **, 0x1C) + (arg1 * 0x30);
    if ((s16) FIELD(temp_r30, s16 *, 0) != 1) {
        return -2;
    }
    AT_memset(&sp54, 0, 8);
    temp_r3 = AT_DL_GetEUI64(arg1, &sp5C);
    if (temp_r3 < 0) {
        return temp_r3;
    }
    temp_r21 = FIELD(arg0, s16 *, 4);
    temp_r20 = FIELD(arg0, s32 **, 0);
    if (temp_r21 > 0) {
        temp_r0 = temp_r21 / 8;
        AT_memcpy(&sp54, temp_r20, (s16) temp_r0);
        if ((temp_r0_2 = FIELD(arg0, s16 *, 4) % 8) != 0) {
            temp_r6 = (u8*)&sp54 + (s16) temp_r0;
            temp_r4 = 0xFF >> temp_r0_2;
            *temp_r6 = ((u8) temp_r4 & *temp_r6) | (*(temp_r20 + (s16) temp_r0) & ~(u8) temp_r4);
        }
    }
    temp_r3_2 = AT_memcmp(&sp54, temp_r30 + 4, 0x10);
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
        if ((var_r25 != NULL) && (var_r22_2 < (s16) FIELD(AT_Ip6RouteParam, s16 *, 4))) {
            if ((s16) FIELD(var_r25, s16 *, 0x16) == 0) {
                temp_r3_3 = AT_memcmp(&sp54, var_r25 + 2, 0x10);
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
            } else if (((s16) FIELD(arg0, s16 *, 4) == (s16) FIELD(var_r25, s16 *, 0x12)) && (AT_IP6_BitnCmp(FIELD(arg0, u8 **, 0), var_r25 + 2, FIELD(arg0, s16 *, 4)) == 0)) {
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
    var_r31 = FIELD(AT_Ip6RouteParam, u8 **, 0x20);
    var_r4 = 0;
loop_44:
    if (var_r4 < (s16) FIELD(AT_Ip6RouteParam, s16 *, 4)) {
        if ((s16) FIELD(var_r31, s16 *, 0) == 0) {
            FIELD(var_r31, s16 *, 0) = 1;
        } else {
            var_r4 += 1;
            var_r31 += 0x2C;
            goto loop_44;
        }
    }
    if (var_r4 >= (s16) FIELD(AT_Ip6RouteParam, s16 *, 4)) {
        return -0x10A;
    }
    var_r22 = AT_DL_Ctl_UniCast(arg1, FIELD(temp_r30, s16 *, 2), 1, &sp54);
    if (var_r22 < 0) {
        FIELD(var_r31, s16 *, 0) = 0;
        return var_r22;
    }
    AT_memcpy(var_r31 + 2, &sp54, 0x10);
    FIELD(var_r31, s16 *, 0x12) = (s16) FIELD(arg0, s16 *, 4);
    FIELD(var_r31, s16 *, 0x16) = 1;
    FIELD(var_r31, s16 *, 0x18) = 0;
    FIELD(var_r31, s16 *, 0x1A) = AT_IP6_GetScope((u8 *)((u8*)&sp54));
    if (AT_DL_NeedDAD(arg1) != 0) {
        FIELD(var_r31, s16 *, 0x14) = 1;
        var_r21_2 = 0;
        FIELD(var_r31, s16 *, 0x1C) = (s16) FIELD(AT_Ip6RouteParam, s16 *, 8);
        FIELD(var_r31, s16 *, 0x1E) = (s16) FIELD(AT_Ip6RouteParam, s16 *, 6);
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
        if (var_r4_2 < (s16) FIELD(AT_Ip6RouteParam, s16 *, 4)) {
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
    if ((s16) FIELD(AT_Ip6RouteParam, s16 *, 2) <= 0) {
        var_r0_3 = 0;
    } else if ((s16) *FIELD(AT_Ip6RouteParam, s16 **, 0x1C) != 1) {
        var_r0_3 = 0;
    } else {
        AT_memcpy(&sp44, FIELD(AT_Ip6RouteParam, s16 **, 0x1C) + 4, 0x10);
        var_r0_3 = 1;
    }
    if ((var_r0_3 == 0) || (var_r22 = AT_IP6_RouteAdd((s32)((u8*)&sp54), (s16)(0x80), (u8 *)((u8*)&sp44), (s16)(0), (s16)(3), (s16)(1)), ((var_r22 < 0) == 0))) {
        temp_r3_5 = AT_IP6_RouteSearch((u8 *)((u8*)&sp54), (s32)((u8*)&sp54));
        if ((temp_r3_5 != NULL) && ((s16) FIELD(temp_r3_5, s16 *, 0x28) == (s16) FIELD(arg0, s16 *, 4))) {
            if ((s16) FIELD(temp_r3_5, s16 *, 6) == arg1) {
                goto block_72;
            }
            goto block_92;
        }
        var_r22 = AT_IP6_RouteAdd((s32)((u8*)&sp54), (s16)(FIELD(arg0, s16 *, 4)), (u8 *)((u8*)&sp54), (s16)(arg1), (s16)(var_r21_2), (s16)(1));
        if (var_r22 >= 0) {
block_72:
            AT_IP6_GetSolicited((u8 *)((u8*)&sp34), (u8 *)((u8*)&sp54));
            var_r22 = AT_DL_Ctl_MultiCast(arg1, FIELD(temp_r30, s16 *, 2), 1, &sp34);
            if (var_r22 >= 0) {
                return 0;
            }
            temp_r23 = FIELD(arg0, s16 *, 4);
            AT_IP6_MakeNetAddr((u8 *)((u8*)&sp20), (s16)(temp_r23), (u8 *)((u8*)&sp54));
            var_r21_3 = FIELD(AT_Ip6RouteParam, s16 *, 0);
            var_r20 = FIELD(AT_Ip6RouteParam, u8 **, 0x18);
loop_91:
            if (var_r21_3 > 0) {
                if (((s16) FIELD(var_r20, s16 *, 0) == 1) && ((s16) FIELD(var_r20, s16 *, 0x28) == temp_r23)) {
                    temp_r3_6 = AT_memcmp(var_r20 + 8, &sp20, 0x10);
                    if (temp_r3_6 < 0) {
                        var_r0_4 = -1;
                    } else if (temp_r3_6 > 0) {
                        var_r0_4 = 1;
                    } else {
                        var_r0_4 = 0;
                    }
                    if (var_r0_4 == 0) {
                        temp_r3_7 = AT_memcmp(var_r20 + 0x18, &sp54, 0x10);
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
        if (AT_DL_IsLoopback(arg1) == 0) {
            AT_IP6_MakeNetAddr((u8 *)((u8*)&sp10), (s16)(0x80), (u8 *)((u8*)&sp54));
            var_r21_4 = FIELD(AT_Ip6RouteParam, s16 *, 0);
            var_r20_2 = FIELD(AT_Ip6RouteParam, u8 **, 0x18);
loop_110:
            if (var_r21_4 > 0) {
                if (((s16) FIELD(var_r20_2, s16 *, 0) == 1) && ((s16) FIELD(var_r20_2, s16 *, 0x28) == 0x80)) {
                    temp_r3_8 = AT_memcmp(var_r20_2 + 8, &sp10, 0x10);
                    if (temp_r3_8 < 0) {
                        var_r0_6 = -1;
                    } else if (temp_r3_8 > 0) {
                        var_r0_6 = 1;
                    } else {
                        var_r0_6 = 0;
                    }
                    if (var_r0_6 == 0) {
                        temp_r3_9 = AT_memcmp(var_r20_2 + 0x18, &sp44, 0x10);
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
    AT_DL_Ctl_UniCast(arg1, FIELD(temp_r30, s16 *, 2), 2, &sp54);
    if ((void *) FIELD(temp_r30, u8 **, 0x2C) == var_r31) {
        FIELD(temp_r30, u8 **, 0x2C) = NULL;
    } else {
        FIELD(var_r29, s32 *, 0x28) = 0;
    }
    return var_r22;
}



s16 AT_IP6_IfUp(u8 *arg0, s16 arg1, s16 arg2, s16 arg3, s32 arg4) {
    s32 sp3C;
    s32 sp6B;
    s32 sp64;
    s32 sp5C;
    s32 sp4C;
    u8 *gb = (u8 *)AT_Ip6RouteParam;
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
    AT_memset(&sp5C, 0, 0x10);
    if (AT_IP6_BitrnCmp((u8 *)((u8*)&sp6B), (u8 *)(arg0 + 0xF), (s16)(0x80 - arg1)) != 0) {
        AT_memcpy(&sp5C, arg0, 0x10);
        goto block_12;
    }
    temp_r3 = AT_DL_GetEUI64(arg3, &sp64);
    if (temp_r3 < 0) {
        FIELD(temp_r31, s16 *, 0) = 0;
        return temp_r3;
    }
    if (arg1 > 0) {
        temp_r0 = arg1 / 8;
        AT_memcpy(&sp5C, arg0, (s16) temp_r0);
        temp_r0_2 = arg1 % 8;
        if (temp_r0_2 != 0) {
            temp_r6 = (u8*)&sp5C + (s16) temp_r0;
            temp_r4 = 0xFF >> temp_r0_2;
            *temp_r6 = ((u8) temp_r4 & *temp_r6) | (*(arg0 + (s16) temp_r0) & ~(u8) temp_r4);
        }
    }
block_12:
    FIELD(temp_r31, s16 *, 2) = AT_DL_Open(arg3, 0x86DD, 0x10, &sp5C);
    if ((s16) FIELD(temp_r31, s16 *, 2) < 0) {
        FIELD(temp_r31, s16 *, 0) = 0;
        return FIELD(temp_r31, s16 *, 2);
    }
    temp_r3_2 = AT_DL_Get_MTU(arg3);
    if (temp_r3_2 < (s16) FIELD(gb, s16 *, 0x12)) {
        FIELD(temp_r31, s16 *, 0) = 0;
        return -6;
    }
    FIELD(temp_r31, s16 *, 0x26) = temp_r3_2;
    AT_memcpy(temp_r31 + 4, &sp5C, 0x10);
    FIELD(temp_r31, s16 *, 0x14) = arg1;
    FIELD(temp_r31, s16 *, 0x18) = 0;
    FIELD(temp_r31, s16 *, 0x1A) = arg2;
    FIELD(temp_r31, s16 *, 0x1C) = AT_IP6_GetScope((u8 *)((u8*)&sp5C));
    if (AT_DL_NeedDAD(arg3) != 0) {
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
    if (AT_DL_NeedRD(arg3) != 0) {
        FIELD(temp_r31, s16 *, 0x22) = (s16) FIELD(gb, s16 *, 0xE);
        FIELD(temp_r31, s16 *, 0x24) = (s16) FIELD(gb, s16 *, 0xC);
    } else {
        FIELD(temp_r31, s16 *, 0x22) = 0;
        FIELD(temp_r31, s16 *, 0x24) = 0;
    }
    FIELD(temp_r31, s32 *, 0x28) = arg4;
    var_r23 = 0;
    FIELD(temp_r31, s32 *, 0x2C) = 0;
    if (AT_DL_IsLoopback(arg3) == 0) {
        if ((s16) FIELD(gb, s16 *, 2) <= 0) {

        } else if ((s16) *FIELD(gb, s16 **, 0x1C) != 1) {

        } else {
            AT_memcpy(&sp4C, FIELD(gb, s16 **, 0x1C) + 4, 0x10);
            var_r23 = 1;
        }
        if ((var_r23 == 0) || (var_r26 = AT_IP6_RouteAdd((s32)((u8*)&sp5C), (s16)(0x80), (u8 *)((u8*)&sp4C), (s16)(0), (s16)(3), (s16)(1)), ((var_r26 < 0) == 0))) {
            var_r26 = AT_IP6_RouteAdd((s32)((u8*)&sp5C), (s16)(arg1), (u8 *)((u8*)&sp5C), (s16)(arg3), (s16)(var_r25), (s16)(1));
            if (var_r26 >= 0) {
                goto block_33;
            }
            goto block_55;
        }
        goto block_74;
    }
    var_r26 = AT_IP6_RouteAdd((s32)((u8*)&sp5C), (s16)(arg1), (u8 *)((u8*)&sp5C), (s16)(arg3), (s16)(var_r25), (s16)(1));
    if (var_r26 >= 0) {
block_33:
        AT_IP6_GetAllNode((u8 *)((u8*)&sp3C), (s8)(1));
        var_r26 = AT_DL_Ctl_MultiCast(arg3, FIELD(temp_r31, s16 *, 2), 1, &sp3C);
        if (var_r26 >= 0) {
            AT_IP6_GetAllNode((u8 *)((u8*)&sp3C), (s8)(2));
            var_r26 = AT_DL_Ctl_MultiCast(arg3, FIELD(temp_r31, s16 *, 2), 1, &sp3C);
            if (var_r26 >= 0) {
                AT_IP6_GetSolicited((u8 *)((u8*)&sp3C), (u8 *)((u8*)&sp5C));
                var_r26 = AT_DL_Ctl_MultiCast(arg3, FIELD(temp_r31, s16 *, 2), 1, &sp3C);
                if (var_r26 >= 0) {
                    return 0;
                }
            }
        }
        AT_IP6_MakeNetAddr((u8 *)((u8*)&sp28), (s16)(arg1), (u8 *)((u8*)&sp5C));
        var_r25_2 = FIELD(gb, s16 *, 0);
        var_r24 = FIELD(gb, u8 **, 0x18);
loop_54:
        if (var_r25_2 > 0) {
            if (((s16) FIELD(var_r24, s16 *, 0) == 1) && ((s16) FIELD(var_r24, s16 *, 0x28) == arg1)) {
                temp_r3_3 = AT_memcmp(var_r24 + 8, &sp28, 0x10);
                if (temp_r3_3 < 0) {
                    var_r0 = -1;
                } else if (temp_r3_3 > 0) {
                    var_r0 = 1;
                } else {
                    var_r0 = 0;
                }
                if (var_r0 == 0) {
                    temp_r3_4 = AT_memcmp(var_r24 + 0x18, &sp5C, 0x10);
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
    if (AT_DL_IsLoopback(arg3) == 0) {
        AT_IP6_MakeNetAddr((u8 *)((u8*)&sp18), (s16)(0x80), (u8 *)((u8*)&sp5C));
        var_r24_2 = FIELD(gb, s16 *, 0);
        var_r23_2 = FIELD(gb, u8 **, 0x18);
loop_73:
        if (var_r24_2 > 0) {
            if (((s16) FIELD(var_r23_2, s16 *, 0) == 1) && ((s16) FIELD(var_r23_2, s16 *, 0x28) == 0x80)) {
                temp_r3_5 = AT_memcmp(var_r23_2 + 8, &sp18, 0x10);
                if (temp_r3_5 < 0) {
                    var_r0_3 = -1;
                } else if (temp_r3_5 > 0) {
                    var_r0_3 = 1;
                } else {
                    var_r0_3 = 0;
                }
                if (var_r0_3 == 0) {
                    temp_r3_6 = AT_memcmp(var_r23_2 + 0x18, &sp4C, 0x10);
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
    AT_DL_Close(arg3, FIELD(temp_r31, s16 *, 2));
    FIELD(temp_r31, s16 *, 0) = 0;
    FIELD(temp_r31, s16 *, 2) = 0;
    FIELD(temp_r31, s16 *, 0x26) = 0;
    AT_memset(temp_r31 + 4, 0, 0x10);
    FIELD(temp_r31, s16 *, 0x14) = 0;
    return var_r26;
}



s32 AT_IP6_IsReachable(u8 *arg0, s32 arg1) {
    if (AT_IP6_RouteSearch(arg0, arg1) != 0U) {
        return 1;
    }
    return 0;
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


/* The route for dst: a host route at once, else the longest on-link
 * prefix, the longest router prefix, then the default router. */
u8 *AT_IP6_RouteSearch(u8 *dst, s32 ifp) {
    Rt6Glob *g;
    s16 i;
    Rt6Ent *e;
    Rt6Ent *link;
    Rt6Ent *rtr;
    Rt6Ent *def;
    s32 fill; /* the original's frame has one more word */

    g = (Rt6Glob *)AT_Ip6RouteParam;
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
            if (AT_IP6_BitnCmp(e->mAddr, dst, e->mPrefix) == 0) {
                return (u8 *)e;
            }
            break;
        case 1:
            if (Ip6IsMcast(dst)) {
                if (AT_IP6_IsMyIfAddr(ifp, e->mIf) != 0) {
                    link = e;
                }
            } else if (AT_IP6_BitnCmp(e->mAddr, dst, e->mPrefix) == 0) {
                if (Rt6IsLinkLocal(dst)) {
                    if (AT_IP6_IsMyIfAddr(ifp, e->mIf) != 0) {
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
            if (AT_IP6_IsUnspecified(e->mAddr) != 0) {
                if (def == NULL) {
                    def = e;
                }
            } else if (AT_IP6_BitnCmp(e->mAddr, dst, e->mPrefix) == 0) {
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



s16 AT_IP6_RouteAdd(s32 arg0, s16 arg1, u8 *arg2, s16 arg3, s16 arg4, s16 arg5) {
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
    if ((arg3 < 0) || (arg3 >= (s16) FIELD(AT_Ip6RouteParam, s16 *, 2))) {
        return -2;
    }
    if ((arg4 != 1) && (arg4 != 2) && (arg4 != 3) && (arg4 != 0)) {
        return -2;
    }
    if ((arg5 != 1) && (arg5 != 2) && (arg5 != 3) && (arg5 != 4)) {
        return -2;
    }
    AT_IP6_MakeNetAddr((u8 *)((u8*)&sp1C), (s16)(arg1), (u8 *)(arg0));
    var_r28 = FIELD(AT_Ip6RouteParam, u8 **, 0x18);
    var_r27 = NULL;
    var_r29 = 0;
loop_41:
    if (var_r29 >= (s16) FIELD(AT_Ip6RouteParam, s16 *, 0)) {
        goto block_42;
    }
    if ((s16) FIELD(var_r28, s16 *, 0) == 1) {
        if ((s16) FIELD(var_r28, s16 *, 0x28) == arg1) {
            temp_r3 = AT_memcmp(var_r28 + 8, &sp1C, 0x10);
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
                    temp_r3_2 = AT_memcmp(var_r28 + 0x18, arg2, 0x10);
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
    AT_memcpy(var_r27 + 8, &sp1C, 0x10);
    AT_memcpy(var_r27 + 0x18, arg2, 0x10);
    FIELD(var_r27, s16 *, 2) = arg4;
    FIELD(var_r27, s16 *, 4) = arg5;
    FIELD(var_r27, s16 *, 0x28) = arg1;
    FIELD(var_r27, s16 *, 6) = arg3;
    return 0;
}



s16 AT_IP6_NeedRD(s32 n) {
    return AT_DL_NeedND(n);
}



s32 AT_IP6_NeedND(s32 n) {
    return AT_DL_IsLoopback(n);
}



s16 AT_IP6_IsMyAddr(s32 arg0) {
    u8 *st;
    s16 i;
    s16 j;
    u8 *ifp;
    u8 *a;

    st = AT_Ip6RouteParam;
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



s16 AT_IP6_IsMyIfAddr(s32 arg0, s16 arg1) {
    u8 *st;
    u8 *ifp;
    s16 j;
    u8 *a;

    st = AT_Ip6RouteParam;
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



s32 AT_IP6_IsPreferred(s32 arg0, s16 arg1) {
    u8 *st;
    u8 *ifp;
    s16 j;
    u8 *a;

    st = AT_Ip6RouteParam;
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



s32 AT_IP6_IsValid(s32 arg0, s16 arg1) {
    u8 *st;
    u8 *ifp;
    s16 j;
    u8 *a;

    st = AT_Ip6RouteParam;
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



s32 AT_IP6_IsTentative(s32 arg0, s16 arg1) {
    u8 *st;
    u8 *ifp;
    s16 j;
    u8 *a;

    st = AT_Ip6RouteParam;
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



s32 AT_IP6_IsAnycast(u8 *arg0, s16 arg1) {
    u8 *st;
    u8 *ifp;
    s16 j;
    u8 *a;

    st = AT_Ip6RouteParam;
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



s32 AT_IP6_IsSolicited(u8 *arg0, s16 arg1) {
    u8 grp[0x10];
    u8 *st;
    u8 *ifp;
    s16 j;
    u8 *a;

    st = AT_Ip6RouteParam;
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
    AT_IP6_GetSolicited(grp, ifp + 4);
    if (Ip6CmpMtu(grp, arg0) == 0) {
        return 1;
    }
    for (a = *(u8 **)(ifp + 0x2C), j = 0; a != NULL && j < *(s16 *)(st + 4); a = *(u8 **)(a + 0x28), j++) {
        AT_IP6_GetSolicited(grp, a + 2);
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


s32 AT_IP6_IsIfSiteLocal(u8 *arg0, s16 arg1) {
    s32 fill;
    u8 *st;
    u8 *ifp;
    s16 j;
    u8 *a;

    st = AT_Ip6RouteParam;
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



s32 AT_IP6_GetLongestMatchLen(u8 *a, u8 *b) {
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



s16 AT_IP6_GetScope(u8 *arg0) {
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
        if (AT_IP6_IsLoopbackAddr(arg0 /* arity */) != 0) {
            return 1;
        }
        return 0;
    }
}



s16 AT_IP6_GetIfMacAddr(s32 arg0, s16 arg1, s16 arg2) {
    s16 n;
    u8 *ifp;

    if (arg2 < 0 || arg2 >= *(s16 *)(AT_Ip6RouteParam + 2)) {
        ifp = NULL;
    } else {
        ifp = *(u8 **)(AT_Ip6RouteParam + 0x1C);
        ifp += arg2 * 0x30;
        if (*(s16 *)ifp != 1) {
            ifp = NULL;
        }
    }
    if (ifp == NULL) {
        return -0x10A;
    }
    n = AT_DL_Get_MacAddressLen(arg2, *(s16 *)(ifp + 2));
    if (n < 0) {
        return n;
    }
    if (n > arg1) {
        return -2;
    }
    AT_DL_Get_MacAddress(arg2, *(s16 *)(ifp + 2), arg0);
    return n;
}



s32 AT_IP6_GetIfLinkLocal(u8 *arg0, s16 arg1) {
    u8 *st;
    u8 *ifp;
    s16 j;
    u8 *a;
    s16 n;

    st = AT_Ip6RouteParam;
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
        AT_memcpy(arg0, ifp + 4, 0x10);
        return 0;
    }
    a = *(u8 **)(ifp + 0x2C);
    j = 0;
    n = *(s16 *)(st + 4);
    for (; a != NULL && j < n; a = *(u8 **)(a + 0x28), j++) {
        if (Ip6IsLinkLocal(a + 2) != 0) {
            AT_memcpy(arg0, a + 2, 0x10);
            return 0;
        }
    }
    return -0x10A;
}



u8 *AT_IP6_GetIpEntry(arg0)
s16 arg0;
{
    u8 * temp_r3;

    if ((arg0 < 0) || (arg0 >= (s16) FIELD(AT_Ip6RouteParam, s16 *, 2))) {
        return NULL;
    }
    temp_r3 = FIELD(AT_Ip6RouteParam, u8 **, 0x1C) + (arg0 * 0x30);
    if (*(s16 *)temp_r3 != 1) {
        return NULL;
    }
    return temp_r3;
}



s32 AT_IP6_GetSolicited(u8 *arg0, u8 *arg1) {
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



s32 AT_IP6_GetAllRouter(u8 *arg0, s8 arg1) {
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



s32 AT_IP6_GetAllNode(u8 *arg0, s8 arg1) {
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



s32 AT_IP6_IsSiteLocal(u8 *arg0) {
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



s16 AT_IP6_IsLoopbackAddr(u8 *arg0) {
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



s16 AT_IP6_IsMulticast(u8 *arg0) {
    if ((u8) *arg0 == 0xFF) {
        return 1;
    }
    return 0;
}



s16 AT_IP6_IsUnspecified(u8 *arg0) {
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



s16 AT_IP6_AddrCmp(s32 a, s32 b) {
    s32 temp_r3;

    temp_r3 = AT_memcmp(a, b, 0x10); /* memcmp */
    if (temp_r3 < 0) {
        return -1;
    }
    if (temp_r3 > 0) {
        return 1;
    }
    return 0;
}



void AT_IP6_MakeNetAddr(u8 *arg0, s16 arg1, u8 *arg2) {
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



s16 AT_IP6_BitrnCmp(u8 *a, u8 *b, s16 bits) {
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



s16 AT_IP6_BitnCmp(u8 *a, u8 *b, s16 bits) {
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
