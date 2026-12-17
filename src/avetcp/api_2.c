/* AVE-TCP: the socket API: routes, raw IP and UDP sockets, TCP
 * connections (receive, send, accept, listen, connect, bind, create and
 * their completion callbacks) and the interfaces' up/down/config. Each call
 * takes the stack's lock; a socket handle is its index with the kind in
 * bits 10-11 (0: TCP, 0x400: UDP, 0x800: raw IP). */
#include "avetcp/avetcp.h"
#include "task.h"

void AT_WaitSemaphore(void* lock);
void AT_SignalSemaphore(void* lock);
void AT_GetTaskId(s32* queue);  /* prepares a thread queue */
void AT_SleepTask(void);        /* sleeps */
void AT_WakeUpTask(s32 queue);   /* wakes a queue */
void AT_memset(void* dst, s32 c, u32 size);
void AT_VP_SetVptrExternal(BufCursor* c, u32 addr);
IoList* AT_VP_AllocBuffs(void);
void AT_VP_FreeBuffs(IoList* list);
int OSDisableInterrupts(void);
int OSRestoreInterrupts(int level);

#define LOCK() AT_WaitSemaphore(AT_TaskParam[0])
#define UNLOCK() AT_SignalSemaphore(AT_TaskParam[0])
#define TCB(n) (&gTcbTable[n])

s32 AT_IP4_RouteAdd(s32 a, s32 b, s32 c, s32 d, s32 e, s32 f);

s32 route4_add(s32 a, s32 b, s32 c) {
    s32 r;

    LOCK();
    r = AT_IP4_RouteAdd(a, b, c, 1, 0, 0);
    UNLOCK();
    return r;
}


s32 AT_IP4_DataChksum(IoList* list, s32 a);


s32 ip4_chksum(s8 count, UserPiece* pieces) {
    s16 i;
    IoList* list;
    s32 r;

    LOCK();
    list = AT_VP_AllocBuffs();
    if (list == 0) {
        UNLOCK();
        return 0;
    }
    list->mCount = count;
    list->unk8 = 0;
    for (i = count - 1; i >= 0; i--, pieces++) {
        list->unk8 += pieces->mLen;
        list->mVecs[i].mLen = pieces->mLen;
        AT_VP_SetVptrExternal(&list->mVecs[i].mCur, pieces->mAddr);
    }
    r = AT_IP4_DataChksum(list, 1);
    AT_VP_FreeBuffs(list);
    UNLOCK();
    return r;
}


s32 AT_IP4_Close(s16 n);


s32 ip4_close(s32 h) {
    s32 r;
    s16 n;

    if ((h & 0xC00) != 0x800) {
        return -4;
    }
    n = h & ~0xC00;
    LOCK();
    r = AT_IP4_Close(n);
    UNLOCK();
    return r;
}


/* The header options of a raw send. */
typedef struct IpOpts {
    /* 0x0 */ u8 mTos;
    /* 0x1 */ u8 mTtl;
    /* 0x2 */ u8 mFlags;
} IpOpts;

s32 AT_IP4_ApiSend(IoList* list, s32 h, s32 a, s32 b, u8 ttl, u8 flags, u8 tos);


s32 ip4_send(s32 h, s32 a, s32 b, IpOpts* opts, s8 count, UserPiece* pieces) {
    UserPiece* p;
    u16 i;
    IoList* list;
    s32 r;
    u8 ttl;
    u8 flags;
    u8 tos;

    if ((h & 0xC00) != 0x800) {
        return -4;
    }
    h &= ~0xC00;
    if (count > 3) {
        return -2;
    }
    LOCK();
    list = AT_VP_AllocBuffs();
    if (list == 0) {
        UNLOCK();
        return -0x101;
    }
    list->mCount = 0;
    list->unk8 = 0;
    for (i = count, p = pieces + i; (u16)i != 0; p--, i--) {
        if (p[-1].mLen < 0) {
            AT_VP_FreeBuffs(list);
            UNLOCK();
            return -2;
        }
        list->unk8 += p[-1].mLen;
        list->mVecs[list->mCount].mLen = p[-1].mLen;
        AT_VP_SetVptrExternal(&list->mVecs[list->mCount].mCur, p[-1].mAddr);
        list->mCount++;
    }
    if (list->unk8 > 0x7FEB) {
        AT_VP_FreeBuffs(list);
        UNLOCK();
        return -2;
    }
    if (list->unk8 == 0) {
        AT_VP_FreeBuffs(list);
        UNLOCK();
        return 0;
    }
    if (opts != 0) {
        ttl = opts->mTtl;
        flags = opts->mFlags;
        tos = opts->mTos;
    } else {
        ttl = 0;
        flags = 0;
        tos = 0;
    }
    r = AT_IP4_ApiSend(list, h, a, b, ttl, flags, tos);
    AT_VP_FreeBuffs(list);
    UNLOCK();
    return r;
}


