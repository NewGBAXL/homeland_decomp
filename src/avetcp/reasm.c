/* AVE-TCP: the IP and TCP core (reasm; see docs/avetcp.md). IP
 * fragment reassembly (entries tagged "FPK", pieces "FRG"), the IP input
 * thread and its message handlers, the checksum, the timer tasks, then the
 * TCP connection machinery: input (AT_TCP_Recv), output and
 * retransmission (AT_TCP_Rawsend), the connection table and the per-call
 * entry points.
 * NONMATCHING: m2c draft, partly cleaned up. */
#include "avetcp/avetcp.h"

/* This file is still largely m2c output: fields are reached by offset. */
#define FIELD(expr, type_ptr, offset) (((type_ptr)(expr))[(offset) / sizeof(*(type_ptr)0)])
#define FIELD_B(expr, type_ptr, offset) (*(type_ptr)((s8*)(expr) + (offset)))

/* the draft passes raw addresses to the typed helpers */
#define AT_VP_Vmemcpy(a, b, c) AT_VP_Vmemcpy((BufCursor*)(a), (BufCursor*)(b), (c))
#define AT_VP_IncVptr(a, b) AT_VP_IncVptr((BufCursor*)(a), (b))
#define AT_memcpy(a, b, c) AT_memcpy((void*)(a), (const void*)(b), (c))

s32 AT_TCP_Unassign();
s32 AT_TCP_Assign();
s32 AT_REASM_Unassign();
s32 AT_REASM_Assign();
s32 AT_TerminateRTOS();
s32 AT_InitializeRTOS();
s32 AT_GetCurrentMiliSec();
s32 AT_GetCounter();
s32 AT_ReceiveMessage();
s32 AT_SendMessage();
s32 AT_DeleteMessageBox();
s16 AT_CreateMessageBox();
s32 AT_SignalSemaphore();
s32 AT_WaitSemaphore();
s32 AT_DeleteSemaphore();
s16 AT_CreateSemaphore();
s32 AT_GetTaskId();
s32 AT_WaitTaskWithMiliSec();
s32 AT_YieldExecution();
s32 AT_TerminateTask();
s32 AT_StartTask();
s32 AT_DeleteTask();
s16 AT_CreateTask();
s32 AT_memset();
s32 AT_VP_FreeMempool();
u32 AT_VP_GetVptrLocal();
s32 AT_VP_SetVptrExpool();
s32 AT_VP_SetVptrLocal();
s32 AT_VP_FreeBuffs();
u8 * AT_VP_AllocBuffs();
s32 AT_DL_FreeBuff();
s32 AT_ICMP4_SendError();
s32 AT_ICMP6_SendError();
s16 AT_IP_Send();
u16 AT_IP_Chksum(); /* the checksum */
s16 AT_IP_SetSrcFromDst();
s16 AT_IP_IsReachable();
s16 AT_IP_MatchMyIpaddr();
s16 AT_IP_IsBroadcast();
s16 AT_IP_IsAnyAddress();
s16 AT_IP_AddrCmp();
s16 AT_IP_GetMssFromDstSrc();
s32 AT_MP_Free();
s16 AT_MP_Alloc();
s32 AT_TCP_SetRecvReq();
s32 AT_TCP_FinNotify();
s32 AT_TCP_PutRecvWindow();
s32 AT_TCP_PutRecvWindowDisorder();
s32 AT_TCP_FreeSendWindow();
s32 AT_TCP_GetSendWindow();
s32 AT_TCP_PutSendWindow();
s32 AT_API_RecvNotify();
s32 AT_API_SendNotify();
s32 AT_API_AcceptNotify();
s32 AT_API_ASRCall();

s32 AT_REASM_Term(void);
s32 AT_REASM_Init(void);
s32 AT_REASM_FreeFragbuff(u8 *arg0);
u8 *AT_REASM_Reassemble(u8 *arg0, u16 arg1, u16 arg2, s8 arg3, u32 arg4, s32 arg5, u16 arg6, u8 arg7, s16 arg_sp8);
u8 *AT_REASM_InsFragment(u8 *arg0, u8 *arg1, u16 arg2, u16 arg3, u16 arg4, u8 arg5, s16 arg6);
void AT_REASM_Timer(void);
s32 AT_REASM_SendIcmpError(u8 *arg0);
/* IP reassembly: the list of datagrams being put together, and the
 * fragments each one holds (0x18 bytes). */
