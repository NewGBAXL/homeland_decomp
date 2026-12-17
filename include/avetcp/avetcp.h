/* AVE-TCP 1.27 (main.dol, 0x80071F20-0x800A5970): shared structures and
 * helpers, worked out from the code (no public source). */
#ifndef AVETCP_AVETCP_H
#define AVETCP_AVETCP_H

#include "types.h"

/* A position in a buffer (8 bytes): kinds 1, 3 and 4 hold a plain address,
 * kind 2 a packet-buffer handle (buffer << 24 | segment << 16 | offset). */
typedef struct BufCursor {
    /* 0x0 */ u32 mAddr;
    /* 0x4 */ u8 mKind;
    /* 0x5 */ u8 unk5[3];
} BufCursor;

/* A packet buffer (0x3C bytes): its data and its segments' offsets. */
typedef struct PktBuf {
    /* 0x00 */ u32 mBase;
    /* 0x04 */ u8 unk4[0xE - 0x4];
    /* 0x0E */ struct {
        u16 mOffset;
        u8 unk2[4];
    } mSegs[1];
} PktBuf;

typedef struct PktTable {
    /* 0x0 */ s16 mCount;
    /* 0x2 */ s16 mBufSize; /* each buffer's bytes */
    /* 0x4 */ u8* mBufs;    /* PktBuf[mCount + 1], 0x3C bytes each */
    /* 0x8 */ u32 mPool;    /* the buffers' memory */
} PktTable;

extern PktTable AT_MpParam[]; /* the packet buffers */
#define gPktTable (AT_MpParam[0])

/* A list of buffer pieces (a length and a cursor each, 0xC bytes): the
 * 0x9C-byte work slots of vptr (up to 12 pieces). */
typedef struct IoVec {
    /* 0x0 */ s16 mLen;
    /* 0x2 */ u8 unk2[2];
    /* 0x4 */ BufCursor mCur;
} IoVec;

typedef struct IoList {
    /* 0x0 */ u32 unk0;
    /* 0x4 */ s32 mCount;
    /* 0x8 */ u32 unk8;
    /* 0xC */ IoVec mVecs[1];
} IoList;

/* A blocking call's state in a connection (8 bytes): busy (1), the caller
 * sleeps (2), done (4), called back synchronously (8). */
typedef struct TcbWait {
    /* 0x0 */ u8 mFlags;
    /* 0x1 */ u8 mCount;
    /* 0x2 */ s16 mResult;
    /* 0x4 */ s32 mQueue; /* the sleeping thread's queue */
} TcbWait;

/* A TCP connection (0x55C bytes); the table's base pointer is
 * AT_TcpParam, a connection's number is its index. */
/* A byte range [start, end) of the sequence space. */
typedef struct TcbRange {
    u32 mStart;
    u32 mEnd;
} TcbRange;

/* A segment being timed: sent up to mSeq at mTime, ending at mEnd. */
typedef struct TcbTimed {
    u32 mSeq;
    s32 mTime;
    u32 mEnd;
    u32 mC;
} TcbTimed;

