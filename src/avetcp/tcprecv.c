/* AVE-TCP: the IP and TCP core (tcprecv; see docs/avetcp.md). IP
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

/* The connection overlay tcp_input uses (0x55C bytes, as Tcb). */
typedef struct TcpInCb {
    /* 0x000 */ u8 unk0[4];
    /* 0x004 */ u16 mUsed;
    /* 0x006 */ s16 mState;
    /* 0x008 */ u8 unk8[2];
    /* 0x00A */ u8 mOpts;       /* 4: no delay ack; 0xC: data in SYN states */
    /* 0x00B */ u8 mTFlags;     /* ACK now 1, RCVD FIN 8, 0x80 dropped */
    /* 0x00C */ u8 unkC;
    /* 0x00D */ u8 mDupAcks;
    /* 0x00E */ u8 unkE[0xD8 - 0xE];
    /* 0x0D8 */ u32 mRecvCount;
    /* 0x0DC */ u8 unkDC[0x1FC - 0xDC];
    /* 0x1FC */ s32 m1FC;
    /* 0x200 */ s32 m200;
    /* 0x204 */ u8 unk204[4];
    /* 0x208 */ u32 mSndUna;
    /* 0x20C */ u32 mSndNxt;
    /* 0x210 */ u32 mSndUp;
    /* 0x214 */ u32 mSndWl1;
    /* 0x218 */ u32 mSndWl2;
    /* 0x21C */ u32 mIss;
    /* 0x220 */ u32 mSndWnd;
    /* 0x224 */ u32 mRcvWnd;
    /* 0x228 */ u32 mRcvNxt;
    /* 0x22C */ u32 mRcvUp;
    /* 0x230 */ u32 mIrs;
    /* 0x234 */ u32 mRcvAdv;
    /* 0x238 */ u32 mSndMax;
    /* 0x23C */ u32 mCwnd;
    /* 0x240 */ u32 mSsthresh;
    /* 0x244 */ s16 mIdle;
    /* 0x246 */ s16 mRtt;
    /* 0x248 */ u32 mRtSeq;
    /* 0x24C */ s16 mSrtt;
    /* 0x24E */ s16 mRttVar;
    /* 0x250 */ u32 mMaxSndWnd;
    /* 0x254 */ u16 mRxtCur;
    /* 0x256 */ u8 unk256[2];
    /* 0x258 */ u32 mRxtShift;
    /* 0x25C */ s16 mRexmt;
    /* 0x25E */ s16 mPersist;
    /* 0x260 */ s16 mKeep;
    /* 0x262 */ s16 m2Msl;
    /* 0x264 */ u16 mMss;
    /* 0x266 */ u8 unk266[2];
    /* 0x268 */ u16 mLport;
    /* 0x26A */ u16 mFport;
    /* 0x26C */ u8 unk26C[0x27C - 0x26C];
    /* 0x27C */ u8 mLocal[0x14];
    /* 0x290 */ u8 unk290[0x2C8 - 0x290];
    /* 0x2C8 */ s32 m2C8;
    /* 0x2CC */ s32 m2CC;
    /* 0x2D0 */ s32 m2D0;
    /* 0x2D4 */ s16 m2D4;
    /* 0x2D6 */ u8 unk2D6[0x2F0 - 0x2D6];
    /* 0x2F0 */ s32 m2F0;
    /* 0x2F4 */ u32 m2F4;
    /* 0x2F8 */ u8 unk2F8[0x324 - 0x2F8];
    /* 0x324 */ u32 m324;
    /* 0x328 */ u8 unk328[0x538 - 0x328];
    /* 0x538 */ s16 m538;
    /* 0x53A */ u8 unk53A[2];
    /* 0x53C */ u32 m53C;
    /* 0x540 */ s32 mCcMode;
    /* 0x544 */ u8 unk544[0x55C - 0x544];
} TcpInCb;

