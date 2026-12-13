/* AVE-TCP: the UDP layer (its control blocks, "UCB") and the stack's start
 * and stop, the lock wrappers and the timer-task API. Names are
 * placeholders except the API's own. */
#include "avetcp/avetcp.h"

extern void* lbl_804A2378[]; /* the stack's lock */
void fn_800741A8(void* lock);
void fn_80074188(void* lock);
#define LOCK() fn_800741A8(lbl_804A2378[0])
#define UNLOCK() fn_80074188(lbl_804A2378[0])

void fn_80074940(void* dst, s32 c, u32 size); /* fills bytes */
void fn_80073E4C(s32* r);                     /* a random number */
void fn_800732A4(void* state);
void fn_800732A8(void* state);
void fn_800818FC(BufCursor* c, u32 addr);
void fn_8009F018(s16 n, s32 cb, s16 kind, s16 event); /* reports a socket event */
u16 fn_80088AB4(AveAddr* a, AveAddr* b, s32 proto, IoList* list, s32 mode); /* the checksum */
s16 fn_80088CF8(AveAddr* to, s32 a);
s16 fn_80088D58(AveAddr* a);              /* the address is unset */
s16 fn_80088DC0(AveAddr* a, AveAddr* b);  /* compares addresses */
s32 fn_80088C18(AveAddr* a, AveAddr* b);
s16 fn_80088B20(AveAddr* a, AveAddr* b);
s16 fn_80088A30(IoList* list, AveAddr* to, AveAddr* from, s32 a, s32 b, s32 proto);
s32 fn_80088C80(AveAddr* a);
s16 fn_80084F04(s16 n, s16 mtu);
s32 fn_8009DAB0();
void fn_8009DB58(RecvCallback cb, void* info, IoList* list);
s32 fn_80094C80(void (*task)(void));
s32 fn_80094D08(s32 ms, s32 a, void (*task)(void));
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

s32 fn_8009C3A0(void) {
    fn_800732A4(&gUdp);
    gUdp.mCount = 0;
    return 0;
}

s16 fn_8009C3E0(void) {
    s16 i;
    Ucb* u;

    fn_800732A8(&gUdp);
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
s32 fn_8009C47C(u16 port, u8 code) {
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
                fn_8009F018(i, u->mEvent, 2, ev);
            }
            break;
        }
    }
    return 0;
}

/* A received datagram: checks its sum and hands it to the block bound to
 * its addresses and ports (0), or reports an unreachable port. */
s32 fn_8009C528(IoList* list, AveAddr* from, AveAddr* to, s32 a) {
    BufCursor c;
    UdpHdr hdr;
    s16 i;
    IoVec* v;
    Ucb* u;

    v = &list->mVecs[1];
    fn_800818FC(&c, (u32)&hdr);
    fn_8008190C(&c, &v->mCur, 8);
    if (hdr.mSum != 0 && fn_80088AB4(from, to, 0x11, list, 0) != 0) {
        return -1;
    }
    u = gUdp.mUcbs;
    for (i = 0; i < gUdp.mCount; i++, u++) {
        if (u->mUsed == 0) {
            continue;
        }
        if (fn_80088D58(&u->mRemote) != 0) {
            if (u->mRemote.mFamily != 0 && u->mRemote.mFamily != from->mFamily) {
                continue;
            }
        } else if (fn_80088DC0(&u->mRemote, from) != 0) {
            continue;
        }
        if (fn_80088D58(&u->mLocal) != 0) {
            if (u->mLocal.mFamily != 0 && u->mLocal.mFamily != to->mFamily) {
                continue;
            }
        } else if (fn_80088DC0(&u->mLocal, to) != 0) {
            continue;
        }
        if ((u->mRemotePort == 0 || u->mRemotePort == hdr.mSrc) && u->mLocalPort == hdr.mDst) {
            list->unk8 -= 8;
            v->mLen -= 8;
            fn_800817EC(&v->mCur, 8);
            if (fn_8009DAB0(list, from, to, hdr.mSrc, u->mRecv, i) != 0) {
                return -1;
            }
            return 0;
        }
    }
    if (fn_80088CF8(to, a) == 1) {
        return 0;
    }
    return -2;
}