typedef struct ReasmFrag {
    u8 mTag[4];                /* 0x00: 'F' 'R' 'G' and its index */
    s16 mUsed;                 /* 0x04 */
    u8 unk6[2];
    u8 mBuf[8];                /* 0x08: the fragment's buffer (a BufCursor) */
    u16 mOffset;               /* 0x10: in 8-byte units */
    u16 mLen;                  /* 0x12 */
    struct ReasmFrag *mNext;   /* 0x14 */
} ReasmFrag;

typedef struct ReasmEntry {
    u8 mTag[4];                /* 0x00: 'F' 'P' 'K' and its index */
    s16 mUsed;                 /* 0x04 */
    u8 unk6[2];
    u8 mAddr[0x14];            /* 0x08: the sender (an AveAddr) */
    u32 mId;                   /* 0x1C */
    u16 m20;                   /* 0x20: the first fragment's header length */
    u8 mTtl;                   /* 0x22: the timer ticks left */
    u8 m23;                    /* 0x23: the last fragment has come */
    s16 m24;                   /* 0x24 */
    u8 unk26[2];
    struct ReasmEntry *mNext;  /* 0x28 */
    ReasmFrag *mFrags;         /* 0x2C: sorted by offset */
    ReasmFrag *m30;            /* 0x30: the last of them */
} ReasmEntry;

typedef struct ReasmState {
    s16 mCount;                /* 0x00 */
    s16 mFragCount;            /* 0x02 */
    s16 mMaxFrags;             /* 0x04: per datagram */
    u8 unk6[2];
    ReasmEntry *mEntries;      /* 0x08 */
    ReasmFrag *mFragPool;      /* 0x0C */
    ReasmEntry *mHead;         /* 0x10 */
    ReasmEntry *mTail;         /* 0x14 */
} ReasmState;

s32 AT_REASM_FreeFragpkt(s32 arg0, u32 arg1);
u8 *AT_REASM_GetFragpkt(u8 *addr, u32 id, s8 ttl);
s32 AT_REASM_CleanFragment(u8 *arg0);
s32 AT_REASM_CleanFragmentAll(void);
u16 AT_sum();
void AT_TASK_Term(void);
void AT_TASK_Init(void);
s32 AT_TASK_Stop(void);
s32 AT_TASK_Start(void);
void AT_TASK_ApplYieldExecution(void);
void AT_TcpIntervalTimerTaskFunc(void);
s32 AT_TASK_ResetTimer(void (*arg0)());
s32 AT_TASK_SetTimer(s32 arg0, s16 arg1, void (*arg2)());
void AT_TASK_SendMessage(s32 arg0, s16 arg1, s16 arg2, s16 arg3, s16 arg4);
void AT_TcpReceivePacketTaskFunc(void);
s32 AT_TASK_ResetReceiver(u16 arg0);
s32 AT_TASK_SetReceiver(u16 arg0, u32 arg1);
s32 AT_TCP_Term(void);
s32 AT_TCP_Init(void);
void AT_TCP_Fasttimer(void);
void AT_TCP_Drop(u8 *arg0, s16 arg1);
void AT_TCP_Timer(void);
s32 AT_TCP_TimerExpire(u8 *arg0, s16 arg1);
void AT_TCP_CancelAllTimer(u8 *arg0);
s16 AT_TCP_Rawsend(u8 *arg0);
s16 AT_TCP_SendDirect(u8 *arg0, u8 *arg1, u16 arg2, u16 arg3, s32 arg4, s32 arg5, s8 arg6);
u8 *AT_TCP_TcbDelete(u8 *arg0);
s16 AT_TCP_Mss(u8 *arg0);
u8 *AT_TCP_ComeSynListen(u8 *arg0, u16 *arg1, u8 *arg2, u8 *arg3);
/* A TCP header as copied out of a segment (0x14 bytes). */
typedef struct TcpHdr {
    /* 0x00 */ u16 mSrcPort;
    /* 0x02 */ u16 mDstPort;
    /* 0x04 */ u32 mSeq;
    /* 0x08 */ u32 mAck;
    /* 0x0C */ u8 mOffset;  /* the header length in words, << 4 */
    /* 0x0D */ u8 mFlags;   /* FIN 1, SYN 2, RST 4, PSH 8, ACK 0x10, URG 0x20 */
    /* 0x0E */ u16 mWindow;
    /* 0x10 */ u16 mSum;
    /* 0x12 */ u16 mUrgent;
} TcpHdr;