typedef struct Tcb {
    /* 0x000 */ u8 unk0[4];
    /* 0x004 */ u16 mUsed;           /* 1: the slot is in use */
    /* 0x006 */ s16 mState;
    /* 0x008 */ u8 unk8[3];
    /* 0x00B */ u8 mFlags;
    /* 0x00C */ u8 mForce;           /* send even into a closed window */
    /* 0x00D */ u8 mDupAcks;
    /* 0x00E */ u8 unkE[2];
    /* 0x010 */ BufCursor mSendBuf;  /* the send ring's start */
    /* 0x018 */ u8 unk18[8];
    /* 0x020 */ u32 mSendCount;      /* bytes waiting in the send ring */
    /* 0x024 */ u32 mSendRead;       /* the read offset in the send ring */
    /* 0x028 */ u32 mSendWrite;      /* the write offset in the send ring */
    /* 0x02C */ s16 mSegFirstLen;    /* the first segment's length */
    /* 0x02E */ u8 unk2E[2];
    /* 0x030 */ u32 mSegCount;       /* user segments queued after the ring */
    /* 0x034 */ u32 mSegBytes;
    /* 0x038 */ IoVec mSegs[12];
    /* 0x0C8 */ BufCursor mRecvBuf;  /* the receive ring's start */
    /* 0x0D0 */ u8 unkD0[8];
    /* 0x0D8 */ u32 mRecvCount;      /* bytes waiting in the ring */
    /* 0x0DC */ u32 mRecvRead;       /* the read offset in the ring */
    /* 0x0E0 */ u32 mRecvWrite;      /* the write offset in the ring */
    /* 0x0E4 */ u32 mUserPos;        /* where the next bytes go (8 bytes */
    /* 0x0E8 */ u8 mBusy;            /*  copied as a BufCursor with it) */
    /* 0x0E9 */ u8 unkE9[3];
    /* 0x0EC */ u32 mUserLen;        /* bytes asked for */
    /* 0x0F0 */ u32 mUserGot;        /* bytes given this round */
    /* 0x0F4 */ s32 mOooBytes;        /* bytes held out of order */
    /* 0x0F8 */ s16 mOooCount;        /* ranges held */
    /* 0x0FA */ s16 mOooLast;         /* the range added last (-1: none) */
    /* 0x0FC */ TcbRange mOoo[32];   /* the out-of-order ranges (start, end) */
    /* 0x1FC */ s32 m1FC;
    /* 0x200 */ s32 mUserArg;        /* the receive callback's argument */
    /* 0x204 */ u8 mFlags2;
    /* 0x205 */ u8 unk205[3];
    /* The BSD tcpcb fields (names as in tcprecv.c's TcpInCb). */
    /* 0x208 */ u32 mSndUna;
    /* 0x20C */ u32 mSndNxt;
    /* 0x210 */ u32 mSndUp;
    /* 0x214 */ u32 mSndWl1;
    /* 0x218 */ u32 mSndWl2;
    /* 0x21C */ u32 mIss;
    /* 0x220 */ u32 mSndWnd;
    /* 0x224 */ u32 mRcvWnd;
    /* 0x228 */ u32 mRcvNext;         /* the next sequence number expected */
    /* 0x22C */ u32 mRcvUp;
    /* 0x230 */ u32 mIrs;
    /* 0x234 */ u32 mRcvAdv;
    /* 0x238 */ s32 mNow;             /* the connection's clock */
    /* 0x23C */ u32 mCwnd;
    /* 0x240 */ u32 mSsthresh;
    /* 0x244 */ s16 mIdle;            /* slow ticks since the last segment */
    /* 0x246 */ s16 mRttTicks;        /* slow ticks the timed segment took */
    /* 0x248 */ u32 mRtSeq;
    /* 0x24C */ s16 mSrtt;            /* smoothed rtt, << 3 */
    /* 0x24E */ s16 mRttVar;          /* rtt variance, << 2 */
    /* 0x250 */ u32 mMaxSndWnd;
    /* 0x254 */ u16 mRxtCur;          /* the current retransmit timeout */
    /* 0x256 */ u8 unk256[2];
    /* 0x258 */ u32 mRxtShift;        /* retransmits so far (backoff index) */
    /* 0x25C */ s16 mTimers[4];       /* slow ticks left: rexmt, persist, keep, 2msl */
    /* 0x264 */ u16 mMaxSeg;         /* largest segment to send (option 0x2010) */
    /* 0x266 */ u16 mPeerMss;         /* the MSS the peer offered (536 if none) */
    /* 0x268 */ u16 mLocalPort;
    /* 0x26A */ u16 mRemotePort;
    /* 0x26C */ u8 unk26C[0x27C - 0x26C];
    /* 0x27C */ u8 mRemoteAddr[0x14];
    /* 0x290 */ u8 mLocalAddr[0x14];
    /* 0x2A4 */ TcbWait mRecvWait;
    /* 0x2AC */ TcbWait mCloseWait;
    /* 0x2B4 */ TcbWait mSendWait;
    /* 0x2BC */ TcbWait mAcceptWait;
    /* 0x2C4 */ s16 mBacklog;         /* listening: most connections to queue */
    /* 0x2C6 */ s16 mQueued;          /* listening: connections queued */
    /* 0x2C8 */ s32 m2C8;
    /* 0x2CC */ u8 unk2CC[4];
    /* 0x2D0 */ s32 m2D0;
    /* 0x2D4 */ s16 mKeepTime;        /* keep-alive time (option 8), slow ticks */
    /* 0x2D6 */ u8 unk2D6[0x2E8 - 0x2D6];
    /* 0x2E8 */ u8 mSackFlags;        /* 1: we offer SACK (option 0x2002), 2: the peer agreed */
    /* 0x2E9 */ u8 unk2E9[3];
    /* 0x2EC */ s32 mSentBytes;       /* bytes sent and not yet timed */
    /* 0x2F0 */ u8 unk2F0[0x2F8 - 0x2F0];
    /* 0x2F8 */ TcbRange mSack[5];   /* the SACK blocks to report, newest first */
    /* 0x320 */ s16 mTimedCount;      /* the last timed segment */
    /* 0x322 */ u8 unk322[6];
    /* 0x328 */ TcbTimed mTimed[4];  /* the segments being timed */
    /* 0x368 */ u8 unk368[0x530 - 0x368];
    /* 0x530 */ u32 mSendSize;       /* the send ring's size */
    /* 0x534 */ u32 mRecvSize;       /* the receive ring's size */
    /* 0x538 */ s16 mAckTimer;     /* fast ticks to the delayed ACK (0: none) */
    /* 0x53A */ u8 unk53A[2];
    /* 0x53C */ u32 m53C;
    /* 0x540 */ u8 unk540[4];
    /* 0x544 */ u32 mRecvTimeout; /* in ms */
    /* 0x548 */ u32 mSendTimeout;
    /* 0x54C */ u32 mAcceptTimeout;
    /* 0x550 */ u32 mRecvTicks;   /* the timeouts in 100 ms ticks */
    /* 0x554 */ u32 mSendTicks;
    /* 0x558 */ u32 mAcceptTicks;
} Tcb;

