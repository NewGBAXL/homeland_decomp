/* AVE-TCP: the IP and TCP core (tcp; see docs/avetcp.md). IP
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

extern u8 AT_ReasmParam[];
extern u8 AT_TaskParam[];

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

s32 AT_TCP_Term(void) {
    AT_TASK_ResetTimer(AT_TCP_Timer);
    AT_TASK_ResetTimer(AT_TCP_Fasttimer);
    AT_TCP_Unassign(((u8*)&lbl_804A2480));
    FIELD(&lbl_804A2480, s16 *, 4) = 0;
    return 0;
}



s32 AT_TCP_Init(void) {
    TcpState *st = &lbl_804A2480;
    s16 i;
    Tcb *t;

    AT_TCP_Assign((u8 *)st);
    for (i = 0, t = st->mTable; i < st->mCount; i++, t++) {
        FIELD(t, s16 *, 8) = -1;
        t->mUsed = 0;
        t->unk0[0] = 'T';
        t->unk0[1] = 'C';
        t->unk0[2] = 'B';
        t->unk0[3] = i;
    }
    st->mNext = st->mCount;
    FIELD(st, s16 *, 0x10) = 0;
    AT_GetCounter((u8 *)st + 0x18);
    FIELD(st, s16 *, 0x14) = 0x7FF;
    FIELD(st, s16 *, 0x12) = 0x400;
    FIELD(st, s16 *, 0x22) = 0x3840;
    FIELD(st, s16 *, 0x20) = 0x96;
    FIELD(st, s16 *, 0x1E) = 3;
    FIELD(st, u8 *, 0x50) = 0U;
    FIELD(st, u8 *, 0x50) = (u8) (FIELD(st, u8 *, 0x50) | 1);
    FIELD(st, s8 *, 0xA2) = 2;
    FIELD(st, s8 *, 0x51) = 0x14;
    FIELD(st, s8 *, 0x52) = 0;
    FIELD(st, s8 *, 0x53) = 2;
    FIELD(st, s8 *, 0x54) = 0x12;
    FIELD(st, s8 *, 0x55) = 0x10;
    FIELD(st, s8 *, 0x56) = 0x10;
    FIELD(st, s8 *, 0x57) = 0x11;
    FIELD(st, s8 *, 0x58) = 0x11;
    FIELD(st, s8 *, 0x59) = 0x11;
    FIELD(st, s8 *, 0x5A) = 0x10;
    FIELD(st, s8 *, 0x5B) = 0x10;
    FIELD(st, s16 *, 0x5C) = 1;
    FIELD(st, s16 *, 0x5E) = 2;
    FIELD(st, s16 *, 0x60) = 4;
    FIELD(st, s16 *, 0x62) = 8;
    FIELD(st, s16 *, 0x64) = 0x10;
    FIELD(st, s16 *, 0x66) = 0x20;
    FIELD(st, s16 *, 0x68) = 0x40;
    FIELD(st, s16 *, 0x6A) = 0x40;
    FIELD(st, s16 *, 0x6C) = 0x40;
    FIELD(st, s16 *, 0x6E) = 0x40;
    FIELD(st, s16 *, 0x70) = 0x40;
    FIELD(st, s16 *, 0x72) = 0x40;
    FIELD(st, s16 *, 0x74) = 0x40;
    AT_TASK_SetTimer(0x1F4, 1, AT_TCP_Timer);
    AT_TASK_SetTimer(0x64, 1, AT_TCP_Fasttimer);
    return 0;
}



void AT_TCP_Fasttimer(void) {
    s16 temp_r3;
    s16 var_r29;
    u32 temp_r3_2;
    u32 temp_r3_3;
    u32 temp_r3_4;
    u8 *var_r28;

    var_r29 = 0;
    var_r28 = ((u8*)gTcbTable);
loop_18:
    if (var_r29 < (s16) FIELD(&lbl_804A2480, s16 *, 4)) {
        if ((u16) FIELD(var_r28, u16 *, 4) != 0) {
            temp_r3 = FIELD(var_r28, s16 *, 0x538);
            if (temp_r3 != 0) {
                FIELD(var_r28, s16 *, 0x538) = (s16) (temp_r3 - 1);
                if ((s16) FIELD(var_r28, s16 *, 0x538) == 0) {
                    FIELD(var_r28, s16 *, 0x538) = (s16) (FIELD(&lbl_804A2480, s16 *, 0xA0) / 100);
                    FIELD(var_r28, u8 *, 0xB) |= 1;
                    AT_TCP_Rawsend(var_r28);
                }
            }
            temp_r3_2 = FIELD(var_r28, u32 *, 0x550);
            if ((temp_r3_2 != 0U) && (FIELD(var_r28, u8 *, 0x2A4) & 1)) {
                FIELD(var_r28, u32 *, 0x550) = (u32) (temp_r3_2 - 1);
                if ((u32) FIELD(var_r28, u32 *, 0x550) == 0U) {
                    AT_TCP_Cancel((s16) ((var_r28 - ((u8*)gTcbTable)) / 1372), 2);
                }
            }
            temp_r3_3 = FIELD(var_r28, u32 *, 0x554);
            if ((temp_r3_3 != 0U) && (FIELD(var_r28, u8 *, 0x2B4) & 1)) {
                FIELD(var_r28, u32 *, 0x554) = (u32) (temp_r3_3 - 1);
                if ((u32) FIELD(var_r28, u32 *, 0x554) == 0U) {
                    AT_TCP_Cancel((s16) ((var_r28 - ((u8*)gTcbTable)) / 1372), 1);
                }
            }
            temp_r3_4 = FIELD(var_r28, u32 *, 0x558);
            if ((temp_r3_4 != 0U) && (FIELD(var_r28, u8 *, 0x2BC) & 1)) {
                FIELD(var_r28, u32 *, 0x558) = (u32) (temp_r3_4 - 1);
                if ((u32) FIELD(var_r28, u32 *, 0x558) == 0U) {
                    AT_TCP_Cancel((s16) ((var_r28 - ((u8*)gTcbTable)) / 1372), 4);
                }
            }
        }
        var_r28 += 0x55C;
        var_r29 += 1;
        goto loop_18;
    }
}



void AT_TCP_Drop(u8 *arg0, s16 arg1) {
    s16 temp_r31;

    temp_r31 = (s16) ((arg0 - ((u8*)gTcbTable)) / 1372);
    if ((s16) FIELD(arg0, s16 *, 6) >= 3) {
        FIELD(arg0, s16 *, 6) = 0;
        AT_TCP_Rawsend(arg0);
    }
    FIELD(arg0, s8 *, 0xE) = (s8) arg1;
    if (arg1 != 4) {
        AT_API_SendNotify(temp_r31, FIELD(arg0, s32 *, 0x1FC), -5);
        AT_API_RecvNotify(temp_r31, FIELD(arg0, s32 *, 0x200), -5);
        AT_API_ASRCall(temp_r31, FIELD(arg0, s32 *, 0x2D0), 3, 0xA);
    } else {
        AT_API_SendNotify(temp_r31, FIELD(arg0, s32 *, 0x1FC), -8);
        AT_API_RecvNotify(temp_r31, FIELD(arg0, s32 *, 0x200), -8);
        AT_API_ASRCall(temp_r31, FIELD(arg0, s32 *, 0x2D0), 3, 0xB);
    }
    if (AT_TCP_TcbDelete(arg0) != 0U) {
        FIELD(arg0, s16 *, 6) = -1;
    }
}



/* The TCP slow timer (every 500 ms): counts each open connection's
 * timers down, firing those that run out, and ages the rest. */