s32 AT_TCP_Recv(u8 *arg0, u8 *arg1, u8 *arg2);
s32 AT_TCP_ParseOpt(u8 *arg0, u8 *arg1, s16 arg2, u8 *arg3);
void AT_TCP_SackdInsert(u8 *arg0, s16 arg1, s32 arg2, s32 arg3);
s16 AT_TCP_SackdIsEmpty(u8 *arg0);
void AT_TCP_SackdClear(u8 *arg0);
void AT_TCP_SackdMarkRetran(u8 *arg0, s32 arg1, s32 arg2);
s32 AT_TCP_SackdGetNextRetran(Tcb *t, s32 *start, s32 *end);
s16 AT_TCP_SackdCheckSndMax(u8 *arg0, s32 arg1);
void AT_TCP_SackdUpdate(u8 *arg0, u8 *arg1, u8 *arg2, s16 arg3);
s16 AT_TCP_GetStatus(s16 arg0);
s32 AT_TCP_Cancel(s16 arg0, u16 arg1);
s32 AT_TCP_Read(s16 arg0, s32 arg1, s32 arg2, s32 arg3);
s16 AT_TCP_Write(s16 s, u8 *list, s32 cb, u8 push);
s32 AT_TCP_SetOpt(s16 arg0, s16 arg1, u32 *arg2);
s32 AT_TCP_GetOpt(s16 arg0, s16 arg1, s32 *arg2);
s32 AT_TCP_Stat(s16 arg0, s16 *arg1, s16 *arg2, s32 *arg3, s32 *arg4);
s32 AT_TCP_ApiGetaddr(s16 arg0, s32 arg1, s32 arg2, u16 *arg3, u16 *arg4);
s32 AT_TCP_Delete(s16 arg0);
s16 AT_TCP_CloseSub(s16 arg0);
s16 AT_TCP_Close(s16 arg0);
void AT_TCP_SetTcpOpt(s16 arg0, u8 *arg1, u8 *arg2);
s32 AT_TCP_Listen(s16 arg0, u8 *arg1, s16 arg2, s16 arg3);
s16 AT_TCP_Connect(s16 arg0, s32 arg1, s16 arg2);
s32 AT_TCP_AcceptNow(s16 arg0);
s32 AT_TCP_Accept(s16 arg0, s32 arg1, s32 arg2);
s32 AT_TCP_Bind(s16 arg0, u8 *arg1, u16 arg2);
s16 AT_TCP_Socket(void);
void AT_TCP_TcbInit(s16 arg0);
u16 AT_TCP_GenerateMyPort(void);
s32 AT_TCP_CheckHandle(s16 arg0);
s32 AT_TCP_RecvWindowFree(u8 *arg0);
s32 AT_TCP_SendWindowFree(u8 *arg0);
s16 AT_TCP_RecvWindowAlloc(u8 *arg0);
s16 AT_TCP_SendWindowAlloc(u8 *arg0);
s32 AT_TCP_RecvWindowSize(u8 *arg0);
u32 AT_TCP_RecvWindowCc(u8 *arg0);
s32 AT_TCP_SendWindowCc(u8 *arg0);
s32 AT_TCP_RecvWindowSpace(u8 *arg0);
s32 AT_TCP_SendWindowSpace(u8 *arg0);

extern u8 AT_ReasmParam[0x18]; /* defined at the end: MWCC addresses file-defined .bss above a function from the section base */

s32 AT_REASM_Term(void) {
    u8 *p = AT_ReasmParam;

    AT_TASK_ResetTimer(AT_REASM_Timer);
    AT_REASM_Unassign(p);
    ((s16 *) p)[0] = 0;
    ((s16 *) p)[1] = 0;
    return 0;
}