s16 AT_IP4_Open(s16 n, s32 a, s32 b, s32 c);
s16 AT_IP4_Bind(s16 n, s32 a, s32 b);
s16 AT_IP4_Create(void);


s16 ip4_open(s32 a, s32 b, s32 c, s32 d, s32 e) {
    s16 n;
    s16 r;

    LOCK();
    n = AT_IP4_Create();
    if (n < 0) {
        UNLOCK();
        return n;
    }
    r = AT_IP4_Bind(n, a, c);
    if (r < 0) {
        AT_IP4_Close(n);
        UNLOCK();
        return r;
    }
    r = AT_IP4_Open(n, b, d, e);
    if (r < 0) {
        AT_IP4_Close(n);
        UNLOCK();
        return r;
    }
    n |= 0x800;
    UNLOCK();
    return n;
}


/* What a receive callback is given: the socket, the data's length and the
 * sender. */

void AT_API_rcv_call(RecvCallback cb, RecvInfo* info, IoList* list);


s32 AT_API_Ip4Recv(IoList* list, s32 a, s32 b, RecvCallback cb, s32 n) {
    RecvInfo info;

    info.mHandle = n | 0x800;
    info.mLen = list->unk8 - list->mVecs[0].mLen;
    info.m4 = 0;
    info.m8 = a;
    info.mC = b;
    if (cb != 0) {
        AT_API_rcv_call(cb, &info, list);
    }
    return 0;
}


s32 AT_UDP_Close(s16 n);


s32 udp_close(s32 h) {
    s32 r;
    s16 n;

    if ((h & 0xC00) != 0x400) {
        return -4;
    }
    n = h & ~0xC00;
    LOCK();
    r = AT_UDP_Close(n);
    UNLOCK();
    return r;
}



s16 AT_UDP_Send(s32 n, IoList* list, AveAddr* from, AveAddr* to, s32 port, AveAddr* via);


s16 udp_send(s32 h, AveAddr* from, AveAddr* to, s32 port, AveAddr* via, s8 count, UserPiece* pieces) {
    AveAddr none;
    u8 noVia[0x10];
    UserPiece* p;
    u16 i;
    IoList* list;
    s16 r;

    if ((h & 0xC00) != 0x400) {
        return -4;
    }
    h &= ~0xC00;
    AT_memset(&none, 0, 0x14);
    if (to != 0) {
        if (to->mFamily == 0) {
            return -2;
        }
    } else {
        to = &none;
    }
    if (from == 0) {
        from = &none;
    }
    if (via != 0 && via->mFamily != 0) {
        if (via->mFamily != to->mFamily) {
            return -2;
        }
    } else {
        AT_memset(noVia, 0, 0x10);
        via = (AveAddr*)noVia;
    }
    LOCK();
    if (count > 3) {
        UNLOCK();
        return -2;
    }
    list = AT_VP_AllocBuffs();
    if (list == 0) {
        UNLOCK();
        return -0x101;
    }
    list->mCount = 0;
    list->unk8 = 0;
    for (i = count, p = pieces + i; (u16)i != 0; p--, i--) {
        if (p[-1].mLen < 0) {
            AT_VP_FreeBuffs(list);
            UNLOCK();
            return -2;
        }
        list->unk8 += p[-1].mLen;
        list->mVecs[list->mCount].mLen = p[-1].mLen;
        AT_VP_SetVptrExternal(&list->mVecs[list->mCount].mCur, p[-1].mAddr);
        list->mCount++;
    }
    if (list->unk8 > 0x7FE3) {
        AT_VP_FreeBuffs(list);
        UNLOCK();
        return -2;
    }
    if (list->unk8 == 0) {
        AT_VP_FreeBuffs(list);
        UNLOCK();
        return 0;
    }
    r = AT_UDP_Send(h, list, from, to, port, via);
    AT_VP_FreeBuffs(list);
    UNLOCK();
    return r;
}