void AT_TCP_Timer(void) {
    TcpState *st = &lbl_804A2480;
    Tcb *t;
    s16 i;
    s16 k;

    st->m24 = st->m20 * 8;
    t = st->mTable;
    for (i = 0; i < st->mCount; t++, i++) {
        if (t->mUsed != 0 && t->mUsed == 1) {
            for (k = 0; k < 4; k++) {
                if (t->mTimers[k] > 0) {
                    t->mTimers[k]--;
                    if (t->mTimers[k] == 0) {
                        AT_TCP_TimerExpire((u8 *)t, k);
                    }
                }
            }
            t->mIdle++;
            if (t->mRttTicks != 0) {
                t->mRttTicks++;
            }
        }
    }
    st->mIss += 0xFA00;
}



s32 AT_TCP_TimerExpire(u8 *arg0, s16 arg1) {
    s16 temp_r0_3;
    s16 temp_r3_4;
    s16 temp_r3_5;
    s16 temp_r3_6;
    s16 temp_r4;
    s16 var_r0_2;
    s16 var_r0_3;
    u16 temp_r0_2;
    u16 temp_r3_2;
    u32 temp_r0;
    u32 temp_r3;
    u32 temp_r3_3;
    u32 var_r0;
    u32 var_r4;

    switch (arg1) {                                 /* irregular */
    case 3:
        if (((s16) FIELD(arg0, s16 *, 6) != 0xA) && ((s16) FIELD(arg0, s16 *, 0x244) <= (s16) FIELD(&lbl_804A2480, s16 *, 0x24))) {
            FIELD(arg0, s16 *, 0x262) = (s16) FIELD(&lbl_804A2480, s16 *, 0x20);
        } else {
            AT_TCP_TcbDelete(arg0);
        }
        break;
    case 0:
        FIELD(arg0, u32 *, 0x258) += 1;
        temp_r0 = FIELD(arg0, u32 *, 0x258);
        if (temp_r0 > 0xCU) {
            FIELD(arg0, u32 *, 0x258) = 0xCU;
            AT_TCP_Drop(arg0, 4);
        } else {
            FIELD(arg0, u16 *, 0x254) = (u16) ((((s16) FIELD(arg0, s16 *, 0x24C) >> 3) + FIELD(arg0, s16 *, 0x24E)) * FIELD((((u8*)&lbl_804A2480) + (temp_r0 * 2)), s16 *, 0x5C));
            temp_r0_2 = FIELD(arg0, u16 *, 0x254);
            if (temp_r0_2 < 2U) {
                FIELD(arg0, u16 *, 0x254) = 2U;
            } else if (temp_r0_2 > 0x80U) {
                FIELD(arg0, u16 *, 0x254) = 0x80U;
            }
            FIELD(arg0, s16 *, 0x25C) = (s16) FIELD(arg0, u16 *, 0x254);
            if ((u32) FIELD(arg0, u32 *, 0x258) > 3U) {
                FIELD(arg0, s16 *, 0x24E) += ((s16) FIELD(arg0, s16 *, 0x24C) >> 3);
                FIELD(arg0, s16 *, 0x24C) = 0;
            }
            AT_TCP_SackdClear(arg0);
            FIELD(arg0, s32 *, 0x2EC) = 0;
            FIELD(arg0, s32 *, 0x2F0) = 0;
            FIELD(arg0, s32 *, 0x2F4) = (s32) FIELD(arg0, s32 *, 0x208);
            FIELD(arg0, s32 *, 0x20C) = (s32) FIELD(arg0, s32 *, 0x208);
            FIELD(arg0, s16 *, 0x246) = 0;
            var_r0 = FIELD(arg0, u32 *, 0x220);
            temp_r3 = FIELD(arg0, u32 *, 0x23C);
            if (var_r0 < temp_r3) {

            } else {
                var_r0 = temp_r3;
            }
            temp_r3_2 = FIELD(arg0, u16 *, 0x264);
            var_r4 = (u32) (var_r0 >> 1U) / temp_r3_2;
            if ((s32) var_r4 < 2) {
                var_r4 = 2;
            }
            FIELD(arg0, u32 *, 0x23C) = (u32) temp_r3_2;
            FIELD(arg0, s32 *, 0x240) = (s32) (var_r4 * FIELD(arg0, u16 *, 0x264));
            AT_TCP_Rawsend(arg0);
        }
        break;
    case 1:
        FIELD(arg0, s16 *, 0x25E) = (s16) (((s32) (((s16) FIELD(arg0, s16 *, 0x24C) >> 2) + FIELD(arg0, s16 *, 0x24E)) >> 1) * FIELD((((u8*)&lbl_804A2480) + (FIELD(arg0, u32 *, 0x258) * 2)), s16 *, 0x5C));
        temp_r0_3 = FIELD(arg0, s16 *, 0x25E);
        if (temp_r0_3 < 0xA) {
            FIELD(arg0, s16 *, 0x25E) = 0xA;
        } else if (temp_r0_3 > 0x78) {
            FIELD(arg0, s16 *, 0x25E) = 0x78;
        }
        temp_r3_3 = FIELD(arg0, u32 *, 0x258);
        if (temp_r3_3 < 0xCU) {
            FIELD(arg0, u32 *, 0x258) = (u32) (temp_r3_3 + 1);
        }
        FIELD(arg0, s8 *, 0xC) = 1;
        AT_TCP_Rawsend(arg0);
        FIELD(arg0, s8 *, 0xC) = 0;
        break;
    case 2:
        temp_r3_4 = FIELD(arg0, s16 *, 6);
        if (temp_r3_4 >= 4) {
            temp_r4 = FIELD(arg0, s16 *, 0x2D4);
            if ((temp_r4 != 0) && (temp_r3_4 <= 5)) {
                var_r0_2 = FIELD(&lbl_804A2480, s16 *, 0x24);
                temp_r3_5 = temp_r4 * 8;
                if (var_r0_2 < temp_r3_5) {

                } else {
                    var_r0_2 = temp_r3_5;
                }
                if ((s16) FIELD(arg0, s16 *, 0x244) < (s32) (temp_r4 + var_r0_2)) {
                    AT_TCP_SendDirect(arg0 + 0x27C, arg0 + 0x290, FIELD(arg0, u16 *, 0x268), FIELD(arg0, u16 *, 0x26A), FIELD(arg0, s32 *, 0x208) - 1, FIELD(arg0, s32 *, 0x228), 0x10);
                    var_r0_3 = FIELD(&lbl_804A2480, s16 *, 0x20);
                    temp_r3_6 = FIELD(arg0, s16 *, 0x2D4);
                    if (var_r0_3 < temp_r3_6) {

                    } else {
                        var_r0_3 = temp_r3_6;
                    }
                    FIELD(arg0, s16 *, 0x260) = var_r0_3;
                } else {
                    goto block_45;
                }
            } else if (temp_r4 != 0) {
                FIELD(arg0, s16 *, 0x260) = temp_r4;
            } else {
                FIELD(arg0, s16 *, 0x260) = (s16) FIELD(&lbl_804A2480, s16 *, 0x22);
            }
        } else {
block_45:
            AT_TCP_Drop(arg0, 4);
        }
        break;
    }
    return 0;
}



