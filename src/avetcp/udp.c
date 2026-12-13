/* AVE-TCP: the UDP layer (its control blocks, "UCB") and the stack's start
 * and stop, the lock wrappers and the timer-task API. */
#include "avetcp/avetcp.h"

extern void* AT_TaskParam[]; /* the stack's lock */
void AT_WaitSemaphore(void* lock);
void AT_SignalSemaphore(void* lock);
#define LOCK() AT_WaitSemaphore(AT_TaskParam[0])
#define UNLOCK() AT_SignalSemaphore(AT_TaskParam[0])

void AT_memset(void* dst, s32 c, u32 size); /* fills bytes */
void AT_GetCounter(s32* r);                     /* a random number */
void AT_UDP_Unassign(void* state);
void AT_UDP_Assign(void* state);
void AT_VP_SetVptrLocal(BufCursor* c, u32 addr);
void AT_API_ASRCall(s16 n, s32 cb, s16 kind, s16 event); /* reports a socket event */
u16 AT_IP_Chksum(AveAddr* a, AveAddr* b, s32 proto, IoList* list, s32 mode); /* the checksum */
s16 AT_IP_IsBroadcast(AveAddr* to, s32 a);
s16 AT_IP_IsAnyAddress(AveAddr* a);              /* the address is unset */
s16 AT_IP_AddrCmp(AveAddr* a, AveAddr* b);  /* compares addresses */
s32 AT_IP_IsReachable(AveAddr* a, AveAddr* b);
s16 AT_IP_SetSrcFromDst(AveAddr* a, AveAddr* b);
s16 AT_IP_Send(IoList* list, AveAddr* to, AveAddr* from, s32 a, s32 b, s32 proto);
s32 AT_IP_MatchMyIpaddr(AveAddr* a);
s16 AT_DL_Set_MTU(s16 n, s16 mtu);
s32 AT_API_UdpRecv();
void AT_API_rcv_call(RecvCallback cb, void* info, IoList* list);
s32 AT_TASK_ResetTimer(void (*task)(void));
s32 AT_TASK_SetTimer(s32 ms, s32 a, void (*task)(void));
void OSReport(const char* fmt, ...);

/* A UDP control block (0x44 bytes). */
typedef struct Ucb {
    /* 0x00 */ u8 mMagic[3]; /* "UCB" */
    /* 0x03 */ u8 mIndex;
    /* 0x04 */ u16 mUsed;
    /* 0x06 */ u16 mSrcPort; /* the header sent: source port */
    /* 0x08 */ u16 mDstPort;
    /* 0x0A */ u16 mLen;
    /* 0x0C */ u16 mSum;
    /* 0x0E */ u16 mLocalPort;
    /* 0x10 */ u16 mRemotePort;
    /* 0x14 */ AveAddr mLocal;
    /* 0x28 */ AveAddr mRemote;
    /* 0x3C */ RecvCallback mRecv;
    /* 0x40 */ s32 mEvent;
} Ucb;

/* The UDP layer's state (lbl_804A2528). */
typedef struct UdpState {
    /* 0x0 */ s16 mCount;
    /* 0x2 */ u16 mNextPort;
    /* 0x4 */ u16 mMaxPort;
    /* 0x6 */ u16 mMinPort;
    /* 0x8 */ Ucb* mUcbs;
} UdpState;

extern UdpState lbl_804A2528;
#define gUdp lbl_804A2528

/* A UDP header. */
typedef struct UdpHdr {
    /* 0x0 */ u16 mSrc;
    /* 0x2 */ u16 mDst;
    /* 0x4 */ u16 mLen;
    /* 0x6 */ u16 mSum;
} UdpHdr;

s32 AT_UDP_Term(void) {
    AT_UDP_Unassign(&gUdp);
    gUdp.mCount = 0;
    return 0;
}



s16 AT_UDP_Init(void) {
    s16 i;
    Ucb* u;

    AT_UDP_Assign(&gUdp);
    u = gUdp.mUcbs;
    for (i = 0; i < gUdp.mCount; u++) {
        u->mMagic[0] = 'U';
        u->mMagic[1] = 'C';
        u->mMagic[2] = 'B';
        u->mIndex = i++;
        u->mUsed = 0;
    }
    gUdp.mNextPort = 0;
    gUdp.mMaxPort = 0x7FF;
    gUdp.mMinPort = 0x400;
    return 0;
}



