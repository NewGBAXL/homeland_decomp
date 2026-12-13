/* AVE-TCP: the IP and TCP core (task; see docs/avetcp.md). IP
 * fragment reassembly (entries tagged "FPK", pieces "FRG"), the IP input
 * thread and its message handlers, the checksum, the timer tasks, then the
 * TCP connection machinery: input (AT_TCP_Recv), output and
 * retransmission (AT_TCP_Rawsend), the connection table and the per-call
 * entry points.
 * NONMATCHING: m2c draft, partly cleaned up. */
#include "avetcp/avetcp.h"
#include "task.h"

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
    u8 mBuf[0xC];              /* 0x08: the fragment's buffer */
    struct ReasmFrag *mNext;   /* 0x14 */
} ReasmFrag;

typedef struct ReasmEntry {
    u8 mTag[4];                /* 0x00: 'F' 'P' 'K' and its index */
    s16 mUsed;                 /* 0x04 */
    u8 unk6[2];
    u8 mAddr[0x14];            /* 0x08: the sender (an AveAddr) */
    u32 mId;                   /* 0x1C */
    s16 m20;                   /* 0x20 */
    u8 mTtl;                   /* 0x22: the timer ticks left */
    u8 m23;                    /* 0x23 */
    s16 m24;                   /* 0x24 */
    u8 unk26[2];
    struct ReasmEntry *mNext;  /* 0x28 */
    ReasmFrag *mFrags;         /* 0x2C */
    s32 m30;                   /* 0x30 */
} ReasmEntry;