s16 AT_UDP_Open(s16 n, AveAddr *addr, s32 port, s32 event, RecvCallback cb);
s16 AT_UDP_Bind(s16 n, AveAddr *addr, s32 port);
s16 AT_UDP_Create(void);


s16 udp_open(AveAddr* local, s32 a, AveAddr* remote, s32 b, s32 c, RecvCallback cb) {
    AveAddr none;
    s16 n;
    s16 r;

    AT_memset(&none, 0, 0x14);
    if (cb == 0) {
        return -2;
    }
    if (local == 0) {
        local = &none;
    }
    if (remote == 0) {
        remote = &none;
    }
    LOCK();
    n = AT_UDP_Create();
    if ((s16)n < 0) {
        UNLOCK();
        return n;
    }
    r = AT_UDP_Bind(n, local, a);
    if (r < 0) {
        AT_UDP_Close(n);
        UNLOCK();
        return r;
    }
    r = AT_UDP_Open(n, remote, b, c, cb);
    if (r < 0) {
        AT_UDP_Close(n);
        UNLOCK();
        return r;
    }
    n |= 0x400;
    UNLOCK();
    return n;
}




s16 AT_API_UdpRecv(IoList* list, AveAddr* from, AveAddr* to, u16 port, RecvCallback cb, s16 n) {
    UdpRecvInfo info;

    info.mHandle = n | 0x400;
    info.mLen = list->unk8 - list->mVecs[0].mLen;
    info.m4 = 0;
    AT_memcpy(&info.mFrom, from, 0x14);
    AT_memcpy(&info.mTo, to, 0x14);
    info.mPort = port;
    if (cb != 0) {
        AT_API_rcv_call(cb, (RecvInfo*)&info, list);
    }
    return 0;
}



/* Asks the callback for a buffer (query 0), copies the data in and hands
 * it over (query 1). */
void AT_API_rcv_call(RecvCallback cb, RecvInfo* info, IoList* list) {
    IoVec* v;
    s16 len;
    BufCursor c;
    s16 n;

    len = info->mLen;
    if (cb(0, info) != 0) {
        return;
    }
    if (info->mLen >= len) {
        info->mLen = len;
    }
    len = info->mLen;
    if (len == 0 || info->m4 == 0) {
        return;
    }
    AT_VP_SetVptrExternal(&c, info->m4);
    for (v = &list->mVecs[0]; len > 0; v++) {
        if (len > v[1].mLen) {
            n = v[1].mLen;
        } else {
            n = len;
        }
        AT_VP_Vmemcpy(&c, &v[1].mCur, n);
        AT_VP_IncVptr(&c, n);
        len -= n;
    }
    cb(1, info);
}


s32 AT_TCP_Cancel(s32 n, s32 a);
s16 AT_TCP_CheckHandle(s32 n);


s32 tcp_cancel(s32 h, s32 a) {
    s32 r;

    if (h & 0xC00) {
        return -4;
    }
    h &= ~0xC00;
    LOCK();
    if (AT_TCP_CheckHandle(h) < 0) {
        UNLOCK();
        return -4;
    }
    r = AT_TCP_Cancel(h, a);
    UNLOCK();
    return r;
}


typedef void (*TcbCallback)(s32 a, s32 b, s32 c, s32 d);


s32 AT_API_SendfNotify(s16 n, TcbCallback cb, s16 result, s32* arg) {
    Tcb* t = gTcbTable;
    t += n;

    if (cb != 0 && !(t->mCloseWait.mFlags & 8)) {
        ((void (*)(s16, s32, s32)) cb)(result, n, *arg);
    } else if (!(t->mSendWait.mFlags & 4)) {
        t->mCloseWait.mResult = result;
        t->mSendWait.mFlags |= 4;
        t->m1FC = 0;
    }
    t->mCloseWait.mCount--;
    return 0;
}


s16 AT_TCP_GetStatus(s32 n);
s16 AT_TCP_Read(s32 n, BufCursor* c, s16 len, u32 cb);