/* An ICMP error for a local port: tells its socket. */
s32 AT_UDP_ComeIcmpUnreach(u16 port, u8 code) {
    Ucb* u;
    s16 i;
    s16 ev;

    i = 0;
    u = gUdp.mUcbs;
    for (; i < gUdp.mCount; i++, u++) {
        if (u->mUsed != 0 && u->mLocalPort == port) {
            ev = 0;
            if ((u8)(code - 2) <= 1) {
                ev = 0x81;
            } else if (code <= 1) {
                ev = 0x80;
            }
            if (ev != 0) {
                AT_API_ASRCall(i, u->mEvent, 2, ev);
            }
            break;
        }
    }
    return 0;
}



/* A received datagram: checks its sum and hands it to the block bound to
 * its addresses and ports (0), or reports an unreachable port. */
s32 AT_UDP_Recv(IoList* list, AveAddr* from, AveAddr* to, s32 a) {
    BufCursor c;
    UdpHdr hdr;
    s16 i;
    IoVec* v;
    Ucb* u;

    v = &list->mVecs[1];
    AT_VP_SetVptrLocal(&c, (u32)&hdr);
    AT_VP_Vmemcpy(&c, &v->mCur, 8);
    if (hdr.mSum != 0 && AT_IP_Chksum(from, to, 0x11, list, 0) != 0) {
        return -1;
    }
    u = gUdp.mUcbs;
    for (i = 0; i < gUdp.mCount; i++, u++) {
        if (u->mUsed == 0) {
            continue;
        }
        if (AT_IP_IsAnyAddress(&u->mRemote) != 0) {
            if (u->mRemote.mFamily != 0 && u->mRemote.mFamily != from->mFamily) {
                continue;
            }
        } else if (AT_IP_AddrCmp(&u->mRemote, from) != 0) {
            continue;
        }
        if (AT_IP_IsAnyAddress(&u->mLocal) != 0) {
            if (u->mLocal.mFamily != 0 && u->mLocal.mFamily != to->mFamily) {
                continue;
            }
        } else if (AT_IP_AddrCmp(&u->mLocal, to) != 0) {
            continue;
        }
        if ((u->mRemotePort == 0 || u->mRemotePort == hdr.mSrc) && u->mLocalPort == hdr.mDst) {
            list->unk8 -= 8;
            v->mLen -= 8;
            AT_VP_IncVptr(&v->mCur, 8);
            if (AT_API_UdpRecv(list, from, to, hdr.mSrc, u->mRecv, i) != 0) {
                return -1;
            }
            return 0;
        }
    }
    if (AT_IP_IsBroadcast(to, a) == 1) {
        return 0;
    }
    return -2;
}



/* Sends a datagram on block n: fills in the header and its sum. */
s16 AT_UDP_Send(s16 n, IoList* list, AveAddr* from, AveAddr* to, u16 port, AveAddr* via) {
    Ucb* u;
    s16 r;
    s32 len;
    s32 k;

    if (n < 0 || n >= gUdp.mCount) {
        return -4;
    }
    u = &gUdp.mUcbs[n];
    if (u->mUsed == 0) {
        return -4;
    }
    if (AT_IP_IsAnyAddress(&u->mRemote) == 0) {
        to = &u->mRemote;
    }
    if (u->mLocal.mFamily != 0) {
        from = &u->mLocal;
    }
    if (from->mFamily != 0 && from->mFamily != to->mFamily) {
        return -2;
    }
    if (u->mRemotePort != 0) {
        u->mDstPort = u->mRemotePort;
    } else {
        u->mDstPort = port;
    }
    if (AT_IP_IsReachable(to, from) == 0) {
        AT_API_ASRCall(n, u->mEvent, 2, 0x80);
        return -6;
    }
    r = AT_IP_SetSrcFromDst(from, to);
    if (r < 0) {
        return r;
    }
    u->mLen = list->unk8 + 8;
    len = list->unk8;
    k = list->mCount;
    list->mVecs[k].mLen = 8;
    list->unk8 = len + 8;
    AT_VP_SetVptrLocal(&list->mVecs[k].mCur, (u32)&u->mSrcPort);
    list->mCount++;
    u->mSum = 0;
    u->mSum = AT_IP_Chksum(from, to, 0x11, list, 1);
    return AT_IP_Send(list, to, from, (s32)via + 4, (s32)via + 4, 0x11);
}