typedef struct ReasmState {
    s16 mCount;                /* 0x00 */
    s16 mFragCount;            /* 0x02 */
    u8 unk4[4];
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
s32 AT_TCP_Write(s16 arg0, u8 *arg1, u8 arg3);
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
s32 AT_TCP_RecvWindowCc(u8 *arg0);
s32 AT_TCP_SendWindowCc(u8 *arg0);
s32 AT_TCP_RecvWindowSpace(u8 *arg0);
s32 AT_TCP_SendWindowSpace(u8 *arg0);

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

void* AT_TaskParam[0x42];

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

void AT_TASK_Term(void) {
    AT_memset(AT_TaskParam, 0, 0x108);
    AT_TerminateRTOS();
}



void AT_TASK_Init(void) {
    AT_memset(AT_TaskParam, 0, 0x108);
    FIELD(AT_TaskParam, s32 *, 0x10) = 0x14;
    AT_InitializeRTOS();
}



s32 AT_TASK_Stop(void) {
    AT_WaitSemaphore(FIELD(AT_TaskParam, s32 *, 0));
    AT_TerminateTask(FIELD(AT_TaskParam, s32 *, 0xC));
    AT_TerminateTask(FIELD(AT_TaskParam, s32 *, 8));
    AT_DeleteTask(FIELD(AT_TaskParam, s32 *, 0xC));
    AT_DeleteTask(FIELD(AT_TaskParam, s32 *, 8));
    AT_DeleteMessageBox(FIELD(AT_TaskParam, s32 *, 4));
    AT_SignalSemaphore(FIELD(AT_TaskParam, s32 *, 0));
    AT_DeleteSemaphore(FIELD(AT_TaskParam, s32 *, 0));
    return 0;
}



s32 AT_TASK_Start(void) {
    if (AT_CreateMessageBox(AT_TaskParam + 4) < 0) {
        return -0x100;
    }
    if (AT_CreateSemaphore(AT_TaskParam) < 0) {
        AT_DeleteMessageBox(FIELD(AT_TaskParam, s32 *, 4));
        return -0x100;
    }
    if (AT_CreateTask(AT_TcpReceivePacketTaskFunc, AT_TaskParam + 8) < 0) {
        AT_DeleteMessageBox(FIELD(AT_TaskParam, s32 *, 4));
        AT_DeleteSemaphore(FIELD(AT_TaskParam, s32 *, 0));
        return -0x100;
    }
    if (AT_CreateTask(AT_TcpIntervalTimerTaskFunc, AT_TaskParam + 0xC) < 0) {
        AT_DeleteTask(FIELD(AT_TaskParam, s32 *, 8));
        AT_DeleteMessageBox(FIELD(AT_TaskParam, s32 *, 4));
        AT_DeleteSemaphore(FIELD(AT_TaskParam, s32 *, 0));
        return -0x100;
    }
    AT_StartTask(FIELD(AT_TaskParam, s32 *, 8));
    AT_StartTask(FIELD(AT_TaskParam, s32 *, 0xC));
    return 0;
}



void AT_TASK_ApplYieldExecution(void) {
    u8 *p = (u8 *)AT_TaskParam;
    u32 self;

    AT_GetTaskId(&self);
    if (self != *(u32 *)(p + 8) && self != *(u32 *)(p + 0xC)) {
        AT_SignalSemaphore(*(s32 *)(p + 0));
        AT_YieldExecution();
        AT_WaitSemaphore(*(s32 *)(p + 0));
    }
}


/* A periodic timer of the stack's timer thread (0x14 bytes, from
   AT_TaskParam + 0x2C). */
typedef struct NetTimer {
    /* 0x00 */ s16 mUsed;
    /* 0x02 */ s16 mUnlock;    /* run the handler outside the stack lock */
    /* 0x04 */ s32 mPeriod;
    /* 0x08 */ u32 mLast;
    /* 0x0C */ u32 mNext;
    /* 0x10 */ void (*mFunc)(void);
} NetTimer;

typedef struct NetTimers {
    /* 0x00 */ s32 mLock;
    /* 0x04 */ u8 unk4[0xC];
    /* 0x10 */ s32 mTick;      /* ms between runs of the timer thread */
    /* 0x14 */ u8 unk14[0x18];
    /* 0x2C */ NetTimer mTimers[11];
} NetTimers;


/* The timer thread: every tick, run each timer that is due. */
void AT_TcpIntervalTimerTaskFunc(void) {
    u32 now;
    s16 i;
    s16 due;
    u32 next;
    NetTimers *g = (NetTimers *)AT_TaskParam;

    for (;;) {
        AT_WaitTaskWithMiliSec(g->mTick);
        for (i = 0; i < 0xB; i++) {
            if (g->mTimers[i].mUsed == 0 || g->mTimers[i].mFunc == 0) {
                continue;
            }
            AT_GetCurrentMiliSec(&now);
            due = 0;
            if (g->mTimers[i].mLast < g->mTimers[i].mNext) {
                if (g->mTimers[i].mNext <= now || now < g->mTimers[i].mLast) {
                    due = 1;
                }
            } else if (g->mTimers[i].mNext <= now && now < g->mTimers[i].mLast) {
                due = 1;
            }
            if (due == 0) {
                continue;
            }
            if (g->mTimers[i].mUnlock != 0) {
                AT_WaitSemaphore(g->mLock);
            }
            g->mTimers[i].mFunc();
            if (g->mTimers[i].mUnlock != 0) {
                AT_SignalSemaphore(g->mLock);
            }
            next = g->mTimers[i].mNext + g->mTimers[i].mPeriod;
            if ((s32)(next - now) <= 0) {
                next = now + g->mTimers[i].mPeriod;
            }
            g->mTimers[i].mLast = now;
            g->mTimers[i].mNext = next;
        }
    }
}



s32 AT_TASK_ResetTimer(void (*fn)()) {
    u8 *base = (u8 *)AT_TaskParam;
    u8 *p;
    s16 i;

    if (fn == 0) {
        return -0x100;
    }
    p = (u8 *)AT_TaskParam;
    for (i = 0; i < 0xB; i++) {
        if (*(s16 *)(p + 0x2C) != 0 && *(void (**)())(p + 0x3C) == fn) {
            u8 *e = base + i * 0x14;
            *(s16 *)(e + 0x2C) = 0;
            *(s32 *)(e + 0x3C) = 0;
            *(s16 *)(e + 0x2E) = 0;
            *(s32 *)(e + 0x30) = 0;
            *(s32 *)(e + 0x34) = 0;
            *(s32 *)(e + 0x38) = 0;
            return 0;
        }
        p += 0x14;
    }
    return -0x100;
}



s32 AT_TASK_SetTimer(s32 arg0, s16 arg1, void (*arg2)()) {
    u8 *tbl;
    s16 slot;
    s32 *q;
    s32 now;
    u8 *e;
    s16 i;
    u32 when;
    s32 quantum;

    tbl = (u8 *)AT_TaskParam;
    if (arg2 == 0) {
        return -0x100;
    }
    q = (s32 *)(tbl + 0x10);
    quantum = *q;
    if (arg0 < quantum) {
        arg0 = quantum;
    }
    e = tbl;
    slot = -1;
    for (i = 0; i < 11; e += 0x14, i++) {
        if (*(s16 *)(e + 0x2C) != 0) {
            if (*(void (**)())(e + 0x3C) == arg2) {
                return -0x100;
            }
        } else if (slot < 0) {
            slot = i;
        }
    }
    if (slot < 0 || slot >= 11) {
        return -0x100;
    }
    AT_GetCurrentMiliSec(&now);
    quantum = *q;
    when = now + arg0;
    if (arg0 > quantum) {
        e = tbl;
        for (i = 0; i < 11; e += 0x14, i++) {
            if (*(s16 *)(e + 0x2C) != 0 && *(u32 *)(e + 0x38) == when && *(s32 *)(e + 0x30) > quantum) {
                when += quantum;
            }
        }
    }
    e = tbl + slot * 0x14;
    *(s32 *)(e + 0x30) = arg0;
    *(s32 *)(e + 0x34) = now;
    *(u32 *)(e + 0x38) = when;
    *(s16 *)(e + 0x2E) = arg1;
    *(void (**)())(e + 0x3C) = arg2;
    *(s16 *)(e + 0x2C) = 1;
    return 0;
}


/* A message to the IP input thread (12 bytes). */
typedef struct IpMsg {
    /* 0x0 */ s16 m0;
    /* 0x2 */ s16 m2;
    /* 0x4 */ s16 mType;
    /* 0x6 */ s16 m6;
    /* 0x8 */ s32 m8;
} IpMsg;

typedef void (*IpMsgHandler)(s32 a, s16 b, s16 c, s16 d);

/* The handlers by message type (3 of 8 bytes at AT_TaskParam + 0x14). */
typedef struct IpMsgSlot {
    /* 0x0 */ s16 mUsed;
    /* 0x2 */ u16 mType;
    /* 0x4 */ IpMsgHandler mFunc;
} IpMsgSlot;


void AT_TASK_SendMessage(s32 arg0, s16 arg1, s16 arg2, s16 arg3, s16 arg4) {
    IpMsg m;

    m.m0 = arg2;
    m.m2 = arg3;
    m.mType = arg4;
    m.m6 = arg1;
    m.m8 = arg0;
    AT_SendMessage(FIELD(AT_TaskParam, s32 *, 4), &m, 0xC);
}



void AT_TcpReceivePacketTaskFunc(void) {
    u8 *gb = (u8 *)AT_TaskParam;
    IpMsg m;
    IpMsgSlot* slot;
    s16 i;

    for (;;) {
        AT_ReceiveMessage(FIELD(gb, s32 *, 4), &m, 0xC);
        AT_WaitSemaphore(FIELD(gb, s32 *, 0));
        slot = (IpMsgSlot*)(gb + 0x14);
        for (i = 0; i < 3; i++, slot++) {
            if (slot->mUsed != 0 && slot->mType == (u16)m.mType) {
                if (((IpMsgSlot*)(gb + 0x14))[i].mFunc != 0) {
                    ((IpMsgSlot*)(gb + 0x14))[i].mFunc(m.m8, m.m6, m.m0, m.m2);
                }
                break;
            }
        }
        AT_SignalSemaphore(FIELD(gb, s32 *, 0));
        AT_DL_FreeBuff(m.m0, m.m2, m.m8);
        AT_YieldExecution();
    }
}



s32 AT_TASK_ResetReceiver(u16 port) {
    u8 *base = (u8 *)AT_TaskParam;
    u8 *p = base;
    s16 i;

    for (i = 0; i < 3; i++) {
        if (*(s16 *)(p + 0x14) != 0 && *(u16 *)(p + 0x16) == port) {
            u8 *e = base + i * 8;
            *(s16 *)(e + 0x14) = 0;
            *(s16 *)(e + 0x16) = 0;
            *(s32 *)(e + 0x18) = 0;
            return 0;
        }
        p += 8;
    }
    return -0x100;
}



s32 AT_TASK_SetReceiver(u16 port, u32 val) {
    u8 *base = (u8 *)AT_TaskParam;
    u8 *p;
    s16 i;
    s16 found;

    if (val == 0U) {
        return -0x100;
    }
    p = (u8 *)AT_TaskParam;
    found = -1;
    for (i = 0; i < 3; p += 8, i++) {
        if (*(s16 *)(p + 0x14) != 0) {
            if (*(u16 *)(p + 0x16) == port) {
                return -0x100;
            }
        } else if (found < 0) {
            found = i;
        }
    }
    if (found < 0 || found >= 3) {
        return -0x100;
    }
    p = base + found * 8;
    *(s16 *)(p + 0x14) = 1;
    *(u16 *)(p + 0x16) = port;
    *(u32 *)(p + 0x18) = val;
    return 0;
}