/* Sets up IP reassembly: clears and tags the datagram and fragment
 * pools and starts the reassembly timer. */
s32 AT_REASM_Init(void) {
    ReasmState *st = (ReasmState *)AT_ReasmParam;
    s16 i;
    ReasmEntry *e;
    ReasmFrag *f;

    AT_REASM_Assign(AT_ReasmParam);
    st->mTail = NULL;
    st->mHead = NULL;
    for (i = 0, e = st->mEntries; i < st->mCount; i++, e++) {
        AT_memset(e, 0, 0x34);
        e->mTag[0] = 'F';
        e->mTag[1] = 'P';
        e->mTag[2] = 'K';
        e->mTag[3] = (s8)i;
        e->mUsed = 0;
    }
    for (i = 0, f = st->mFragPool; i < st->mFragCount; i++, f++) {
        AT_memset(f, 0, 0x18);
        f->mTag[0] = 'F';
        f->mTag[1] = 'R';
        f->mTag[2] = 'G';
        f->mTag[3] = (s8)i;
        f->mUsed = 0;
    }
    AT_TASK_SetTimer(0x3E8, 1, AT_REASM_Timer);
    return 0;
}



s32 AT_REASM_FreeFragbuff(u8 *arg0) {
    u32 i;

    for (i = 0; i < *(u32 *)(arg0 + 4); i++) {
        AT_VP_FreeMempool(arg0 + i * 0xC + 0x10);
    }
    return 0;
}



u8 *AT_REASM_Reassemble(u8 *arg0, u16 arg1, u16 arg2, s8 arg3, u32 arg4, s32 arg5, u16 arg6, u8 arg7, s16 arg_sp8) {
    u8 *tbl;
    s16 i;
    u8 *r;
    u8 *e;

    tbl = AT_ReasmParam;
    for (i = 0, e = *(u8 **)(tbl + 0x10); e != NULL && i < *(s16 *)tbl; e = *(u8 **)(e + 0x28), i++) {
        if ((s16)AT_IP_AddrCmp(e + 8, arg5) == 0 && *(u32 *)(e + 0x1C) == arg4) {
            r = AT_REASM_InsFragment(e, arg0, arg1, arg6, arg2, arg7, arg_sp8);
            if (r == NULL) {
                return NULL;
            }
            AT_REASM_FreeFragpkt(arg5, arg4);
            return r;
        }
    }
    e = (u8 *)AT_REASM_GetFragpkt((u8 *)arg5, arg4, arg3);
    if (e == NULL) {
        return NULL;
    }
    r = AT_REASM_InsFragment(e, arg0, arg1, arg6, arg2, arg7, arg_sp8);
    if (r == NULL) {
        return NULL;
    }
    AT_REASM_FreeFragpkt(arg5, arg4);
    return r;
}



/* Takes a free fragment record from the pool. */
static inline ReasmFrag *ReasmAllocFrag(ReasmState *st) {
    ReasmFrag *f = st->mFragPool;
    s16 i;

    for (i = 0; i < st->mFragCount; f++, i++) {
        if (f->mUsed == 0) {
            f->mUsed = 1;
            f->mOffset = 0;
            f->mLen = 0;
            f->mNext = NULL;
            return f;
        }
    }
    return NULL;
}

/* Whether e's fragments run from offset 0 without a gap: 0 if so, else -1. */
static inline s16 ReasmIsComplete(ReasmState *st, ReasmEntry *e) {
    u16 next = 0;
    ReasmFrag *f = e->mFrags;
    s16 n = st->mFragCount;
    s16 k = 0;

    while (f != NULL && n > 0) {
        if (f->mOffset != next) {
            return -1;
        }
        if (++k > st->mMaxFrags) {
            return -1;
        }
        n--;
        next += f->mLen / 8;
        f = f->mNext;
    }
    return 0;
}

