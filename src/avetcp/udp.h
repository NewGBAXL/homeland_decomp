#ifndef AVETCP_UDP_H
#define AVETCP_UDP_H

#include "avetcp/avetcp.h"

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

/* The UDP layer's state (AT_UdpParam). */
typedef struct UdpState {
    /* 0x0 */ s16 mCount;
    /* 0x2 */ u16 mNextPort;
    /* 0x4 */ u16 mMaxPort;
    /* 0x6 */ u16 mMinPort;
    /* 0x8 */ Ucb* mUcbs;
} UdpState;

extern UdpState AT_UdpParam;

#endif