void AT_TCP_CancelAllTimer(u8 *arg0) {
    FIELD(arg0, s16 *, 0x25C) = 0;
    FIELD(arg0, s16 *, 0x25E) = 0;
    FIELD(arg0, s16 *, 0x260) = 0;
    FIELD(arg0, s16 *, 0x262) = 0;
}


#define AMIN(a, b) ((a) < (b) ? (a) : (b))
#define AMAX(a, b) ((a) > (b) ? (a) : (b))

/* The connection as tcp_output sees it (a typed view of Tcb). */
typedef struct TcpCb {
    /* 0x000 */ u8 unk0[6];
    /* 0x006 */ s16 mState;
    /* 0x008 */ u8 unk8[3];
    /* 0x00B */ u8 mTFlags;     /* ACK now 1, NODELAY 4, SENTFIN 0x10 */
    /* 0x00C */ u8 mForce;
    /* 0x00D */ u8 unkD[0x204 - 0xD];
    /* 0x204 */ u8 mFlags2;
    /* 0x205 */ u8 unk205[3];
    /* 0x208 */ u32 mSndUna;
    /* 0x20C */ u32 mSndNxt;
    /* 0x210 */ u32 mSndUp;
    /* 0x214 */ u8 unk214[0xC];
    /* 0x220 */ s32 mSndWnd;
    /* 0x224 */ u8 unk224[4];
    /* 0x228 */ u32 mRcvNxt;
    /* 0x22C */ u8 unk22C[8];
    /* 0x234 */ u32 mRcvAdv;
    /* 0x238 */ u32 mSndMax;
    /* 0x23C */ u32 mCwnd;
    /* 0x240 */ u8 unk240[4];
    /* 0x244 */ s16 mIdle;
    /* 0x246 */ s16 mRtt;
    /* 0x248 */ u32 mRtSeq;
    /* 0x24C */ s16 mSrtt;
    /* 0x24E */ s16 mRttVar;
    /* 0x250 */ u32 mMaxSndWnd;
    /* 0x254 */ u16 mRxtCur;
    /* 0x256 */ u8 unk256[2];
    /* 0x258 */ u32 mRxtShift;
    /* 0x25C */ s16 mRexmtTimer;
    /* 0x25E */ s16 mPersistTimer;
    /* 0x260 */ u8 unk260[4];
    /* 0x264 */ u16 mMss;
    /* 0x266 */ u8 unk266[2];
    /* 0x268 */ TcpHdr mHdr;
    /* 0x27C */ u8 mLocal[0x14];
    /* 0x290 */ u8 mRemote[0x14];
    /* 0x2A4 */ u8 unk2A4[0x2D0 - 0x2A4];
    /* 0x2D0 */ u32 m2D0;
    /* 0x2D4 */ u8 unk2D4[2];
    /* 0x2D6 */ u8 m2D6[6];
    /* 0x2DC */ u8 m2DC[0x2E8 - 0x2DC];
    /* 0x2E8 */ u8 mOptFlags;   /* window scale 1, SACK 2 */
    /* 0x2E9 */ u8 unk2E9[3];
    /* 0x2EC */ s32 m2EC;
    /* 0x2F0 */ u32 m2F0;
    /* 0x2F4 */ u32 m2F4;
    /* 0x2F8 */ TcbRange mSack[5];
    /* 0x320 */ u8 unk320[0x530 - 0x320];
    /* 0x530 */ u32 mSendSize;
    /* 0x534 */ u32 mRecvSize;
    /* 0x538 */ s16 m538;
    /* 0x53A */ u8 unk53A[6];
    /* 0x540 */ s32 mCcMode;
} TcpCb;