/* The TCP state (in .bss): the connection table first, then the table's
 * size and the settings and counters the TCP files (tcp.c etc.) use. */
typedef struct TcpState {
    /* 0x00 */ Tcb* mTable;
    /* 0x04 */ s16 mCount;
    /* 0x06 */ s16 mNext;    /* where the next free-entry search starts */
    /* 0x08 */ u8 unk8[0x10];
    /* 0x18 */ s32 mIss;     /* the next initial sequence number */
    /* 0x1C */ u8 unk1C[4];
    /* 0x20 */ s16 m20;
    /* 0x22 */ u8 unk22[2];
    /* 0x24 */ s16 m24;
    /* 0x26 */ u8 unk26[0xA8 - 0x26];
} TcpState;

extern TcpState AT_TcpParam;
#define gTcbTable (AT_TcpParam.mTable)

#define TCB_INDEX(t) ((s16)((t) - gTcbTable))

/* Clamps a timer value into [lo, hi] (BSD's TCPT_RANGESET). */
#define TCPT_RANGESET(tv, value, lo, hi)                                     \
    do {                                                                     \
        (tv) = (value);                                                      \
        if ((tv) < (lo)) {                                                   \
            (tv) = (lo);                                                     \
        } else if ((tv) > (hi)) {                                            \
            (tv) = (hi);                                                     \
        }                                                                    \
    } while (0)


void AT_memcpy(void* dst, const void* src, u32 size); /* copies bytes */
void AT_VP_IncVptr(BufCursor* c, u32 n);                 /* advances a cursor */
void AT_VP_Vmemcpy(); /* copies between cursors */


/* An address (0x14 bytes: its family, 4 or 6, then the address). */
typedef struct AveAddr {
    /* 0x00 */ u32 mFamily;
    /* 0x04 */ u8 mAddr[0x10];
} AveAddr;

/* A piece of the caller's data. */
typedef struct UserPiece {
    /* 0x0 */ s16 mLen;
    /* 0x4 */ u32 mAddr;
} UserPiece;

typedef struct RecvInfo {
    /* 0x00 */ s16 mHandle;
    /* 0x02 */ s16 mLen;
    /* 0x04 */ u32 m4; /* the buffer the callback gives */
    /* 0x08 */ s32 m8;
    /* 0x0C */ s32 mC;
} RecvInfo;

typedef s16 (*RecvCallback)(s32 query, RecvInfo* info);

/* What a UDP receive callback is given. */
typedef struct UdpRecvInfo {
    /* 0x00 */ s16 mHandle;
    /* 0x02 */ s16 mLen;
    /* 0x04 */ s32 m4;
    /* 0x08 */ AveAddr mFrom;
    /* 0x1C */ AveAddr mTo;
    /* 0x30 */ s16 mPort;
} UdpRecvInfo;

/* A PPPoE session's settings, as given to open (0x200 bytes): the AC name
 * at 0, the service name at 0x100 (NUL-terminated strings). */
typedef struct PppoeConfig {
    /* 0x000 */ u8 mAcName[0x100];
    /* 0x100 */ u8 mService[0x100];
} PppoeConfig;

#define PPPOE_AC_NAME(s) ((s)->mConfig.mAcName)
#define PPPOE_SERVICE(s) ((s)->mConfig.mService)

/* A PPPoE session (0xE18 bytes): pppoe_2.c (sessions) and pppoe.c
 * (discovery). */
typedef struct PppoeSession {
    /* 0x000 */ s16 mState;   /* -1 free, 0 PADI, 1 PADO wait, 2 PADR, 3 PADS wait,
                                 4 open, 5 closing, 6 closed by the peer */
    /* 0x002 */ u16 mId;      /* the PPPoE session ID */
    /* 0x004 */ s16 m4;       /* why it closed */
    /* 0x006 */ s16 m6;
    /* 0x008 */ s16 mRetries;
    /* 0x00A */ u8 unkA[2];
    /* 0x00C */ s32 mTimeout;
    /* 0x010 */ s32 mStart;
    /* 0x014 */ u8 mMac[6];
    /* 0x01A */ u8 m1A[6];
    /* 0x020 */ u16 mServiceOk; /* the offer's service name matched */
    /* 0x022 */ u16 mAcNameOk;  /* the offer's AC name matched */
    /* 0x024 */ u8* mPeerMac;
    /* 0x028 */ u8* m28;        /* the AC cookie tag (0x104) */
    /* 0x02C */ u16 m2C;
    /* 0x02E */ u8 unk2E[2];
    /* 0x030 */ u8* m30;        /* the relay session ID tag (0x110) */
    /* 0x034 */ u16 m34;
    /* 0x036 */ u8 mCookie[8];
    /* 0x03E */ PppoeConfig mConfig;
    /* 0x23E */ u8 mFrame[0x828 - 0x23E]; /* the frame being sent */
    /* 0x828 */ u16 mFrameLen;
    /* 0x82A */ u8 mRx[0xE14 - 0x82A];    /* the last discovery frame received */
    /* 0xE14 */ u16 mRxLen;
    /* 0xE16 */ u8 unkE16[2];
} PppoeSession;

#endif