/* The globals tcp_input reads (lbl_804A2480). */
typedef struct TcpInGlob {
    /* 0x00 */ u8 unk0[0x18];
    /* 0x18 */ u32 mIss;
    /* 0x1C */ u8 unk1C[2];
    /* 0x1E */ s16 mRexmtThresh;
    /* 0x20 */ u8 unk20[4];
    /* 0x24 */ s16 m2Msl;
    /* 0x26 */ u8 unk26[0xA0 - 0x26];
    /* 0xA0 */ s16 mA0;
} TcpInGlob;

/* A segment as tcp_input gets it. */
typedef struct TcpInPkt {
    /* 0x00 */ u8 unk0[8];
    /* 0x08 */ u32 mLen;
    /* 0x0C */ s16 mHdrLen;
    /* 0x0E */ u8 unkE[0xA];
    /* 0x18 */ u32 m18;
    /* 0x1C */ BufCursor mCur;
} TcpInPkt;

#ifndef MIN
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#endif
#ifndef MAX
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#endif
#define TIG ((TcpInGlob *)&lbl_804A2480)
#define TIDX(t) ((s16)((Tcb *)(t) - gTcbTable))
#define TNOTIFY(t, ev) AT_API_ASRCall(TIDX(t), (t)->m2D0, 3, ev)

/* The congestion window for a new connection, by the congestion mode. */
static inline void TcpInitCwnd(TcpInCb *t) {
    switch (t->mCcMode) {
    case 1:
        t->mCwnd = t->mMss;
        break;
    case 2:
        t->mCwnd = t->mMss << 1;
        break;
    case 3:
        t->mCwnd = MIN(t->mMss << 2, MAX(t->mMss << 1, 0x111C));
        break;
    default:
        t->mCwnd = AT_TCP_SendWindowSpace((u8 *)t);
        break;
    }
}

/* Enters TIME_WAIT. */
static inline void TcpTimeWait(TcpInCb *t) {
    t->mState = 10;
    if ((u32)AT_TCP_SendWindowCc((u8 *)t) == 0) {
        AT_TCP_SendWindowFree((u8 *)t);
    }
    if ((u32)AT_TCP_RecvWindowCc((u8 *)t) == 0) {
        AT_TCP_RecvWindowFree((u8 *)t);
    }
    AT_TCP_CancelAllTimer((u8 *)t);
    t->m2Msl = 0x78;
}

/* TCP input (BSD tcp_input): checks a segment, finds its connection (or a
 * listener), runs the state machine on it (SYN handling, trimming to the
 * window, RST, ACK processing with fast retransmit and the RTT estimate,
 * window update, urgent data, data delivery and FIN), and answers. */