/* The TCP globals tcp_output reads (lbl_804A2480). */
typedef struct TcpGlob {
    /* 0x00 */ u8 unk0[0x28];
    /* 0x28 */ u8 mOpt[0x28];      /* the options being built */
    /* 0x50 */ u8 unk50;
    /* 0x51 */ u8 mOutFlags[11];   /* the flags to send in each state */
    /* 0x5C */ s16 mBackoff[13];
} TcpGlob;


/* Sends what the connection may send now (BSD tcp_output): decides whether
 * to send, builds the header and its MSS/SACK options in front of the data
 * pieces, and advances the send sequence; again while more is due. */
s16 AT_TCP_Rawsend(u8 *arg0) {
    TcpCb *t = (TcpCb *)arg0;
    s32 pad[5];
    s32 sp24;
    s32 sp20;
    u16 sp1C;
    u32 sp18;
    u32 sp14;
    s16 sfill0;
    s32 sfill1;
    TcpHdr *th;
    TcpGlob *g;
    u8 *opt;
    s32 idle;
    s16 mss;
    s32 sendalot;
    s32 len;
    s32 off;
    u32 flags;
    s32 fin;
    s32 win;
    s32 rwin;
    s32 adv;
    s32 w;
    u8 *optp;
    u16 optlen;
    u16 lenpos;
    u16 n;
    u8 sacklen;
    u16 hlen;
    IoList *io;
    u32 start;
    s16 err;

    th = &t->mHdr;
    g = (TcpGlob *)&lbl_804A2480;
    if (t->mState < 0) {
        return -1;
    }
    if (AT_IP_IsReachable(t->mLocal, t->mRemote) == 0) {
        AT_API_ASRCall(TCB_INDEX((Tcb *)t), t->m2D0, 3, 0xC);
        return -6;
    }
    mss = AT_IP_GetMssFromDstSrc(t->mLocal, t->mRemote);
    mss = AMIN(t->mMss, mss);
    if (mss < 0) {
        return mss;
    }
    idle = t->mSndMax == t->mSndUna;
    if (t->mSndMax == t->mSndUna && t->mIdle >= t->mRxtCur) {
        switch (t->mCcMode) {
        case 1:
            t->mCwnd = t->mMss;
            break;
        case 2:
            t->mCwnd = t->mMss << 1;
            break;
        case 3:
            t->mCwnd = AMIN(t->mMss << 2, AMAX(t->mMss << 1, 0x111C));
            break;
        default:
            t->mCwnd = AT_TCP_SendWindowSpace((u8 *)t);
            break;
        }
    }
    opt = g->mOpt;
again:
    sendalot = 0;
    len = 0;
    if (t->m2F4 != t->mSndUna) {
        if ((len = AT_TCP_SackdGetNextRetran((Tcb *)t, &sp24, &sp20)) != 0) {
            sendalot = 1;
            off = sp24 - t->mSndUna;
        } else {
            off = t->mSndNxt - t->mSndUna;
        }
    } else {
        off = t->mSndNxt - t->mSndUna;
    }
    flags = g->mOutFlags[t->mState];
    w = t->mSndWnd;
    if (t->mForce != 0) {
        if (w == 0) {
            w = 1;
        } else {
            t->mPersistTimer = 0;
            t->mRxtShift = 0;
        }
    }
    if (len == 0) {
        len = AMIN((u32)AT_TCP_SendWindowCc((u8 *)t), (u32)w) - off;
    }
    win = t->mCwnd - t->m2F0;
    if (t->m2F4 == t->mSndUna) {
        win -= t->mSndNxt - t->mSndUna;
    }
    if (win < 0) {
        win = 0;
    }
    if (len > win) {
        len = win;
        sendalot = 0;
    }
    if (off + len < AT_TCP_SendWindowCc((u8 *)t)) {
        flags &= ~1;
    }
    if (len < 0) {
        len = 0;
        if (w == 0) {
            t->mRexmtTimer = 0;
            t->mSndNxt = t->mSndUna;
        }
    }
    if ((u32)len > t->mMss) {
        len = t->mMss;
        sendalot = 1;
    }
    if ((s32)(t->mSndNxt + len - (t->mSndUna + AT_TCP_SendWindowCc((u8 *)t))) < 0) {
        flags &= ~1;
    }
    rwin = AT_TCP_RecvWindowSpace((u8 *)t);
    if ((fin = flags & 1) != 0 && (!(t->mTFlags & 0x10) || t->mSndNxt == t->mSndUna)) {
        goto send;
    }
    if (t->mTFlags & 1) {
        goto send;
    }
    if (flags & 6) {
        goto send;
    }
    if ((s32)(t->mSndUp - t->mSndUna) > 0) {
        goto send;
    }
    if (len != 0) {
        if ((u32)len == t->mMss) {
            goto send;
        }
        if (sendalot != 0) {
            goto send;
        }
        if ((u32)((t->mFlags2 >> 7) & 1) == 1) {
            adv = AT_TCP_SendWindowCc((u8 *)t);
        } else {
            adv = AMIN((u32)AT_TCP_SendWindowCc((u8 *)t), t->mSendSize);
        }
        if ((idle != 0 || (t->mTFlags & 4)) && len + off >= adv) {
            goto send;
        }
        if (t->mForce != 0) {
            goto send;
        }
        if ((u32)len >= t->mMaxSndWnd >> 1) {
            goto send;
        }
        if ((s32)(t->mSndNxt - t->mSndMax) < 0) {
            goto send;
        }
    }
    if (rwin > 0) {
        if ((adv = rwin - (t->mRcvAdv - t->mRcvNxt)) < 0) {
            adv = -adv;
        }
        if ((u32)adv >= (t->mMss > 0x28 ? t->mMss - 0x28 : 1) << 1) {
            goto send;
        }
        if (adv << 1 >= AT_TCP_RecvWindowSize((u8 *)t)) {
            goto send;
        }
    }
    if ((u32)AT_TCP_SendWindowCc((u8 *)t) != 0 && t->mRexmtTimer == 0 && t->mPersistTimer == 0) {
        t->mRxtShift = 0;
        t->mPersistTimer = (((t->mSrtt >> 2) + t->mRttVar) >> 1) * g->mBackoff[t->mRxtShift];
        if (t->mPersistTimer < 10) {
            t->mPersistTimer = 10;
        } else if (t->mPersistTimer > 120) {
            t->mPersistTimer = 120;
        }
        if (t->mRxtShift < 12) {
            t->mRxtShift++;
        }
    }
    return 0;

send:
    if (fin != 0 && (t->mTFlags & 0x10) && t->mSndNxt == t->mSndMax) {
        t->mSndNxt--;
        off--;
    }
    th->mSeq = t->mSndUna + off;
    optp = 0;
    optlen = 0;
    th->mAck = t->mRcvNxt;
    if (flags & 2) {
        t->m2EC = 0;
        AT_TCP_SackdClear((u8 *)t);
        opt[0] = 2;
        optp = opt;
        opt[1] = 4;
        sp1C = AMIN(t->mRecvSize, (u32)mss);
        AT_memcpy(optp + 2, &sp1C, 2);
        optlen = 4;
        if (t->mOptFlags & 1) {
            opt[4] = 4;
            opt[5] = 2;
            optlen = 8;
            opt[6] = 1;
            opt[7] = 1;
        }
    }
    if ((t->mOptFlags & 2) && t->mSack[0].mStart != t->mSack[0].mEnd) {
        opt[optlen++] = 1;
        opt[optlen++] = 1;
        opt[optlen] = 5;
        lenpos = optlen + 1;
        optp = opt;
        sacklen = 2;
        n = 0;
        optlen += 2;
        while (n < 5 && t->mSack[n].mStart != t->mSack[n].mEnd && optlen + 8 <= 0x28) {
            sp18 = t->mSack[n].mStart;
            sp14 = t->mSack[n].mEnd;
            AT_memcpy(optp + optlen, &sp18, 4);
            AT_memcpy(optp + (u16)(optlen + 4), &sp14, 4);
            optlen += 8;
            sacklen += 8;
            n++;
        }
        opt[lenpos] = sacklen;
    }
    while ((hlen = optlen) % 4 != 0) {
        optp[optlen] = 1;
        optlen++;
    }
    if (len > t->mMss - hlen) {
        len = t->mMss - hlen;
        flags &= ~1;
        sendalot = 1;
    }
    th->mFlags = flags;
    if ((u32)rwin < (u32)AT_TCP_RecvWindowSize((u8 *)t) >> 2 && (u32)rwin < t->mMss) {
        rwin = 0;
    }
    if (rwin < (s32)(t->mRcvAdv - t->mRcvNxt)) {
        rwin = t->mRcvAdv - t->mRcvNxt;
    }
    if ((u32)rwin > t->mRecvSize) {
        rwin = t->mRecvSize;
    }
    th->mWindow = rwin;
    if ((s32)(t->mSndUp - t->mSndNxt) > 0) {
        th->mUrgent = t->mSndUp - t->mSndNxt;
        flags |= 0x20;
    } else {
        t->mSndUp = t->mSndUna;
    }
    if (len != 0 && off + len == AT_TCP_SendWindowCc((u8 *)t)) {
        flags |= 8;
    }
    th->mSum = 0;
    th->mFlags = flags;
    th->mOffset = ((hlen + 0x14) >> 2) << 4;
    if ((io = (IoList *)AT_VP_AllocBuffs()) == 0) {
        return -0x101;
    }
    io->mCount = 0;
    io->unk8 = 0;
    if (AT_TCP_GetSendWindow(off, len, io, (Tcb *)t) < 0) {
        io->mCount = 0;
        io->unk8 = 0;
    }
    if (optlen != 0) {
        io->unk8 += optlen;
        io->mVecs[io->mCount].mLen = optlen;
        AT_VP_SetVptrLocal(&io->mVecs[io->mCount].mCur, optp);
        io->mCount++;
    }
    io->unk8 += 0x14;
    io->mVecs[io->mCount].mLen = 0x14;
    AT_VP_SetVptrLocal(&io->mVecs[io->mCount].mCur, th);
    io->mCount++;
    th->mSum = AT_IP_Chksum(t->mRemote, t->mLocal, 6, io, 1);
    if (t->mForce == 0 || t->mPersistTimer == 0) {
        start = t->mSndNxt;
        if (flags & 2) {
            t->mSndNxt = start + 1;
        }
        if (flags & 1) {
            t->mSndNxt++;
            t->mTFlags |= 0x10;
        }
        if (t->mSndUna != t->m2F4) {
            t->m2F0 += len;
        }
        if (len > 0) {
            if ((s32)(len + (t->mSndUna + off) - t->mSndNxt) > 0) {
                t->mSndNxt += len;
            } else {
                AT_TCP_SackdMarkRetran((u8 *)t, t->mSndUna + off, len + (t->mSndUna + off));
            }
        }
        if ((s32)(t->mSndNxt - t->mSndMax) > 0) {
            t->mSndMax = t->mSndNxt;
            if (t->mRtt == 0) {
                t->mRtt = 1;
                t->mRtSeq = start;
            }
        }
        if (t->mRexmtTimer == 0 && t->mSndNxt != t->mSndUna) {
            t->mRexmtTimer = t->mRxtCur;
            if (t->mPersistTimer != 0) {
                t->mPersistTimer = 0;
                t->mRxtShift = 0;
            }
        }
    } else if ((s32)(t->mSndNxt + len - t->mSndMax) > 0) {
        t->mSndMax = t->mSndNxt + len;
    }
    err = AT_IP_Send(io, t->mLocal, t->mRemote, t->m2D6, t->m2DC, 6);
    AT_VP_FreeBuffs(io);
    if (err < 0) {
        return err;
    }
    if (rwin > 0 && (s32)(t->mRcvNxt + rwin - t->mRcvAdv) > 0) {
        t->mRcvAdv = t->mRcvNxt + rwin;
    }
    t->mTFlags &= ~1;
    t->m538 = 0;
    if (sendalot != 0) {
        AT_TASK_ApplYieldExecution();
        goto again;
    }
    return 0;
}