s16 tcp_receive(s32 h, u32 cb, s32 len, s32 buf) {
    BufCursor c;
    s16 r;
    Tcb* t;

    if (h & 0xC00) {
        return -4;
    }
    h &= ~0xC00;
    LOCK();
    if (AT_TCP_CheckHandle(h) < 0) {
        UNLOCK();
        return -4;
    }
    if (AT_TCP_GetStatus(h) == 1) {
        UNLOCK();
        return -9;
    }
    t = gTcbTable;
    t += (s16)h;
    if (t->mRecvWait.mFlags & 3) {
        UNLOCK();
        return -9;
    }
    AT_VP_SetVptrExternal(&c, buf);
    AT_memset(&t->mRecvWait, 0, 8);
    t->mRecvWait.mFlags |= 1;
    if (t->mRecvTimeout != 0) {
        t->mRecvTicks = t->mRecvTimeout / 100;
        if (t->mRecvTicks == 0) {
            t->mRecvTicks = 1;
        }
    }
    if (t->mFlags & 0x40) {
        t->mRecvWait.mFlags |= 8;
        r = AT_TCP_Read(h, &c, len, cb);
        t->mRecvWait.mFlags &= ~8;
    } else {
        r = AT_TCP_Read(h, &c, len, cb);
    }
    if (r < 0) {
        t->mRecvWait.mFlags &= ~1;
        UNLOCK();
        return r;
    }
    if (cb != 0 && (!(t->mFlags & 0x40) || !(t->mRecvWait.mFlags & 4))) {
        UNLOCK();
        return -1;
    }
    if (t->mRecvWait.mFlags & 4) {
        r = t->mRecvWait.mResult;
        UNLOCK();
        return r;
    }
    AT_GetTaskId(&t->mRecvWait.mQueue);
    t->mRecvWait.mFlags |= 2;
    UNLOCK();
    AT_SleepTask();
    LOCK();
    t->mRecvWait.mFlags &= ~2;
    r = t->mRecvWait.mResult;
    t->mRecvWait.mFlags &= ~1;
    UNLOCK();
    return r;
}


typedef void (*TcbDone)(s32 result, s32 n);


s32 AT_API_RecvNotify(s16 n, TcbDone cb, s16 result) {
    Tcb* t = gTcbTable;
    u8 f;

    t += n;

    if (cb != 0 && !(t->mRecvWait.mFlags & 8)) {
        ((void (*)(s16, s32))cb)(result, n);
        t->mRecvWait.mResult = result;
        t->mRecvWait.mFlags &= ~1;
        t->mRecvWait.mFlags |= 4;
        t->mUserArg = 0;
    } else {
        f = t->mRecvWait.mFlags;
        if ((f & 1) && !(f & 4)) {
            if (f & 2) {
                AT_WakeUpTask(t->mRecvWait.mQueue);
            }
            t->mRecvWait.mResult = result;
            t->mRecvWait.mFlags &= ~1;
            t->mRecvWait.mFlags |= 4;
            t->mUserArg = 0;
        }
    }
    return 0;
}


s16 AT_TCP_Write(s32 n, IoList* list, u32 cb, s32 a);


