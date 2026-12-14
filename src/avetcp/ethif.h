#ifndef AVETCP_ETHIF_H
#define AVETCP_ETHIF_H

#include "avetcp/avetcp.h"

typedef struct {
    u8 unk0[0x20];
} OSMessageQueue;

/* A frame's descriptor (from the frame buffer pool). */
typedef struct EtherDesc {
    /* 0x00 */ u8 unk0[4];
    /* 0x04 */ s32 mLen;
    /* 0x08 */ u8 unk8[0x18 - 0x8];
    /* 0x18 */ u8* mFrame;
} EtherDesc;

/* A joined multicast address (8 bytes). */
typedef struct EtherMulti {
    /* 0x0 */ s16 mRefs;
    /* 0x2 */ u8 mAddr[6];
} EtherMulti;

/* A registered protocol (4 bytes): its kind (1 IP, 2 PPPoE discovery) and
 * ethertype. */
typedef struct EtherProto {
    /* 0x0 */ u16 mKind;
    /* 0x2 */ u16 mType;
} EtherProto;

/* The interface (0x56 bytes). */
typedef struct EtherIf {
    /* 0x00 */ u8 mMac[6];
    /* 0x06 */ EtherMulti mMulti[6];
    /* 0x36 */ s16 mProtoCount;
    /* 0x38 */ EtherProto mProtos[5];
    /* 0x4C */ u16 mTypes[5]; /* given to ETHSetProtoType */
} EtherIf;

/* The send, receive and send-done queues, and the interface. */
typedef struct EtherQueues {
    /* 0x0000 */ OSMessageQueue mSendQ;
    /* 0x0020 */ void* mSendMsgs[0x800];
    /* 0x2020 */ OSMessageQueue mRecvQ;
    /* 0x2040 */ void* mRecvMsgs[0x800];
    /* 0x4040 */ OSMessageQueue mDoneQ;
    /* 0x4060 */ void* mDoneMsgs[0xA];
    /* 0x4088 */ EtherIf mEth; /* the interface (Dcb) */
} EtherQueues;

extern EtherQueues gSendQueue;
extern const u8 broadcast[6];

/* The original addresses these three directly in some functions and through
   gSendQueue in others, so they are declared on their own as well. The
   full-source build defines one EtherQueues (end of ethif.c) and reaches
   them as its members, so both views share the same memory. */
#ifdef LINK_ALL
#define gPppoeRecvQueue gSendQueue.mRecvQ
#define gEthSendQueue gSendQueue.mDoneQ
#define Dcb gSendQueue.mEth
#else
extern OSMessageQueue gPppoeRecvQueue; /* gSendQueue.mRecvQ */
extern OSMessageQueue gEthSendQueue;   /* gSendQueue.mDoneQ */
extern EtherIf Dcb;                    /* gSendQueue.mEth */
#endif

#endif
