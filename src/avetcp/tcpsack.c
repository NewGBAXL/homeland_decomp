/* AVE-TCP: the IP and TCP core (tcpsack; see docs/avetcp.md). IP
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

/* The TCP globals tcp_output reads (AT_TcpParam). */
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

/* The globals tcp_input reads (AT_TcpParam). */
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
#define TIG ((TcpInGlob *)&AT_TcpParam)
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
    if (AT_TCP_RecvWindowCc((u8 *)t) == 0) {
        AT_TCP_RecvWindowFree((u8 *)t);
    }
    AT_TCP_CancelAllTimer((u8 *)t);
    t->m2Msl = 0x78;
}

/* The timed-segment list as AT_TCP_SackdInsert sees it: up to 32 entries at 0x330. */
/* The SACK scoreboard: the blocks the peer has reported, in order. Each
 * has its range, how far its following hole has been resent (mRxmit) and
 * when. The three words before the blocks are the same record for the
 * cumulatively acknowledged data, so mEnts[i - 1] reaches them for i == 0. */
typedef struct SackBlk {
    u32 mStart;
    u32 mEnd;
    u32 mRxmit;
    s32 mTime;
} SackBlk;

typedef struct TcbTimedTab {
    u8 pad[0x320];
    s16 mCount;                /* 0x320: the last block (-1: none) */
    u8 pad322[2];
    u32 mAckEnd;               /* 0x324: acknowledged up to here */
    u32 mAckRxmit;             /* 0x328 */
    s32 mAckTime;              /* 0x32C */
    SackBlk mEnts[32];         /* 0x330 */
} TcbTimedTab;

void AT_TCP_SackdInsert(u8 *arg0, s16 pos, s32 seq, s32 end) {
    TcbTimedTab *t = (TcbTimedTab *)arg0;
    s16 i;

    if (pos >= 0 && pos <= t->mCount + 1 && pos <= 0x1F) {
        if (t->mCount >= 0x1F) {
            t->mCount = 0x1E;
        }
        for (i = t->mCount; i >= pos; i--) {
            t->mEnts[i + 1] = t->mEnts[i];
        }
        t->mEnts[pos].mStart = seq;
        t->mEnts[pos].mEnd = end;
        t->mEnts[pos].mRxmit = end;
        t->mEnts[pos].mTime = ((Tcb *)arg0)->mNow;
        t->mCount++;
    }
}



s16 AT_TCP_SackdIsEmpty(u8 *arg0) {
    if ((s16) FIELD(arg0, s16 *, 0x320) == -1) {
        return 1;
    }
    return 0;
}



void AT_TCP_SackdClear(u8 *arg0) {
    FIELD(arg0, s16 *, 0x320) = -1;
    FIELD(arg0, s32 *, 0x328) = (s32) FIELD(arg0, s32 *, 0x324);
}



void AT_TCP_SackdMarkRetran(u8 *arg0, s32 arg1, s32 arg2) {
    Tcb *t;
    TcbTimed *e;
    TcbTimed *p;
    s16 i;

    t = (Tcb *) arg0;
    t->mSentBytes += arg2 - arg1;
    e = t->mTimed;
    p = t->mTimed;
    for (i = 0; i <= t->mTimedCount; i++) {
        if ((s32) (arg1 - e->mEnd) < 0) {
            if (i == 0) {
                if ((s32) (arg2 - e->mEnd) <= 0) {
                    if ((s32) (arg2 - t->mTimed[0].mSeq) < 0) {
                        return;
                    }
                    t->mTimed[0].mSeq = arg2;
                    t->mTimed[0].mTime = t->mNow;
                    return;
                }
                t->mTimed[0].mSeq = e->mEnd;
                t->mTimed[0].mTime = t->mNow;
            } else {
                if ((s32) (arg2 - e->mEnd) <= 0) {
                    if ((s32) (arg2 - t->mTimed[i].mSeq) < 0) {
                        return;
                    }
                    t->mTimed[i].mSeq = arg2;
                    t->mTimed[i].mTime = t->mNow;
                    return;
                }
                p->mSeq = e->mEnd;
                p->mTime = t->mNow;
            }
        }
        e++;
        p++;
    }
}