s32 AT_TCP_Recv(u8 *arg0, u8 *src, u8 *dst) {
    s16 oflags;
    u32 tmp;
    TcpHdr hdr;
    TcpHdr *th;
    TcpInCb *t;
    TcpInCb *c;
    s16 i;
    TcpInCb *nt;
    s16 tiflags;
    u16 tlen;
    u32 iss;
    u8 *optp;
    s32 drop;
    s16 optlen;
    TcpInPkt *m;
    u16 off;
    s32 needoutput;
    s32 todrop;
    s32 acked;
    u32 n;
    u32 win;

    m = (TcpInPkt *)arg0;
    optp = (u8 *)m + 0x18;
    needoutput = 0;
    drop = 0;
    iss = 0;
    m->mLen = m->mLen - m->mHdrLen;
    m->mHdrLen = 0;
    {
        u8 *p = (u8 *)AT_VP_GetVptrLocal(optp + 4);
        AT_memcpy(&hdr.mSrcPort, p, 2);
        AT_memcpy(&hdr.mDstPort, p + 2, 2);
        AT_memcpy(&hdr.mSeq, p + 4, 4);
        AT_memcpy(&hdr.mAck, p + 8, 4);
        AT_memcpy(&hdr.mOffset, p + 0xC, 1);
        AT_memcpy(&hdr.mFlags, p + 0xD, 1);
        AT_memcpy(&hdr.mWindow, p + 0xE, 2);
        AT_memcpy(&hdr.mSum, p + 0x10, 2);
        AT_memcpy(&hdr.mUrgent, p + 0x12, 2);
    }
    th = &hdr;
    tiflags = hdr.mFlags;
    oflags = tiflags;
    off = hdr.mOffset >> 2;
    if (m->mLen < 0x14) {
        return -1;
    }
    if (AT_IP_Chksum(src, dst, 6, m, 0)) {
        goto drop;
    }
    optlen = off - 0x14;
    if (optlen != 0) {
        optp = (u8 *)AT_VP_GetVptrLocal(&m->mCur) + 0x14;
    } else {
        optp = NULL;
    }
    if (off < 0x14) {
        goto drop;
    }
    if ((u16)m->mLen < off) {
        goto drop;
    }
    AT_memcpy(&tmp, &th->mSeq, 4);
    AT_memcpy(&th->mSeq, &tmp, 4);
    AT_memcpy(&tmp, &th->mAck, 4);
    AT_memcpy(&th->mAck, &tmp, 4);
    tlen = m->mLen - off;

findpcb:
    t = NULL;
    for (c = (TcpInCb *)gTcbTable, i = 0; i < lbl_804A2480.mCount; c++, i++) {
        if (c->mUsed != 0 && c->mState != 1 && c->mState != -1 && AT_IP_AddrCmp(c->mLocal, src) == 0 &&
            c->mFport == hdr.mSrcPort && c->mLport == hdr.mDstPort) {
            t = c;
            break;
        }
    }
    if (t == NULL) {
        for (c = (TcpInCb *)gTcbTable, i = 0; i < lbl_804A2480.mCount; c++, i++) {
            if (c->mUsed != 0 && c->mState == 1 && c->mLport == hdr.mDstPort &&
                (AT_IP_AddrCmp(c->mLocal, src) == 0 || AT_IP_IsAnyAddress(c->mLocal) != 0) &&
                (c->mFport == hdr.mSrcPort || c->mFport == 0)) {
                t = c;
                break;
            }
        }
    }
    if (t == NULL) {
        goto dropwithreset;
    }
    if (t->mState == 0) {
        if (t->mTFlags & 0x80) {
            goto drop;
        }
        if (t->mOpts & 4) {
            goto drop;
        }
    }
    if (t->mState != 1) {
        t->mIdle = 0;
        t->mKeep = t->m2D4;
    }
    if (optp != NULL && t->mState != 1) {
        AT_TCP_ParseOpt((u8 *)t, optp, optlen, (u8 *)th);
    }
    t->mRcvWnd = (u16)(t->mRcvAdv - t->mRcvNxt);

    switch (t->mState) {
    case 1: {
        if (tiflags & 4) {
            TNOTIFY(t, 10);
            goto drop;
        }
        if (tiflags & 0x10) {
            goto dropwithreset;
        }
        if (!(tiflags & 2)) {
            goto drop;
        }
        if (AT_IP_IsBroadcast(dst, 0) == 1) {
            goto drop;
        }
        nt = (TcpInCb *)AT_TCP_ComeSynListen((u8 *)t, (u16 *)th, src, dst);
        if (nt == NULL) {
            goto drop;
        }
        if (optp != NULL) {
            AT_TCP_ParseOpt((u8 *)nt, optp, optlen, (u8 *)th);
        }
        if (iss) {
            nt->mIss = iss;
        } else {
            nt->mIss = TIG->mIss;
        }
        TIG->mIss += 0xFA00;
        nt->mIrs = hdr.mSeq;
        nt->mSndUna = nt->mSndNxt = nt->mSndMax = nt->mSndUp = nt->m2F4 = nt->m324 = nt->mIss;
        nt->mRcvAdv = nt->mRcvNxt = nt->mIrs + 1;
        nt->mTFlags |= 1;
        nt->mState = 3;
        nt->mKeep = 0x96;
        TcpInitCwnd(nt);
        nt->m2D0 = t->m2CC;
        t->m2CC = 0;
        AT_API_AcceptNotify(TIDX(t), t->m2C8, TIDX(nt), nt->mLocal, nt->mLport, nt->mFport);
        t = nt;
        goto trimthenstep6;
    }
    case 2: {
        s32 ack = tiflags & 0x10;
        if ((ack && (s32)(hdr.mAck - t->mIss) <= 0) || (s32)(hdr.mAck - t->mSndMax) > 0) {
            TNOTIFY(t, 14);
            goto dropwithreset;
        }
        if (tiflags & 4) {
            TNOTIFY(t, 10);
            if (ack) {
                AT_TCP_Drop((u8 *)t, 1);
            }
            goto drop;
        }
        if (!(tiflags & 2)) {
            goto drop;
        }
        if (ack) {
            t->mSndUna = hdr.mAck;
            t->m2F4 = hdr.mAck;
            if ((s32)(t->mSndNxt - t->mSndUna) < 0) {
                t->mSndNxt = t->mSndUna;
            }
        }
        t->mRexmt = 0;
        t->mIrs = hdr.mSeq;
        t->mRcvAdv = t->mRcvNxt = t->mIrs + 1;
        t->mTFlags |= 1;
        if (ack && (s32)(t->mSndUna - t->mIss) > 0) {
            TNOTIFY(t, 1);
            t->mState = 4;
            t->mMss = AT_TCP_Mss((u8 *)t);
            TcpInitCwnd(t);
            if (t->mRtt) {
                t->mSrtt = t->mRtt << 3;
                t->mRttVar = t->mRtt << 1;
                t->mRxtCur = (t->mSrtt >> 3) + t->mRttVar;
                if (t->mRxtCur < 2) {
                    t->mRxtCur = 2;
                } else if (t->mRxtCur > 0x80) {
                    t->mRxtCur = 0x80;
                }
                t->mRtt = 0;
            }
        } else {
            t->mState = 3;
        }
    trimthenstep6:
        hdr.mSeq++;
        if (tlen > t->mRcvWnd) {
            tlen = t->mRcvWnd;
            tiflags &= ~1;
        }
        t->mSndWl1 = hdr.mSeq - 1;
        t->mRcvUp = hdr.mSeq;
        goto step6;
    }
    }

    todrop = t->mRcvNxt - hdr.mSeq;
    if (todrop > 0) {
        if (tiflags & 2) {
            hdr.mSeq++;
            tiflags &= ~2;
            if (hdr.mUrgent > 1) {
                hdr.mUrgent--;
            } else {
                tiflags &= ~0x20;
            }
            todrop--;
        }
        if (todrop > tlen || (todrop == tlen && !(tiflags & 1))) {
            if (!(tiflags & 1) || tlen != todrop + 1) {
                goto dropafterack;
            }
            tiflags &= ~1;
            todrop = tlen;
            t->mTFlags |= 1;
        }
        drop += todrop;
        hdr.mSeq += todrop;
        tlen -= (u16)todrop;
        if (hdr.mUrgent > (u16)todrop) {
            hdr.mUrgent -= (u16)todrop;
        } else {
            hdr.mUrgent = 0;
            tiflags &= ~0x20;
        }
    }
    todrop = (hdr.mSeq + tlen) - (t->mRcvNxt + t->mRcvWnd);
    if (todrop > 0) {
        if (todrop >= tlen) {
            if ((tiflags & 2) && t->mState == 10 && t->mRecvCount == 0 && (s32)(hdr.mSeq - t->mRcvNxt) > 0) {
                iss = t->mRcvNxt + 0x1F400;
                TNOTIFY(t, 4);
                t->mTFlags |= 0x80;
                AT_TCP_TcbDelete((u8 *)t);
                goto findpcb;
            }
            if (t->mRcvWnd != 0 || hdr.mSeq != t->mRcvNxt) {
                goto dropafterack;
            }
            t->mTFlags |= 1;
        }
        tlen -= (u16)todrop;
        tiflags &= ~9;
    }
    if (tiflags & 4) {
        TNOTIFY(t, 10);
        switch (t->mState) {
        case 3:
        case 4:
        case 5:
        case 6:
        case 9:
            t->mState = 0;
            TNOTIFY(t, 4);
            AT_API_SendNotify(TIDX(t), t->m1FC, -5);
            AT_API_RecvNotify(TIDX(t), t->m200, -5);
            if (AT_TCP_TcbDelete((u8 *)t) != NULL) {
                t->mState = -1;
            }
            goto drop;
        case 7:
        case 8:
        case 10:
            TNOTIFY(t, 4);
            t->mTFlags |= 0x80;
            AT_TCP_TcbDelete((u8 *)t);
            goto drop;
        }
    }
    if (tiflags & 2) {
        goto dropafterack;
    }
    if (!(tiflags & 0x10)) {
        goto drop;
    }
    switch (t->mState) {
    case 3:
        if ((s32)(t->mSndUna - hdr.mAck) > 0 || (s32)(hdr.mAck - t->mSndMax) > 0) {
            goto dropwithreset;
        }
        TNOTIFY(t, 1);
        t->mState = 4;
        t->mMss = AT_TCP_Mss((u8 *)t);
        TcpInitCwnd(t);
        t->mCwnd -= t->mMss;
        t->mSndWl1 = hdr.mSeq - 1;
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
        if ((s32)(hdr.mAck - t->mSndUna) <= 0 && t->mSndUna == t->m2F4) {
            if (tlen == 0 && hdr.mWindow == t->mSndWnd) {
                if (t->mRexmt == 0 || hdr.mAck != t->mSndUna) {
                    t->mDupAcks = 0;
                } else if (++t->mDupAcks == (u8)TIG->mRexmtThresh) {
                    u32 onxt = t->mSndNxt;
                    win = MIN(t->mSndWnd, t->mCwnd) / 2 / t->mMss;
                    if (AT_TCP_SackdIsEmpty((u8 *)t) == 0) {
                        t->m2F4 = t->mSndNxt;
                        t->mDupAcks--;
                        goto newack;
                    }
                    if (win < 2) {
                        win = 2;
                    }
                    t->mSsthresh = win * t->mMss;
                    t->mRexmt = 0;
                    t->mRtt = 0;
                    t->mSndNxt = hdr.mAck;
                    t->mCwnd = t->mMss;
                    AT_TCP_Rawsend((u8 *)t);
                    t->mCwnd = t->mSsthresh + t->mMss * t->mDupAcks;
                    if ((s32)(onxt - t->mSndNxt) > 0) {
                        t->mSndNxt = onxt;
                    }
                    goto drop;
                } else if (t->mDupAcks > (u8)TIG->mRexmtThresh) {
                    t->mCwnd += t->mMss;
                    AT_TCP_Rawsend((u8 *)t);
                    goto drop;
                }
            } else {
                t->mDupAcks = 0;
            }
            break;
        }
    newack:
        if ((s32)(t->mSndUna - t->m2F4) < 0 && (s32)(hdr.mAck - t->m2F4) < 0) {
            if (tlen == 0 && hdr.mWindow <= t->mSndWnd) {
                if (hdr.mAck != t->mSndUna) {
                    acked = hdr.mAck - t->mSndUna;
                    AT_TCP_FreeSendWindow(acked, t);
                    t->mSndWnd -= acked;
                    if (hdr.mWindow > t->mSndWnd) {
                        t->mSndWnd = hdr.mWindow;
                    }
                    t->mSndUna = hdr.mAck;
                }
                if (++t->mDupAcks == (u8)TIG->mRexmtThresh) {
                    win = MIN(t->mSndWnd, t->mCwnd) / 2 / t->mMss;
                    t->m2F0 = t->mSndNxt - t->mSndUna - t->mMss * t->mDupAcks - t->mMss;
                    if (t->m2F0 < 0) {
                        t->m2F0 = 0;
                    }
                    if (win < 2) {
                        win = 2;
                    }
                    t->mSsthresh = win * t->mMss;
                    t->mRexmt = 0;
                    t->mRtt = 0;
                    t->mCwnd = t->m2F0 + t->mMss;
                    AT_TCP_Rawsend((u8 *)t);
                    t->mCwnd = t->mSsthresh;
                    goto drop;
                } else if (t->mDupAcks > (u8)TIG->mRexmtThresh) {
                    t->m2F0 -= t->mMss;
                    AT_TCP_Rawsend((u8 *)t);
                    goto drop;
                }
            } else if (hdr.mWindow > t->mSndWnd) {
                t->mSndWnd = hdr.mWindow;
            } else {
                t->mDupAcks = 0;
            }
            break;
        }
        AT_TCP_SackdClear((u8 *)t);
        t->m2F0 = 0;
        t->m2F4 = hdr.mAck;
        if (t->mDupAcks > TIG->mRexmtThresh && t->mCwnd > t->mSsthresh) {
            t->mCwnd = t->mSsthresh;
        }
        t->mDupAcks = 0;
        if ((s32)(hdr.mAck - t->mSndMax) > 0) {
            goto dropafterack;
        }
        acked = hdr.mAck - t->mSndUna;
        if (t->mRtt && (s32)(hdr.mAck - t->mRtSeq) > 0) {
            if (t->mSrtt != 0) {
                s16 delta = t->mRtt - 1 - (t->mSrtt >> 3);
                if ((t->mSrtt += delta) <= 0) {
                    t->mSrtt = 1;
                }
                if (delta < 0) {
                    delta = -delta;
                }
                delta -= t->mRttVar >> 2;
                if ((t->mRttVar += delta) <= 0) {
                    t->mRttVar = 1;
                }
            } else {
                t->mSrtt = t->mRtt << 3;
                t->mRttVar = t->mRtt << 1;
            }
            t->mRtt = 0;
        }
        if (acked > 0 && t->mRxtShift) {
            t->mRxtShift = 0;
            t->mRxtCur = (t->mSrtt >> 3) + t->mRttVar;
            if (t->mRxtCur < 2) {
                t->mRxtCur = 2;
            } else if (t->mRxtCur > 0x80) {
                t->mRxtCur = 0x80;
            }
        }
        if (hdr.mAck == t->mSndMax) {
            if (t->mRexmt) {
                t->mRexmt = 0;
                t->mRxtShift = 0;
            }
            needoutput = 1;
        } else if (t->mPersist == 0) {
            t->mRexmt = t->mRxtCur;
        }
        if (acked == 0) {
            break;
        }
        {
            u32 cw = t->mCwnd;
            u16 incr = t->mMss;
            if (cw > t->mSsthresh) {
                incr = MAX(incr * incr / cw, 1);
            }
            cw = MIN((s32)(cw + incr), 0xFFFF);
            t->mCwnd = (u16)cw;
        }
        n = AT_TCP_SendWindowCc((u8 *)t);
        if (acked > (s32)n) {
            acked = 1;
        } else {
            n = acked;
            acked = 0;
        }
        AT_TCP_FreeSendWindow(n, t);
        t->mSndWnd -= (u16)n;
        t->mSndUna = hdr.mAck;
        if ((s32)(t->mSndNxt - t->mSndUna) < 0) {
            t->mSndNxt = t->mSndUna;
        }
        switch (t->mState) {
        case 6:
            if (acked) {
                if (t->mOpts & 4) {
                    t->m2Msl = TIG->m2Msl;
                }
                t->mState = 9;
            }
            break;
        case 7:
            if (acked) {
                TcpTimeWait(t);
            }
            break;
        case 8:
            if (acked) {
                TNOTIFY(t, 4);
                AT_TCP_TcbDelete((u8 *)t);
                goto drop;
            }
            break;
        case 10:
            t->m2Msl = 0x78;
            goto dropafterack;
        }
        break;
    }
    goto step6;

step6:
    if ((tiflags & 0x10) &&
        ((s32)(t->mSndWl1 - hdr.mSeq) < 0 ||
         (t->mSndWl1 == hdr.mSeq && ((s32)(t->mSndWl2 - hdr.mAck) < 0 || (t->mSndWl2 == hdr.mAck && hdr.mWindow > t->mSndWnd))))) {
        t->mSndWnd = hdr.mWindow;
        t->mSndWl1 = hdr.mSeq;
        t->mSndWl2 = hdr.mAck;
        if (t->mSndWnd > t->mMaxSndWnd) {
            t->mMaxSndWnd = t->mSndWnd;
        }
        needoutput = 1;
    }
    if ((tiflags & 0x20) && hdr.mUrgent != 0 && !(t->mTFlags & 8)) {
        if ((u32)(hdr.mUrgent + AT_TCP_RecvWindowSpace((u8 *)t)) > 0x10000) {
            hdr.mUrgent = 0;
            tiflags &= ~0x20;
        } else if ((s32)(hdr.mSeq + hdr.mUrgent - t->mRcvUp) > 0) {
            t->mRcvUp = hdr.mSeq + hdr.mUrgent;
        }
    } else if (t->mRcvNxt != t->mRcvUp) {
        t->mRcvUp = t->mRcvNxt;
    }
    if ((tlen != 0 || (tiflags & 1)) && !(t->mTFlags & 8)) {
        if (hdr.mSeq == t->mRcvNxt && (t->mState == 4 || (t->mOpts & 0xC))) {
            tiflags = oflags & 1;
            t->mRcvNxt += tlen;
            if (!(t->mOpts & 4)) {
                AT_TCP_PutRecvWindow(m, (u16)(off + drop), t);
            }
            if (t->m53C == 0) {
                if (t->m538 == 0) {
                    t->m538 = TIG->mA0 / 100;
                }
            } else {
                t->mTFlags |= 1;
            }
        } else {
            if ((s32)(hdr.mSeq - t->mRcvNxt) > 0) {
                AT_TCP_PutRecvWindowDisorder(m, (u16)(off + drop), t, th);
            }
            tiflags &= ~1;
            t->mTFlags |= 1;
        }
    } else {
        tiflags &= ~1;
    }
    if (tiflags & 1) {
        TNOTIFY(t, 2);
        if (!(t->mTFlags & 8)) {
            AT_TCP_FinNotify(t);
            t->mTFlags |= 1;
            t->mRcvNxt++;
        }
        t->mTFlags |= 8;
        switch (t->mState) {
        case 3:
        case 4:
            t->mState = 5;
            break;
        case 6:
            t->mState = 7;
            break;
        case 9:
            TcpTimeWait(t);
            break;
        case 10:
            t->m2Msl = 0x78;
            break;
        }
    }
    if (needoutput || (t->mTFlags & 1)) {
        AT_TCP_Rawsend((u8 *)t);
    }
    return 0;

dropafterack:
    if (tiflags & 4) {
        goto drop;
    }
    t->mTFlags |= 1;
    AT_TCP_Rawsend((u8 *)t);
    return 0;

dropwithreset:
    if (tiflags & 4) {
        goto drop;
    }
    if (AT_IP_IsBroadcast(dst, 0) == 1) {
        goto drop;
    }
    if (tiflags & 0x10) {
        if (AT_TCP_SendDirect(src, dst, hdr.mDstPort, hdr.mSrcPort, hdr.mAck, 0, 4) < 0) {
            return -1;
        }
    } else {
        if (tiflags & 2) {
            tlen++;
        }
        if (AT_TCP_SendDirect(src, dst, hdr.mDstPort, hdr.mSrcPort, 0, hdr.mSeq + tlen, 0x14) < 0) {
            return -1;
        }
    }
    return 0;

drop:
    return 0;
}



