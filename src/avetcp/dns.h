#ifndef AVETCP_DNS_H
#define AVETCP_DNS_H

#include "avetcp/avetcp.h"

/* A message buffer (8 bytes). */
typedef struct DnsBuf {
    /* 0x0 */ s16 mUsed;
    /* 0x2 */ s16 mLen;
    /* 0x4 */ u8* mData;
} DnsBuf;

/* A cached address record of a name (0x28 bytes). */
typedef struct DnsRecord {
    /* 0x00 */ s16 mUsed;
    /* 0x04 */ AveAddr mAddr;
    /* 0x18 */ u16 mType; /* 1: A, 0x1C: AAAA */
    /* 0x1C */ s32 mTtl;  /* seconds left */
    /* 0x20 */ struct DnsRecord* mNext;
    /* 0x24 */ struct DnsName* mOwner;
} DnsRecord;

/* A cached name (0x20C bytes): the name asked for, its canonical name (as
 * labels) and its records. */
typedef struct DnsName {
    /* 0x000 */ s16 mUsed;
    /* 0x002 */ u8 mName[0x100];
    /* 0x102 */ s16 mLen;
    /* 0x104 */ s8 mCanon[0x100];
    /* 0x204 */ s16 mCount;
    /* 0x206 */ u8 unk206[2];
    /* 0x208 */ DnsRecord* mRecords;
} DnsName;

/* A reverse lookup's request (0x11C bytes). */
typedef struct DnsRequest {
    /* 0x000 */ s16 mUsed; /* 1: waiting */
    /* 0x002 */ u8 unk2[0x18 - 0x2];
    /* 0x018 */ s32 mTimer;
    /* 0x01C */ s8 m1C[0x11C - 0x1C]; /* the name found, as labels */
} DnsRequest;

typedef void (*DnsCallback)(s16 n, AveAddr* addrs, s16 count, u8* name, s16 len);

typedef void (*DnsRevCallback)(s16 n, u8* name, s16 len);

/* A forward lookup's result (0x1C bytes). */
typedef struct DnsResult {
    /* 0x00 */ u32 mFamily; /* 0: any */
    /* 0x04 */ AveAddr* mAddrs;
    /* 0x08 */ s16 mCount;
    /* 0x0C */ u8* mName;
    /* 0x10 */ s16 mNameLen;
    /* 0x14 */ DnsCallback mCallback; /* 0: a thread waits; -1: polled */
    /* 0x18 */ DnsName* mEntry;
} DnsResult;

/* A reverse lookup's result. */
typedef struct DnsRevResult {
    /* 0x00 */ u8* mName;
    /* 0x04 */ s16 mLen;
    /* 0x08 */ DnsRevCallback mCallback;
    /* 0x0C */ DnsRequest* mRequest;
    /* 0x10 */ u8 unk10[0xC];
} DnsRevResult;

/* A query (0x3C bytes). */
typedef struct DnsQuery {
    /* 0x00 */ s16 mUsed;
    /* 0x02 */ s16 mIndex;
    /* 0x04 */ s16 mSock;
    /* 0x06 */ u16 mId;
    /* 0x08 */ s16 mKind; /* 1: forward, 12: reverse */
    /* 0x0A */ s16 mTimer;
    /* 0x0C */ s32 mWait;   /* the waiting thread's queue, -1: none */
    /* 0x10 */ s16 mTried;  /* servers tried; < 0: the error */
    /* 0x12 */ s16 mSent;
    /* 0x14 */ s16 mFirst;  /* the first server */
    /* 0x18 */ DnsBuf* mBuf;
    /* 0x1C */ DnsBuf* mRecvBuf;
    /* 0x20 */ union {
        DnsResult r;
        DnsRevResult v;
    } u;
} DnsQuery;

/* The resolver's state (0x40 bytes, AT_DnsParam). */
typedef struct DnsState {
    /* 0x00 */ s16 mActive;
    /* 0x02 */ u16 mNextId;
    /* 0x04 */ s16* mTimes; /* the wait before each retry round */
    /* 0x08 */ s16 mServerCount;
    /* 0x0A */ u8 unkA[2];
    /* 0x0C */ AveAddr* mServers;
    /* 0x10 */ s16 mServer; /* the server to start from */
    /* 0x12 */ s16 mTries;
    /* 0x14 */ s16 mBufSize;
    /* 0x16 */ u8 unk16[2];
    /* 0x18 */ u8* mBufBase;
    /* 0x1C */ s16 mBufCount;
    /* 0x1E */ u8 unk1E[2];
    /* 0x20 */ DnsBuf* mBufs;
    /* 0x24 */ s16 mRecordCount;
    /* 0x26 */ s16 mNameCount;
    /* 0x28 */ s16 mRequestCount;
    /* 0x2A */ u8 unk2A[2];
    /* 0x2C */ DnsRecord* mRecords;
    /* 0x30 */ DnsName* mNames;
    /* 0x34 */ DnsRequest* mRequests;
    /* 0x38 */ s16 mQueryCount;
    /* 0x3A */ u8 unk3A[2];
    /* 0x3C */ DnsQuery* mQueries;
} DnsState;


#endif