s16 AT_TCP_SendDirect(u8 *arg0, u8 *arg1, u16 arg2, u16 arg3, s32 arg4, s32 arg5, s8 arg6) {
    s32 unused0; /* frame filler */
    s16 sp56;
    s16 sp54;
    s16 sp52;
    s8 sp51;
    s8 sp50;
    s32 sp4C;
    s32 sp48;
    s16 sp46;
    s16 sp44;
    s32 sp42;
    s32 sp40;
    s32 sp3E;
    s32 sp3D;
    s32 sp3C;
    s32 sp38;
    s32 sp34;
    s32 sp32;
    s32 sp30;
    s32 sp24;
    s32 sp20;
    u8 *temp_r3;

    AT_memset(&sp20, 0, 0x10);
    if (AT_IP_IsReachable(arg0, arg1) == 0) {
        return -1;
    }
    sp44 = arg2;
    sp46 = arg3;
    sp48 = arg4;
    sp4C = arg5;
    sp50 = 0x50;
    sp51 = arg6;
    sp56 = 0;
    sp54 = 0;
    sp52 = 0;
    temp_r3 = AT_VP_AllocBuffs(0x50);
    if (temp_r3 == NULL) {
        return -0x101;
    }
    FIELD(temp_r3, s32 *, 4) = 1;
    FIELD(temp_r3, s32 *, 8) = 0x14;
    FIELD(temp_r3, s16 *, 0xC) = 0x14;
    AT_memcpy(&sp30, &sp44, 2);
    AT_memcpy(&sp32, &sp46, 2);
    AT_memcpy(&sp34, (s16 *) &sp48, 4);
    AT_memcpy(&sp38, (s16 *) &sp4C, 4);
    AT_memcpy(&sp3C, (s16 *) &sp50, 1);
    AT_memcpy(&sp3D, (s16 *) &sp51, 1);
    AT_memcpy(&sp3E, &sp52, 2);
    AT_memcpy(&sp40, &sp54, 2);
    AT_memcpy(&sp42, &sp56, 2);
    AT_VP_SetVptrLocal(temp_r3 + 0x10, &sp30);
    sp54 = AT_IP_Chksum(arg1, arg0, 6, temp_r3, 1);
    AT_memcpy(&sp40, &sp54, 2);
    if (AT_IP_Send(temp_r3, arg0, arg1, &sp24, &sp24, 6) < 0) {
        AT_VP_FreeBuffs(temp_r3);
        return -1;
    }
    AT_VP_FreeBuffs(temp_r3);
    return 0;
}