/* Adds a fragment (offset off in 8-byte units, len bytes after the hlen-byte
 * header at data) to datagram e. Once every fragment is in, returns the
 * datagram as a list of buffer pieces (the header, then each fragment) and
 * frees the fragment records; until then NULL.
 * NONMATCHING (94%): register allocation. The original keeps
 * AT_ReasmParam's address and the pool and count fields' addresses in
 * r28-r30 for the whole function; a local state pointer, the global in
 * the helpers, or a mix of the two each give a different allocation. */
u8 *AT_REASM_InsFragment(u8 *arg0, u8 *data, u16 hlen, u16 off, u16 len, u8 more, s16 arg6) {
    ReasmEntry *e = (ReasmEntry *)arg0;
    ReasmState *st = (ReasmState *)AT_ReasmParam;
    BufCursor cur;
    ReasmFrag *f;
    ReasmFrag *p;
    ReasmFrag *q;
    u16 o;
    s16 n;
    s16 size;
    IoList *io;
    IoVec *v;
    s16 i;
    s16 j;

    if (off == 0) {
        e->m20 = hlen;
        e->m24 = arg6;
    } else {
        data += hlen;
    }
    f = ReasmAllocFrag((ReasmState *)AT_ReasmParam);
    if (f == NULL) {
        AT_REASM_CleanFragment((u8 *)e);
        f = ReasmAllocFrag((ReasmState *)AT_ReasmParam);
        if (f == NULL) {
            return NULL;
        }
    }
    f->mOffset = off;
    f->mLen = len;
    AT_VP_SetVptrLocal(&cur, data);
    if (off == 0) {
        size = len + hlen;
        if (AT_MP_Alloc(f->mBuf, size, 2) < 0) {
            AT_REASM_CleanFragment((u8 *)e);
            if (AT_MP_Alloc(f->mBuf, size, 2) < 0) {
                f->mUsed = 0;
                f->mNext = NULL;
                return NULL;
            }
        }
        AT_VP_Vmemcpy(f->mBuf, &cur, size);
    } else {
        if (AT_MP_Alloc(f->mBuf, len, 2) < 0) {
            AT_REASM_CleanFragment((u8 *)e);
            if (AT_MP_Alloc(f->mBuf, len, 2) < 0) {
                f->mUsed = 0;
                f->mNext = NULL;
                return NULL;
            }
        }
        AT_VP_Vmemcpy(f->mBuf, &cur, (s16)len);
    }
    f->mNext = NULL;

    /* into the list, in offset order */
    p = e->mFrags;
    if (p == NULL) {
        e->m30 = f;
        e->mFrags = f;
    } else if ((o = f->mOffset) > e->m30->mOffset) {
        e->m30->mNext = f;
        e->m30 = f;
    } else if (o < p->mOffset) {
        f->mNext = p;
        e->mFrags = f;
    } else {
        n = st->mFragCount;
        q = p->mNext;
        if (q == NULL) {
            AT_VP_FreeMempool(f->mBuf);
            f->mUsed = 0;
            f->mNext = NULL;
            return NULL;
        }
        for (; q != NULL && n > 0; p = p->mNext, n--, q = q->mNext) {
            if (o > p->mOffset && o < q->mOffset) {
                f->mNext = q;
                p->mNext = f;
                break;
            }
            if (o == p->mOffset) {
                /* a duplicate: drop it */
                AT_VP_FreeMempool(f->mBuf);
                f->mUsed = 0;
                f->mNext = NULL;
                break;
            }
        }
    }

    if (e->m23 == 0) {
        if (more != 0) {
            return NULL;
        }
        e->m23 = 1;
    }
    if (ReasmIsComplete(st, e) < 0) {
        return NULL;
    }

    io = (IoList *)AT_VP_AllocBuffs();
    if (io == NULL) {
        AT_REASM_CleanFragmentAll();
        return NULL;
    }
    io->mCount = 0;
    v = &io->mVecs[1];
    j = 0;
    io->unk8 = 0;
    i = 0;
    for (f = e->mFrags, n = st->mFragCount; f != NULL && n > 0; n--, i++) {
        if (i == 0) {
            /* the first fragment gives the header and its own data */
            AT_memcpy(&io->mVecs[0].mCur, f->mBuf, 8);
            io->mCount = 1;
            i++;
            io->unk8 = e->m20;
            io->mVecs[0].mLen = e->m20;
            AT_memcpy(&v->mCur, f->mBuf, 8);
            j = 2;
            io->mCount++;
            io->unk8 += f->mLen;
            v->mLen = f->mLen;
            AT_VP_IncVptr(&v->mCur, e->m20);
        } else {
            AT_memcpy(&io->mVecs[j].mCur, f->mBuf, 8);
            io->mCount++;
            j++;
            io->unk8 += f->mLen;
            io->mVecs[i].mLen = f->mLen;
        }
        p = f;
        f = f->mNext;
        p->mUsed = 0;
        p->mNext = NULL;
    }
    return (u8 *)io;
}