/* Finds the first timed segment not yet acknowledged in full: its range
 * into *start and *end, and its length back (0 if there is none). */
s32 AT_TCP_SackdGetNextRetran(Tcb *t, s32 *start, s32 *end) {
    s16 last = t->mTimedCount;
    s16 i;

    if (last == -1) {
        *end = 0;
        *start = 0;
        return 0;
    }
    if ((s32)(t->mTimed[0].mSeq - t->mTimed[0].mEnd) < 0) {
        *start = t->mTimed[0].mSeq;
        *end = t->mTimed[0].mEnd;
        return *end - *start;
    }
    for (i = 0; i < last; i++) {
        if ((s32)(t->mTimed[i + 1].mSeq - t->mTimed[i + 1].mEnd) < 0) {
            *start = t->mTimed[i + 1].mSeq;
            *end = t->mTimed[i + 1].mEnd;
            return *end - *start;
        }
    }
    *end = 0;
    *start = 0;
    return 0;
}



s16 AT_TCP_SackdCheckSndMax(u8 *arg0, s32 now) {
    s16 count;
    s16 i;

    count = *(s16 *)(arg0 + 0x320);
    if (count == -1) {
        return 0;
    }
    if ((*(s32 *)(arg0 + 0x32C) - now) < 0) {
        return 1;
    }
    for (i = 0; i < count; i++) {
        if ((*(s32 *)(arg0 + 0x33C) - now) < 0) {
            return 1;
        }
        arg0 += 0x10;
    }
    return 0;
}



/* Drops block k from the scoreboard. */
static inline void SackDelete(TcbTimedTab *b, s16 k) {
    s16 i;

    if (b->mCount >= 0 && k >= 0 && k <= b->mCount) {
        for (i = k; i < b->mCount; i++) {
            b->mEnts[i] = b->mEnts[i + 1];
        }
        b->mCount--;
    }
}

/* Updates the scoreboard from a segment's acknowledgement (arg1) and its
 * count SACK blocks: drops what is now acknowledged, then adds or merges
 * each block, taking newly covered bytes off mSentBytes.
 * NONMATCHING (93%): in the block search the original reloads r->mStart
 * and r->mEnd on each pass. MWCC keeps the values loaded at the top here,
 * with or without the start/end locals, and also with the search as an
 * inline. arg0 gets r27, not r31. */