/* Closes block n. */
s32 AT_UDP_Close(s16 n) {
    Ucb* u;

    if (n < 0 || n >= gUdp.mCount) {
        return -4;
    }
    u = gUdp.mUcbs;
    u += n;
    if (u->mUsed == 0) {
        return -4;
    }
    AT_API_ASRCall(n, u->mEvent, 2, 0xFF);
    u->mUsed = 0;
    return 0;
}



/* Connects block n to a remote address and port, with its callbacks. */
s32 AT_UDP_Open(n, addr, port, event, cb)
s16 n;
AveAddr* addr;
s16 port;
s32 event;
RecvCallback cb;
{
    Ucb* u;

    if (n < 0 || n >= gUdp.mCount) {
        return -4;
    }
    u = gUdp.mUcbs;
    u += n;
    if (u->mUsed == 0) {
        return -4;
    }
    if (u->mRecv != 0) {
        return -4;
    }
    if (addr->mFamily != 0) {
        AT_memcpy(&u->mRemote, addr, 0x14);
    } else {
        AT_memset(&u->mRemote, 0, 0x14);
    }
    u->mRemotePort = port;
    u->mDstPort = port;
    u->mEvent = event;
    u->mRecv = cb;
    return 0;
}


u16 AT_UDP_GenerateMyPort(void);


/* Binds block n to a local address and port (0: a free one). */
s32 AT_UDP_Bind(n, addr, port)
s16 n;
AveAddr* addr;
u16 port;
{
    s16 i;
    Ucb* p;
    Ucb* u;

    if (n < 0 || n >= gUdp.mCount) {
        return -4;
    }
    if (addr != 0 && AT_IP_MatchMyIpaddr(addr) < 0) {
        return -4;
    }
    u = gUdp.mUcbs;
    u += n;
    if (u->mUsed == 0) {
        return -4;
    }
    if (port != 0) {
        p = gUdp.mUcbs;
        for (i = 0; i < gUdp.mCount; i++, p++) {
            if (p->mUsed != 0 && p->mLocalPort == port) {
                return -3;
            }
        }
    }
    if (addr->mFamily != 0) {
        AT_memcpy(&u->mLocal, addr, 0x14);
    } else {
        AT_memset(&u->mLocal, 0, 0x14);
    }
    if (port != 0) {
        u->mLocalPort = port;
    } else {
        u->mLocalPort = AT_UDP_GenerateMyPort();
    }
    u->mSrcPort = u->mLocalPort;
    return 0;
}



/* A free block, set up: its index, or -0x104. */
s16 AT_UDP_Create(void) {
    s16 i;
    Ucb* u;

    i = 0;
    u = gUdp.mUcbs;
    for (; i < gUdp.mCount; i++, u++) {
        if (u->mUsed == 0) {
            u->mMagic[0] = 'U';
            u->mMagic[1] = 'C';
            u->mMagic[2] = 'B';
            u->mIndex = i;
            u->mUsed = 1;
            u->mSrcPort = 0;
            u->mDstPort = 0;
            u->mLen = 0;
            u->mSum = 0;
            u->mLocalPort = 0;
            u->mRemotePort = 0;
            AT_memset(&u->mRemote, 0, 0x14);
            AT_memset(&u->mLocal, 0, 0x14);
            u->mRecv = 0;
            u->mEvent = 0;
            return i;
        }
    }
    return -0x104;
}


static inline s16 PortUsed(UdpState* st, u16 port) {
    s16 i;
    Ucb* u;

    u = st->mUcbs;
    for (i = 0; i < st->mCount; i++, u++) {
        if (u->mUsed == 1 && port == u->mLocalPort) {
            return 1;
        }
    }
    return 0;
}


/* The next free ephemeral port (from a random start). */
u16 AT_UDP_GenerateMyPort(void) {
    UdpState* st;
    u16* p;
    s32 r;

    st = &gUdp;
    p = &st->mNextPort;
    if (*p == 0) {
        AT_GetCounter(&r);
        *p = st->mMinPort;
        *p |= r & 0x3FF;
    } else if (*p < st->mMaxPort) {
        *p = *p + 1;
    } else {
        *p = st->mMinPort;
    }
    while (PortUsed(st, *p)) {
        if (*p < st->mMaxPort) {
            (*p)++;
        } else {
            *p = st->mMinPort;
        }
    }
    return *p;
}