s16 tcp_send(s32 h, u32 cb, s8 count, UserPiece* pieces) {
    s16 r;
    Tcb* t;
    IoList* list;
    UserPiece* p;
    s16 i;
    s16 j;

    if (count > 3) {
        return -2;
    }
    if (h & 0xC00) {
        return -4;
    }
    h &= ~0xC00;
    LOCK();
    if (AT_TCP_CheckHandle(h) < 0) {
        UNLOCK();
        return -4;
    }
    r = AT_TCP_GetStatus(h);
    if (r == -1 || r == 1) {
        UNLOCK();
        return -9;
    }
    t = gTcbTable;
    t += (s16)h;
    if ((t->mSendWait.mFlags & 3) || t->mCloseWait.mCount != 0) {
        UNLOCK();
        return -9;
    }
    list = AT_VP_AllocBuffs();
    if (list == 0) {
        UNLOCK();
        return -0x101;
    }
    i = count;
    list->mCount = (u16)i;
    list->unk8 = 0;
    p = pieces + (u16)i;
    for (j = 0; (u16)i != 0; j++) {
        p--;
        i--;
        if (p->mLen < 0) {
            AT_VP_FreeBuffs(list);
            UNLOCK();
            return -2;
        }
        AT_VP_SetVptrExternal(&list->mVecs[j].mCur, p->mAddr);
        list->mVecs[j].mLen = p->mLen;
        list->unk8 += list->mVecs[j].mLen;
    }
    if (list->unk8 == 0) {
        AT_VP_FreeBuffs(list);
        UNLOCK();
        return -2;
    }
    AT_memset(&t->mSendWait, 0, 8);
    t->mSendWait.mFlags |= 1;
    if (t->mSendTimeout != 0) {
        t->mSendTicks = t->mSendTimeout / 100;
        if (t->mSendTicks == 0) {
            t->mSendTicks = 1;
        }
    }
    if (t->mFlags & 0x40) {
        t->mSendWait.mFlags |= 8;
        r = AT_TCP_Write(h, list, cb, 0);
        t->mSendWait.mFlags &= ~8;
    } else {
        r = AT_TCP_Write(h, list, cb, 0);
    }
    AT_VP_FreeBuffs(list);
    if (r < 0) {
        t->mSendWait.mFlags &= ~1;
        UNLOCK();
        return r;
    }
    if (cb != 0 && (!(t->mFlags & 0x40) || !(t->mSendWait.mFlags & 4))) {
        UNLOCK();
        return -1;
    }
    if (t->mSendWait.mFlags & 4) {
        r = t->mSendWait.mResult;
        UNLOCK();
        return r;
    }
    AT_GetTaskId(&t->mSendWait.mQueue);
    t->mSendWait.mFlags |= 2;
    UNLOCK();
    AT_SleepTask();
    LOCK();
    t->mSendWait.mFlags &= ~2;
    r = t->mSendWait.mResult;
    t->mSendWait.mFlags &= ~1;
    UNLOCK();
    return r;
}



s32 AT_API_SendNotify(s16 n, TcbDone cb, s16 result) {
    Tcb* t = gTcbTable;
    u8 f;

    t += n;
    if (cb != 0 && !(t->mSendWait.mFlags & 8)) {
        ((void (*)(s16, s32))cb)(result, n);
        t->mSendWait.mResult = result;
        t->mSendWait.mFlags &= ~1;
        t->mSendWait.mFlags |= 4;
        t->m1FC = 0;
    } else {
        f = t->mSendWait.mFlags;
        if ((f & 1) && !(f & 4)) {
            if (f & 2) {
                AT_WakeUpTask(t->mSendWait.mQueue);
            }
            t->mSendWait.mResult = result;
            t->mSendWait.mFlags &= ~1;
            t->mSendWait.mFlags |= 4;
            t->m1FC = 0;
        }
    }
    return 0;
}


s32 AT_TCP_SetOpt(s32 n, s32 a, u32 b);


s32 tcp_set_opt(s32 h, s32 a, u32 b) {
    s32 r;

    if (h & 0xC00) {
        return -2;
    }
    h &= ~0xC00;
    if (b == 0) {
        return -2;
    }
    LOCK();
    r = AT_TCP_SetOpt(h, a, b);
    UNLOCK();
    return r;
}


s32 AT_TCP_GetOpt(s32 n, s32 a, u32 b);


s32 tcp_get_opt(s32 h, s32 a, u32 b) {
    s32 r;

    if (h & 0xC00) {
        return -2;
    }
    h &= ~0xC00;
    if (b == 0) {
        return -2;
    }
    LOCK();
    r = AT_TCP_GetOpt(h, a, b);
    UNLOCK();
    return r;
}


s32 AT_TCP_Stat(s32 n, s32 a, s32 b, s32 c, s32 d);


s32 tcp_stat(s32 h, s32 a, s32 b, s32 c, s32 d) {
    s32 r;

    if (h & 0xC00) {
        return -4;
    }
    h &= ~0xC00;
    LOCK();
    if (AT_TCP_CheckHandle(h) < 0) {
        UNLOCK();
        return -4;
    }
    r = AT_TCP_Stat(h, a, b, c, d);
    UNLOCK();
    return r;
}


s32 AT_TCP_ApiGetaddr(s32 n, s32 a, s32 b, s32 c, s32 d);


s32 tcp_get_addr(s32 h, s32 a, s32 b, s32 c, s32 d) {
    s32 r;

    if (h & 0xC00) {
        return -4;
    }
    h &= ~0xC00;
    LOCK();
    if (AT_TCP_CheckHandle(h) < 0) {
        UNLOCK();
        return -4;
    }
    r = AT_TCP_ApiGetaddr(h, a, c, b, d);
    UNLOCK();
    return r;
}