void AT_TCP_SackdUpdate(u8 *arg0, u8 *arg1, u8 *arg2, s16 count) {
    Tcb *t = (Tcb *)arg0;
    TcbTimedTab *b = (TcbTimedTab *)arg0;
    TcpHdr *h = (TcpHdr *)arg1;
    TcbRange *r;
    u32 start;
    u32 end;
    s16 last;
    s16 n;
    s16 i;
    s16 j;

    if ((s32)(h->mAck - b->mAckEnd) > 0) {
        for (;;) {
            if (b->mCount < 0) {
                break;
            }
            if ((s32)(h->mAck - b->mAckRxmit) > 0) {
                t->mSentBytes -= b->mAckRxmit - b->mAckEnd;
                b->mAckRxmit = h->mAck;
                if (t->mSentBytes < 0) {
                    t->mSentBytes = 0;
                }
            } else {
                t->mSentBytes -= h->mAck - b->mAckEnd;
                if (t->mSentBytes < 0) {
                    t->mSentBytes = 0;
                }
            }
            if ((s32)(h->mAck - b->mEnts[0].mEnd) >= 0) {
                /* the first block is acknowledged now */
                b->mAckRxmit = b->mEnts[0].mRxmit;
                b->mAckTime = b->mEnts[0].mTime;
                b->mAckEnd = b->mEnts[0].mEnd;
                SackDelete(b, 0);
                continue;
            }
            if ((s32)(h->mAck - b->mEnts[0].mStart) >= 0) {
                b->mCount = -1;
                b->mAckRxmit = b->mAckEnd;
            }
            break;
        }
        b->mAckEnd = h->mAck;
    }

    for (r = (TcbRange *)arg2, n = 0; n < count; n++, r++) {
        end = r->mEnd;
        start = r->mStart;
        if ((s32)(start - end) >= 0) {
            continue;
        }
        if ((last = b->mCount) == -1) {
            b->mAckRxmit = h->mAck;
            b->mAckTime = t->mNow;
            AT_TCP_SackdInsert(arg0, 0, r->mStart, r->mEnd);
            continue;
        }
        if ((s32)(end - b->mAckEnd) <= 0) {
            continue;
        }
        if ((s32)(start - b->mAckEnd) <= 0) {
            b->mCount = -1;
            b->mAckRxmit = b->mAckEnd;
            continue;
        }
        if ((s32)(start - b->mEnts[0].mStart) <= 0) {
            if ((s32)(start - b->mAckRxmit) < 0) {
                t->mSentBytes -= b->mAckRxmit - start;
                b->mAckRxmit = r->mStart;
                if (t->mSentBytes < 0) {
                    t->mSentBytes = 0;
                }
            }
            AT_TCP_SackdInsert(arg0, 0, r->mStart, r->mEnd);
            i = 0;
        } else {
            for (i = 1; i <= last; i++) {
                if ((s32)(r->mStart - b->mEnts[i].mStart) > 0) {
                    continue;
                }
                if ((s32)(r->mStart - b->mEnts[i - 1].mEnd) < 0) {
                    /* it overlaps the block before */
                    if ((s32)(r->mEnd - b->mEnts[i - 1].mEnd) < 0) {
                        continue;
                    }
                    if ((s32)(end - b->mEnts[i - 1].mRxmit) > 0) {
                        t->mSentBytes -= b->mEnts[i - 1].mRxmit - b->mEnts[i - 1].mEnd;
                        b->mEnts[i - 1].mEnd = r->mEnd;
                        b->mEnts[i - 1].mRxmit = r->mEnd;
                        if (t->mSentBytes < 0) {
                            t->mSentBytes = 0;
                        }
                    } else {
                        t->mSentBytes -= end - b->mEnts[i - 1].mEnd;
                        b->mEnts[i - 1].mEnd = r->mEnd;
                        if (t->mSentBytes < 0) {
                            t->mSentBytes = 0;
                        }
                    }
                    i--;
                } else {
                    if ((s32)(start - b->mEnts[i - 1].mRxmit) < 0) {
                        t->mSentBytes -= b->mEnts[i - 1].mRxmit - start;
                        b->mEnts[i - 1].mRxmit = r->mStart;
                        if (t->mSentBytes < 0) {
                            t->mSentBytes = 0;
                        }
                    }
                    AT_TCP_SackdInsert(arg0, i, r->mStart, r->mEnd);
                }
                break;
            }
            if (i == b->mCount + 1) {
                AT_TCP_SackdInsert(arg0, i, r->mStart, r->mEnd);
                continue;
            }
        }

        /* merge the blocks after block i that it now reaches */
        for (j = i + 1; j <= b->mCount && (s32)(b->mEnts[i].mEnd - b->mEnts[i + 1].mStart) >= 0;) {
            if ((s32)(b->mEnts[i].mEnd - b->mEnts[i + 1].mEnd) >= 0) {
                if ((s32)(b->mEnts[i + 1].mRxmit - b->mEnts[i].mEnd) > 0) {
                    t->mSentBytes -= b->mEnts[i].mEnd - b->mEnts[i + 1].mEnd;
                    b->mEnts[i].mRxmit = b->mEnts[i + 1].mRxmit;
                    SackDelete(b, j);
                    if (t->mSentBytes < 0) {
                        t->mSentBytes = 0;
                    }
                } else {
                    t->mSentBytes -= b->mEnts[i + 1].mRxmit - b->mEnts[i + 1].mEnd;
                    SackDelete(b, j);
                    if (t->mSentBytes < 0) {
                        t->mSentBytes = 0;
                    }
                }
            } else {
                b->mEnts[i].mEnd = b->mEnts[i + 1].mEnd;
                b->mEnts[i].mRxmit = b->mEnts[i + 1].mRxmit;
                SackDelete(b, j);
            }
        }
    }
}