/* Sends a datagram on block n: fills in the header and its sum. */
s16 fn_8009C70C(s16 n, IoList* list, AveAddr* from, AveAddr* to, u16 port, AveAddr* via) {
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
    if (fn_80088D58(&u->mRemote) == 0) {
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
    if (fn_80088C18(to, from) == 0) {
        fn_8009F018(n, u->mEvent, 2, 0x80);
        return -6;
    }
    r = fn_80088B20(from, to);
    if (r < 0) {
        return r;
    }
    u->mLen = list->unk8 + 8;
    len = list->unk8;
    k = list->mCount;
    list->mVecs[k].mLen = 8;
    list->unk8 = len + 8;
    fn_800818FC(&list->mVecs[k].mCur, (u32)&u->mSrcPort);
    list->mCount++;
    u->mSum = 0;
    u->mSum = fn_80088AB4(from, to, 0x11, list, 1);
    return fn_80088A30(list, to, from, (s32)via + 4, (s32)via + 4, 0x11);
}

/* Closes block n. */
s32 fn_8009C8BC(s16 n) {
    Ucb* u;

    if (n < 0 || n >= gUdp.mCount) {
        return -4;
    }
    u = gUdp.mUcbs;
    u += n;
    if (u->mUsed == 0) {
        return -4;
    }
    fn_8009F018(n, u->mEvent, 2, 0xFF);
    u->mUsed = 0;
    return 0;
}

/* Connects block n to a remote address and port, with its callbacks. */
s32 fn_8009C944(n, addr, port, event, cb)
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
        fn_80074960(&u->mRemote, addr, 0x14);
    } else {
        fn_80074940(&u->mRemote, 0, 0x14);
    }
    u->mRemotePort = port;
    u->mDstPort = port;
    u->mEvent = event;
    u->mRecv = cb;
    return 0;
}

u16 fn_8009CC5C(void);

/* Binds block n to a local address and port (0: a free one). */
s32 fn_8009CA28(n, addr, port)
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
    if (addr != 0 && fn_80088C80(addr) < 0) {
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
        fn_80074960(&u->mLocal, addr, 0x14);
    } else {
        fn_80074940(&u->mLocal, 0, 0x14);
    }
    if (port != 0) {
        u->mLocalPort = port;
    } else {
        u->mLocalPort = fn_8009CC5C();
    }
    u->mSrcPort = u->mLocalPort;
    return 0;
}