/* The reassembly timer: drops the datagrams whose time has run out. */
void AT_REASM_Timer(void) {
    ReasmState *st = (ReasmState *)AT_ReasmParam;
    ReasmEntry *e;
    ReasmEntry *prev;
    s16 i;
    ReasmEntry *dead;
    s16 k;
    ReasmFrag *f;
    ReasmFrag *fd;
    ReasmEntry **head = &st->mHead;
    ReasmEntry **tail = &st->mTail;

    prev = NULL;
    for (i = 0, e = *head; e != NULL && i < st->mCount; i++) {
        if (e->mTtl != 0) {
            e->mTtl--;
        }
        if (e->mTtl != 0) {
            prev = e;
            e = e->mNext;
        } else {
            AT_REASM_SendIcmpError((u8 *)e);
            for (k = 0, f = e->mFrags; f != NULL && k < st->mFragCount; k++) {
                fd = f;
                f = f->mNext;
                AT_VP_FreeMempool(fd->mBuf);
                fd->mUsed = 0;
                fd->mNext = NULL;
            }
            if (prev != NULL) {
                prev->mNext = e->mNext;
            } else {
                *head = e->mNext;
            }
            if (*tail == e) {
                *tail = prev;
            }
            dead = e;
            e = e->mNext;
            dead->mUsed = 0;
            dead->mNext = NULL;
            dead->m24 = 0;
        }
    }
}


/* An ICMP error's type, code and unused word. */
typedef struct IcmpHead {
    u8 mType;
    u8 mCode;
    s32 mRest;
} IcmpHead;

/* The fields of a failed send that the ICMP error is built from. */
typedef struct ErrSend {
    /* 0x00 */ u8 unk0[8];
    /* 0x08 */ s32 mKind;
    /* 0x0C */ u8 unkC[0x14];
    /* 0x20 */ u16 mHeadLen;
    /* 0x22 */ u8 unk22[2];
    /* 0x24 */ s16 mIf;
    /* 0x26 */ u8 unk26[6];
    /* 0x2C */ u8 *mPkt;
} ErrSend;


s32 AT_REASM_SendIcmpError(u8 *arg0) {
    ErrSend *e = (ErrSend *)arg0;
    IcmpHead head;
    IcmpHead unreach;
    u8 *buf;
    s32 len;

    if (e->mPkt == NULL) {
        return 0;
    }
    if (FIELD(e->mPkt, u16 *, 0x10) != 0) {
        return 0;
    }
    buf = (u8 *)AT_VP_GetVptrLocal(e->mPkt + 8);
    if (buf == NULL) {
        return -1;
    }
    len = e->mHeadLen + FIELD(e->mPkt, u16 *, 0x12);
    switch (e->mKind) {
    case 4:
        head.mType = 0xB;
        head.mCode = 1;
        head.mRest = 0;
        return AT_ICMP4_SendError(&head, buf, len, e->mIf);
    case 6:
        unreach.mType = 3;
        unreach.mCode = 1;
        unreach.mRest = 0;
        return AT_ICMP6_SendError(&unreach, buf, len, e->mIf);
    case 5:
    default:
        return -1;
    }
}