s32 AT_TCP_Delete(s32 n);


s32 tcp_delete(s32 h) {
    s32 r;
    s32 n;

    if (h & 0xC00) {
        return -4;
    }
    n = h & ~0xC00;
    LOCK();
    r = AT_TCP_Delete(n);
    UNLOCK();
    return r;
}


s16 AT_TCP_Close(s32 n);


s16 tcp_close(s32 h) {
    s16 r;
    Tcb* t;
    s32 n;
    s16 state;

    if (h & 0xC00) {
        return -4;
    }
    n = h & ~0xC00;
    LOCK();
    if (AT_TCP_CheckHandle(n) < 0) {
        UNLOCK();
        return -4;
    }
    if (AT_TCP_GetStatus(n) == -1) {
        UNLOCK();
        return -9;
    }
    t = TCB((s16)n);
    if ((t->mRecvWait.mFlags & 3) || (t->mSendWait.mFlags & 3) || (t->mAcceptWait.mFlags & 3) ||
        t->mCloseWait.mCount != 0) {
        UNLOCK();
        return -9;
    }
    state = AT_TCP_GetStatus(n);
    r = AT_TCP_Close(n);
    if (r == 0) {
        r = state;
    }
    UNLOCK();
    return r;
}


void AT_TCP_AcceptNow(s16 n);
s16 AT_TCP_Accept(s32 n, u32 cb, s32 a);


s16 tcp_accept(s32 h, u32 cb, s32 a) {
    s16 r;
    Tcb* t;

    if (h & 0xC00) {
        return -4;
    }
    h &= ~0xC00;
    LOCK();
    if (AT_TCP_CheckHandle(h) < 0) {
        UNLOCK();
        return -4;
    }
    if (AT_TCP_GetStatus(h) != 1) {
        UNLOCK();
        return -9;
    }
    t = gTcbTable;
    t += (s16)h;
    if (t->mAcceptWait.mFlags & 3) {
        UNLOCK();
        return -9;
    }
    AT_memset(&t->mAcceptWait, 0, 8);
    t->mAcceptWait.mFlags |= 1;
    if (t->mAcceptTimeout != 0) {
        t->mAcceptTicks = t->mAcceptTimeout / 100;
        if (t->mAcceptTicks == 0) {
            t->mAcceptTicks = 1;
        }
    }
    if (t->mFlags & 0x40) {
        t->mAcceptWait.mFlags |= 8;
        r = AT_TCP_Accept(h, cb, a);
        t->mAcceptWait.mFlags &= ~8;
    } else {
        r = AT_TCP_Accept(h, cb, a);
    }
    if (r < 0) {
        UNLOCK();
        return r;
    }
    if (cb != 0 && (!(t->mFlags & 0x40) || !(t->mAcceptWait.mFlags & 4))) {
        UNLOCK();
        return -1;
    }
    if (t->mAcceptWait.mFlags & 4) {
        r = t->mAcceptWait.mResult;
        if (r >= 0) {
            AT_TCP_AcceptNow(r);
        }
        t->m2C8 = 0;
        UNLOCK();
        return r;
    }
    AT_GetTaskId(&t->mAcceptWait.mQueue);
    t->mAcceptWait.mFlags |= 2;
    UNLOCK();
    AT_SleepTask();
    LOCK();
    t->mAcceptWait.mFlags &= ~2;
    r = t->mAcceptWait.mResult;
    if (r >= 0) {
        AT_TCP_AcceptNow(r);
        t->m2C8 = 0;
    }
    UNLOCK();
    return r;
}



s32 AT_API_AcceptNotify(s16 n, TcbCallback cb, s16 result, s32 a, s32 unused, s32 b) {
    Tcb* t = gTcbTable;
    s32 m = n;
    s32 r;

    t += m;

    if (cb != 0 && !(t->mAcceptWait.mFlags & 8)) {
        if (result >= 0) {
            r = result;
            AT_TCP_AcceptNow(result);
        } else {
            r = result;
        }
        cb(r, m, a, b);
        t->m2C8 = 0;
    } else {
        t->mAcceptWait.mResult = result;
        if (t->mAcceptWait.mFlags & 2) {
            AT_WakeUpTask(t->mAcceptWait.mQueue);
        }
    }
    t->mAcceptWait.mFlags &= ~1;
    t->mAcceptWait.mFlags |= 4;
    return 0;
}