u8 *AT_TCP_TcbDelete(u8 *arg0) {
    s16 temp_r3_2;
    u8 temp_r3;
    u8 *temp_r4;

    if (arg0 == NULL) {
        return NULL;
    }
    temp_r3 = FIELD(arg0, u8 *, 0xB);
    if (temp_r3 & 0x80) {
        if (!(temp_r3 & 0x20)) {
            AT_API_ASRCall((s16) ((arg0 - ((u8*)gTcbTable)) / 1372), FIELD(arg0, s32 *, 0x2D0), 3, 3);
            FIELD(arg0, u8 *, 0xB) |= 0x20;
        }
        AT_TCP_SendWindowFree(arg0);
        AT_TCP_RecvWindowFree(arg0);
        temp_r3_2 = FIELD(arg0, s16 *, 8);
        if ((u32) temp_r3_2 != -1U) {
            {
                Tcb *t_ = gTcbTable;
                t_ += temp_r3_2;
                temp_r4 = (u8 *)t_;
            }
            if ((u16) FIELD(temp_r4, u16 *, 4) == 1) {
                FIELD(temp_r4, s16 *, 0x2C6) -= 1;
            }
        }
        AT_API_ASRCall((s16) ((arg0 - ((u8*)gTcbTable)) / 1372), FIELD(arg0, s32 *, 0x2D0), 3, 0xFF);
        FIELD(arg0, s16 *, 4) = 0;
        FIELD(&lbl_804A2480, s16 *, 6) = (s16) ((arg0 - ((u8*)gTcbTable)) / 1372);
        return NULL;
    }
    FIELD(arg0, s16 *, 6) = 0;
    FIELD(arg0, s16 *, 0x25C) = 0;
    FIELD(arg0, s16 *, 0x25E) = 0;
    FIELD(arg0, s16 *, 0x260) = 0;
    FIELD(arg0, s16 *, 0x262) = 0;
    return arg0;
}