/* A free block, set up: its index, or -0x104. */
s16 fn_8009CB7C(void) {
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
            fn_80074940(&u->mRemote, 0, 0x14);
            fn_80074940(&u->mLocal, 0, 0x14);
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
u16 fn_8009CC5C(void) {
    UdpState* st;
    u16* p;
    s32 r;

    st = &gUdp;
    p = &st->mNextPort;
    if (*p == 0) {
        fn_80073E4C(&r);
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

/* Sets interface n's MTU (kind 1 only). */
s16 some_if_init(s16 n, s32 kind, u32 mtu) {
    s16 r;

    if (n < 0) {
        return -2;
    }
    LOCK();
    if (kind != 1) {
        r = -2;
    } else if (mtu < 0x240 || mtu > 0x7FFF) {
        r = -2;
    } else {
        r = fn_80084F04(n, mtu);
        if (r != 0) {
            r = -2;
        }
    }
    UNLOCK();
    return r;
}

s32 fn_80094978(void);
s32 fn_80084A90(void);
s32 fn_800909E8(void);
s32 fn_8008C5DC(void);
s32 fn_8008A254(void);
s32 fn_8008B3BC(void);
s32 fn_80088F2C(void);
s32 fn_80093978(void);
s32 fn_8009507C(void);
s32 fn_80081418(void);
s32 fn_8009054C(void);
s32 fn_800948FC(void);
s16 fn_80094930(u32 n);
s16 fn_8009058C(void);
s16 fn_80081448(void);
s16 fn_800950D4(void);
s16 fn_800939C8(void);
s16 fn_80088F74(void);
s16 fn_8008B408(void);
s16 fn_8008A29C(void);
s16 fn_8008C63C(void);
s16 fn_80090A34(void);
s16 fn_80084AC0(void);
s16 fn_80094A00(void);

s32 avetcp_term(void) {
    fn_80094978();
    fn_80084A90();
    fn_800909E8();
    fn_8008C5DC();
    fn_8008A254();
    fn_8008B3BC();
    fn_80088F2C();
    fn_80093978();
    fn_8009C3A0();
    fn_8009507C();
    fn_80081418();
    fn_8009054C();
    fn_800948FC();
    return 0;
}

extern char lbl_800F56E8[]; /* the version banner */
extern u32 lbl_804D8BF8;    /* the times started */
extern u8* lbl_804D9F40;

/* Starts the stack, module by module (stopping the started ones when one
 * fails). */
s16 avetcp_init(void) {
    s16 r;

    if (*lbl_804D9F40 != 0xA) {
        return -1;
    }
    if (lbl_804D8BF8 == 0) {
        OSReport(lbl_800F56E8);
    }
    r = fn_80094930(lbl_804D8BF8++);
    if (r < 0) {
        return r;
    }
    r = fn_8009058C();
    if (r < 0) {
        goto stop1;
    }
    r = fn_80081448();
    if (r < 0) {
        goto stop2;
    }
    r = fn_800950D4();
    if (r < 0) {
        goto stop3;
    }
    r = fn_8009C3E0();
    if (r < 0) {
        goto stop4;
    }
    r = fn_800939C8();
    if (r < 0) {
        goto stop5;
    }
    r = fn_80088F74();
    if (r < 0) {
        goto stop6;
    }
    r = fn_8008B408();
    if (r < 0) {
        goto stop7;
    }
    r = fn_8008A29C();
    if (r < 0) {
        goto stop8;
    }
    r = fn_8008C63C();
    if (r < 0) {
        goto stop9;
    }
    r = fn_80090A34();
    if (r < 0) {
        goto stop10;
    }
    r = fn_80084AC0();
    if (r < 0) {
        goto stop11;
    }
    r = fn_80094A00();
    if (r >= 0) {
        return 0;
    }
    fn_80084A90();
stop11:
    fn_800909E8();
stop10:
    fn_8008C5DC();
stop9:
    fn_8008A254();
stop8:
    fn_8008B3BC();
stop7:
    fn_80088F2C();
stop6:
    fn_80093978();
stop5:
    fn_8009C3A0();
stop4:
    fn_8009507C();
stop3:
    fn_80081418();
stop2:
    fn_8009054C();
stop1:
    fn_800948FC();
    return r;
}

s32 fn_8009CFE4(void) {
    UNLOCK();
    return 0;
}

s32 fn_8009D014(void) {
    LOCK();
    return 0;
}

/* Stops a timer task. */
s32 fn_8009D044(void (*task)(void)) {
    s32 r;

    if (task == 0) {
        return -2;
    }
    LOCK();
    r = fn_80094C80(task);
    UNLOCK();
    return r;
}

/* Starts a timer task every ms milliseconds. */
s32 fn_8009D0AC(void (*task)(void), s32 ms) {
    s32 r;

    if (task == 0) {
        return -2;
    }
    if (ms <= 0) {
        return -2;
    }
    LOCK();
    r = fn_80094D08(ms, 0, task);
    UNLOCK();
    return r;
}

/* What a raw-IP receive callback is given. */
typedef struct RawRecvInfo {
    /* 0x00 */ s16 mHandle;
    /* 0x02 */ s16 mLen;
    /* 0x04 */ s32 m4;
    /* 0x08 */ u8 mSrc[0x10];
    /* 0x18 */ u8 mDst[0x10];
} RawRecvInfo;

/* A raw datagram for a socket: hands it to the receive callback. */
s32 fn_8009D138(IoList* list, const u8* src, const u8* dst, RecvCallback cb, s32 n) {
    RawRecvInfo info;

    info.mHandle = n | 0xC00;
    info.mLen = list->unk8 - list->mVecs[0].mLen;
    info.m4 = 0;
    fn_80074960(info.mSrc, src, 0x10);
    fn_80074960(info.mDst, dst, 0x10);
    if (cb != 0) {
        fn_8009DB58(cb, &info, list);
    }
    return 0;
}