/* A connection's TCP options (3 bytes) and timeouts (0xC bytes). */
typedef struct TcpOpts {
    u8 b[3];
} TcpOpts;

typedef struct TcpTimeouts {
    u32 mRecv;
    u32 mSend;
    u32 mAccept;
} TcpTimeouts;

void AT_TCP_SetTcpOpt(s32 n, void* opts, void* timeouts);
s32 AT_TCP_Listen(s32 n, AveAddr* addr, s32 a, s32 b);


s32 tcp_listen(s32 h, AveAddr* addr, s32 a, s32 b, TcpOpts* opts, TcpTimeouts* timeouts) {
    AveAddr none;
    TcpOpts noOpts;
    TcpTimeouts noTimeouts;
    s32 r;

    if (h & 0xC00) {
        return -4;
    }
    h &= ~0xC00;
    if (addr == 0) {
        AT_memset(&none, 0, 0x14);
        addr = &none;
    }
    if (opts == 0) {
        AT_memset(&noOpts, 0, 3);
        opts = &noOpts;
    }
    if (timeouts == 0) {
        AT_memset(&noTimeouts, 0, 0xC);
        timeouts = &noTimeouts;
    }
    LOCK();
    if (AT_TCP_CheckHandle(h) < 0) {
        UNLOCK();
        return -4;
    }
    if (AT_TCP_GetStatus(h) != 0) {
        UNLOCK();
        return -9;
    }
    AT_TCP_SetTcpOpt(h, opts, timeouts);
    r = AT_TCP_Listen(h, addr, a, b);
    UNLOCK();
    return r;
}


s32 AT_TCP_Connect(s32 n, AveAddr* addr, s32 a);


s32 tcp_connect(s32 h, AveAddr* addr, s32 a, AveAddr* opts) {
    u32 none[4]; /* all zero: a family word, then 12 bytes */
    s32 r;
    void* o;
    void* tm;

    if (h & 0xC00) {
        return -4;
    }
    h &= ~0xC00;
    if (addr != 0) {
        if (addr->mFamily == 0) {
            return -2;
        }
    } else {
        return -2;
    }
    AT_memset(none, 0, 0x10);
    if (opts != 0 && opts->mFamily != 0) {
        if (opts->mFamily != addr->mFamily) {
            return -2;
        }
    } else {
        opts = (AveAddr*)none;
    }
    switch (addr->mFamily) {
    case 4:
        o = opts->mAddr;
        tm = none + 1;
        break;
    case 6:
        o = none + 1;
        tm = opts->mAddr;
        break;
    case 5:
    default:
        return -2;
    }
    LOCK();
    if (AT_TCP_CheckHandle(h) < 0) {
        UNLOCK();
        return -4;
    }
    if (AT_TCP_GetStatus(h) != 0) {
        UNLOCK();
        return -9;
    }
    AT_TCP_SetTcpOpt(h, o, tm);
    r = AT_TCP_Connect(h, addr, a);
    UNLOCK();
    return r;
}


s32 AT_TCP_Bind(s32 n, AveAddr* addr, s32 a);


s32 tcp_bind(s32 h, AveAddr* addr, s32 a) {
    AveAddr none;
    s32 r;

    if (h & 0xC00) {
        return -4;
    }
    h &= ~0xC00;
    if (addr == 0) {
        AT_memset(&none, 0, 0x14);
        addr = &none;
    }
    LOCK();
    if (AT_TCP_CheckHandle(h) < 0) {
        UNLOCK();
        return -4;
    }
    if (AT_TCP_GetStatus(h) != 0) {
        UNLOCK();
        return -9;
    }
    r = AT_TCP_Bind(h, addr, a);
    UNLOCK();
    return r;
}


s32 AT_TCP_Socket(void);


s32 tcp_create(void) {
    s32 r;

    LOCK();
    r = AT_TCP_Socket();
    UNLOCK();
    return r;
}


typedef void (*SockEvent)(s32 h, s16 event);


/* A socket event: hands it to the callback with the handle's kind; a TCP
 * connection being reset (4, 10, 11) first fails its waiting send and
 * receive with -5. */