s32 AT_REASM_FreeFragpkt(s32 arg0, u32 arg1) {
    ReasmState *st;
    ReasmEntry **head;
    s16 i;
    ReasmEntry *e;
    ReasmEntry *prev;

    st = (ReasmState *) AT_ReasmParam;
    head = &st->mHead;
    if (st->mHead == 0) {
        return -1;
    }
    e = st->mHead;
    prev = 0;
    i = 0;
    while (e != 0 && i < st->mCount) {
        if (AT_IP_AddrCmp(e->mAddr, arg0) == 0 && e->mId == arg1) {
            if (prev != 0) {
                prev->mNext = e->mNext;
            } else {
                *head = e->mNext;
            }
            if (st->mTail == e) {
                st->mTail = prev;
            }
            e->mUsed = 0;
            e->mNext = 0;
            e->m24 = 0;
            return 0;
        }
        prev = e;
        e = e->mNext;
        i++;
    }
    return -1;
}


/* Takes a free datagram entry (cleared), or NULL. */
static inline ReasmEntry *ReasmAlloc(ReasmState *st) {
    ReasmEntry *e = st->mEntries;
    s16 i;

    for (i = 0; i < st->mCount; i++, e++) {
        if (e->mUsed == 0) {
            e->mUsed = 1;
            e->m20 = 0;
            e->mId = 0;
            AT_memset(e->mAddr, 0, 0x14);
            e->mTtl = 0;
            e->m23 = 0;
            e->mNext = NULL;
            e->m30 = 0;
            e->mFrags = NULL;
            return e;
        }
    }
    return NULL;
}


/* Starts reassembling a datagram from addr with id: a new entry (freeing
 * everything to make room if need be) at the end of the list. */
u8 *AT_REASM_GetFragpkt(u8 *addr, u32 id, s8 ttl) {
    ReasmState *st = (ReasmState *)AT_ReasmParam;
    ReasmEntry *e;

    e = ReasmAlloc(st);
    if (e == NULL) {
        AT_REASM_CleanFragmentAll();
        e = ReasmAlloc(st);
        if (e == NULL) {
            return NULL;
        }
    }
    if (st->mHead == NULL) {
        st->mTail = e;
        st->mHead = e;
    } else {
        st->mTail->mNext = e;
        st->mTail = e;
    }
    AT_memcpy(e->mAddr, addr, 0x14);
    e->mId = id;
    e->m23 = 0;
    e->mTtl = ttl;
    e->mNext = NULL;
    e->m30 = 0;
    e->mFrags = NULL;
    return (u8 *)e;
}



s32 AT_REASM_CleanFragment(u8 *self) {
    u8 *g = AT_ReasmParam;
    u8 *q;
    u8 *cur;
    u8 *c;
    s16 n;

    n = *(s16 *)g;
    c = *(u8 **)(g + 8);
    for (; n > 0; n--, c += 0x34) {
        if (*(s16 *)(c + 4) == 1 && c != self) {
            q = *(u8 **)(c + 0x2C);
            while (q != NULL) {
                cur = q;
                q = *(u8 **)(q + 0x14);
                AT_VP_FreeMempool(cur + 8);
                *(s16 *)(cur + 4) = 0;
                *(s32 *)(cur + 0x14) = 0;
            }
            *(s16 *)(c + 4) = 0;
            *(s32 *)(c + 0x28) = 0;
            *(s16 *)(c + 0x24) = 0;
        }
    }
    *(s32 *)(self + 0x28) = 0;
    *(u8 **)(g + 0x10) = self;
    *(u8 **)(g + 0x14) = self;
    return 0;
}



/* Frees every datagram and fragment being reassembled. */
s32 AT_REASM_CleanFragmentAll(void) {
    ReasmState *st = (ReasmState *)AT_ReasmParam;
    ReasmEntry *e;
    ReasmFrag *f;
    s16 i;

    for (i = st->mCount, e = st->mEntries; i > 0; i--, e++) {
        if (e->mUsed == 1) {
            e->mUsed = 0;
            e->mNext = NULL;
            e->m24 = 0;
        }
    }
    for (i = st->mFragCount, f = st->mFragPool; i > 0; i--, f++) {
        if (f->mUsed == 1) {
            AT_VP_FreeMempool(f->mBuf);
            f->mUsed = 0;
            f->mNext = NULL;
        }
    }
    st->mHead = NULL;
    st->mTail = NULL;
    return 0;
}

u8 AT_ReasmParam[0x18];