s16 AT_TCP_Mss(u8 *arg0) {
    s16 temp_r3;
    u16 var_r0;

    temp_r3 = AT_IP_GetMssFromDstSrc(arg0 + 0x27C, arg0 + 0x290);
    var_r0 = FIELD(arg0, u16 *, 0x264);
    return (s16) ((s32) var_r0 < temp_r3 ? var_r0 : temp_r3);
}



u8 *AT_TCP_ComeSynListen(u8 *arg0, u16 *arg1, u8 *arg2, u8 *arg3) {
    s32 unused0; /* frame filler */
    s16 temp_r3;
    s16 temp_r3_2;
    u16 temp_r0;
    u16 var_r0;
    u8 *temp_r31;

    if ((s16) FIELD(arg0, s16 *, 0x2C4) <= (s16) FIELD(arg0, s16 *, 0x2C6)) {
        return NULL;
    }
    temp_r3 = AT_TCP_Socket();
    if (temp_r3 < 0) {
        return NULL;
    }
    temp_r31 = ((u8*)&gTcbTable[temp_r3]);
    FIELD(temp_r31, u16 *, 0x268) = (u16) FIELD(arg0, u16 *, 0x268);
    temp_r0 = FIELD(arg0, u16 *, 0x26A);
    if (temp_r0 == 0) {
        FIELD(temp_r31, u16 *, 0x26A) = (u16) *arg1;
    } else {
        FIELD(temp_r31, u16 *, 0x26A) = temp_r0;
    }
    if (AT_IP_IsAnyAddress(arg0 + 0x27C) != 0) {
        AT_memcpy(temp_r31 + 0x27C, arg2, 0x14);
    } else {
        AT_memcpy(temp_r31 + 0x27C, arg0 + 0x27C, 0x14);
    }
    AT_memcpy(temp_r31 + 0x290, arg3, 0x14);
    AT_memcpy(temp_r31 + 0x2D6, arg0 + 0x2D6, 3);
    AT_memcpy(temp_r31 + 0x2DC, arg0 + 0x2DC, 0xC);
    temp_r3_2 = AT_IP_GetMssFromDstSrc(temp_r31 + 0x27C, temp_r31 + 0x290);
    var_r0 = FIELD(temp_r31, u16 *, 0x264);
    if ((s32) var_r0 < temp_r3_2) {

    } else {
        var_r0 = (u16) temp_r3_2;
    }
    if ((s16) var_r0 < 0) {
        FIELD(temp_r31, s16 *, 4) = 0;
        return NULL;
    }
    FIELD(temp_r31, s32 *, 0x530) = (s32) FIELD(arg0, s32 *, 0x530);
    FIELD(temp_r31, s32 *, 0x534) = (s32) FIELD(arg0, s32 *, 0x534);
    if (AT_TCP_SendWindowAlloc(temp_r31) < 0) {
        FIELD(temp_r31, s16 *, 4) = 0;
        return NULL;
    }
    if (AT_TCP_RecvWindowAlloc(temp_r31) < 0) {
        AT_TCP_SendWindowFree(temp_r31);
        FIELD(temp_r31, s16 *, 4) = 0;
        return NULL;
    }
    FIELD(temp_r31, s32 *, 0x2D0) = (s32) FIELD(arg0, s32 *, 0x2D0);
    FIELD(temp_r31, s16 *, 8) = (s16) ((arg0 - ((u8*)gTcbTable)) / 1372);
    FIELD(arg0, s16 *, 0x2C6) += 1;
    FIELD(temp_r31, u8 *, 0x2E8) = (u8) FIELD(arg0, u8 *, 0x2E8);
    FIELD(temp_r31, s32 *, 0x53C) = (s32) FIELD(arg0, s32 *, 0x53C);
    FIELD(temp_r31, s32 *, 0x540) = (s32) FIELD(arg0, s32 *, 0x540);
    FIELD(temp_r31, u8 *, 0xB) = (u8) FIELD(arg0, u8 *, 0xB);
    FIELD(temp_r31, u16 *, 0x264) = (u16) FIELD(arg0, u16 *, 0x264);
    FIELD(temp_r31, s32 *, 0x544) = (s32) FIELD(arg0, s32 *, 0x544);
    FIELD(temp_r31, s32 *, 0x548) = (s32) FIELD(arg0, s32 *, 0x548);
    FIELD(temp_r31, s32 *, 0x54C) = (s32) FIELD(arg0, s32 *, 0x54C);
    return temp_r31;
}