void AT_API_ASRCall(s32 n, SockEvent cb, s16 kind, s16 event) {
    Tcb* t;

    switch (kind) {
    case 1:
        n |= 0x800;
        break;
    case 6:
        n |= 0xC00;
        break;
    case 2:
        n |= 0x400;
        break;
    case 3:
        if (AT_TCP_CheckHandle(n) < 0) {
            return;
        }
        t = gTcbTable;
        t += (s16)n;
        if ((u16)(event - 10) <= 1 || event == 4) {
            if (t->mSendWait.mFlags & 2) {
                t->mSendWait.mResult = -5;
                t->mSendWait.mFlags &= ~1;
                AT_WakeUpTask(t->mSendWait.mQueue);
            }
            if (t->mRecvWait.mFlags & 2) {
                t->mRecvWait.mResult = -5;
                t->mRecvWait.mFlags &= ~1;
                AT_WakeUpTask(t->mRecvWait.mQueue);
            }
        }
        break;
    default:
        return;
    }
    if (cb != 0) {
        cb(n, event);
    }
}


s16 AT_IP4_InfoList(s16 n, BufCursor* c, s32 a, s32 b);
s16 AT_IP6_InfoList(s16 n, BufCursor* c, s32 a, s32 b);


s16 if_get(s16 n, s32 buf, s32 size, s32 b) {
    BufCursor c;
    s16 r4;
    s16 r6;
    s16 count;

    if (n < 0) {
        return -2;
    }
    count = 0;
    LOCK();
    AT_VP_SetVptrExternal(&c, buf);
    r4 = AT_IP4_InfoList(n, &c, size, b);
    if (r4 > 0) {
        count = r4;
        size -= r4 * 0x1C;
    }
    r6 = AT_IP6_InfoList(n, &c, size, b);
    if (r6 > 0) {
        count += r6;
    }
    UNLOCK();
    if (count == 0) {
        if (r4 < r6) {
            return r4;
        }
        return r6;
    }
    return count;
}


s16 AT_IP4_IfDown(s16 n);
s16 AT_IP6_IfDown(s16 n);


s16 if_down(s16 n, s32 family) {
    s16 r;
    s16 e;
    int level;

    if (n < 0) {
        return -2;
    }
    LOCK();
    level = OSDisableInterrupts();
    switch (family) {
    case 0:
        r = 0;
        e = AT_IP4_IfDown(n);
        if (e < 0) {
            r = e;
        }
        e = AT_IP6_IfDown(n);
        if (e < 0) {
            r = e;
        }
        break;
    case 4:
        r = AT_IP4_IfDown(n);
        break;
    case 6:
        r = AT_IP6_IfDown(n);
        break;
    default:
        r = -2;
        break;
    }
    OSRestoreInterrupts(level);
    UNLOCK();
    return r;
}


/* An interface's configuration. */
typedef struct IfConfig {
    /* 0x00 */ s32 mFamily;
    /* 0x04 */ s32 m4;
    /* 0x08 */ s32 m8;
    /* 0x0C */ s32 mC;
    /* 0x10 */ u8 unk10[4];
    /* 0x14 */ s16 mPrefix;
    /* 0x16 */ s16 m16;
    /* 0x18 */ s32 m18;
} IfConfig;

s32 AT_IP4_IfUp(s32 a, s32 b, s32 c, s16 n);
s32 AT_IP6_IfUp(void* addr, s16 prefix, s16 a, s16 n, s32 b);


s32 if_config(s16 n, IfConfig* cfg) {
    s32 r;
    int level;

    if (n < 0) {
        return -2;
    }
    LOCK();
    level = OSDisableInterrupts();
    switch (cfg->mFamily) {
    case 4:
        r = AT_IP4_IfUp(cfg->m4, cfg->m8, cfg->mC, n);
        break;
    case 6:
        if (cfg->mPrefix < 0 || cfg->mPrefix > 0x80) {
            r = -2;
        } else {
            r = AT_IP6_IfUp(&cfg->m4, cfg->mPrefix, cfg->m16, n, cfg->m18);
        }
        break;
    case 5:
    default:
        r = -2;
        break;
    }
    OSRestoreInterrupts(level);
    UNLOCK();
    return r;
}



s32 AT_API_IERCall(s32 a, s32 b, s32 c, s32 (*cb)(s32, s32, s32)) {
    s32 r;

    r = 0;
    if (cb != 0) {
        r = cb(a, b, c);
    }
    return r;
}