s32 AT_TCP_ParseOpt(u8 *arg0, u8 *arg1, s16 arg2, u8 *arg3) {
    u16 sp1C;
    u16 sp18;
    s16 var_r27;
    s16 var_r29;
    s32 temp_r30;
    s32 temp_r3_2;
    s32 var_r26;
    u16 var_r4;
    u8 temp_r0;
    u8 temp_r3;
    u8 var_r28;
    u8 *temp_r31;
    u8 *var_r20;
    u8 *var_r23;
    u8 *var_r25;

    temp_r31 = ((u8*)&lbl_804A2480) + 0x78;
    var_r23 = arg1;
    var_r29 = 0;
loop_27:
    if (var_r29 < arg2) {
        temp_r0 = FIELD(var_r23, u8 *, 0);
        if (temp_r0 != 0) {
            if (temp_r0 == 1) {
                var_r28 = 1;
            } else {
                var_r28 = FIELD(var_r23, u8 *, 1);
                switch ((s32) temp_r0) {            /* irregular */
                case 2:
                    if ((var_r28 == 4) && (FIELD(arg3, u8 *, 0xD) & 2)) {
                        AT_memcpy(&sp1C, var_r23 + 2, 2);
                        FIELD(arg0, u16 *, 0x266) = sp1C;
                    }
                    break;
                case 4:
                    if (var_r28 == 2) {
                        temp_r3 = FIELD(arg0, u8 *, 0x2E8);
                        if (temp_r3 & 1) {
                            FIELD(arg0, u8 *, 0x2E8) = (u8) (temp_r3 | 2);
                        }
                    }
                    break;
                case 5:
                    var_r26 = FIELD(arg0, s32 *, 0x208);
                    if ((((var_r28 - 2) % 8) == 0) && (var_r28 <= 0x22U) && (var_r28 >= 0xAU)) {
                        var_r20 = temp_r31;
                        var_r25 = var_r23 + 2;
                        temp_r30 = (s32) (var_r28 - 2) / 8;
                        var_r27 = 0;
loop_23:
                        if (var_r27 < temp_r30) {
                            AT_memcpy(&sp18, var_r25, 4);
                            FIELD(var_r20, s32 *, 0) = (s32) sp18;
                            AT_memcpy(&sp18, var_r25 + 4, 4);
                            var_r25 += 8;
                            FIELD(var_r20, s32 *, 4) = (s32) sp18;
                            temp_r3_2 = FIELD(var_r20, s32 *, 4);
                            if ((temp_r3_2 - var_r26) > 0) {
                                var_r26 = temp_r3_2;
                            }
                            var_r20 += 8;
                            var_r27 += 1;
                            goto loop_23;
                        }
                        AT_TCP_SackdUpdate(arg0, arg3, temp_r31, (s16) temp_r30);
                        if (AT_TCP_SackdCheckSndMax(arg0, var_r26) != 0) {
                            FIELD(arg0, s32 *, 0x328) = (s32) FIELD(arg0, s32 *, 0x208);
                        }
                    }
                    break;
                }
            }
            var_r29 += var_r28;
            var_r23 += var_r28;
            goto loop_27;
        }
    }
    var_r4 = FIELD(arg0, u16 *, 0x266);
    if ((s32) var_r4 < AT_TCP_Mss(arg0)) {

    } else {
        var_r4 = (u16) AT_TCP_Mss(arg0);
    }
    FIELD(arg0, u16 *, 0x264) = var_r4;
    return 0;
}
