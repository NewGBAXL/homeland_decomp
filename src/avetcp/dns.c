/* AVE-TCP: the DNS resolver. Queries (forward lookups of A/AAAA records,
 * and reverse PTR lookups) are sent over UDP to the configured name
 * servers, retried by the per-second tick; answers are cached per name
 * (DnsName, with its address records and canonical name) until their TTL
 * runs out. Results go to the caller's callback, or to a waiting thread.
 * Names are placeholders except the API's own. */
#include "avetcp/avetcp.h"

void fn_80074940(void* dst, s32 c, u32 size);
s16 fn_800736B4(s32 module);
void fn_800731BC(void* state);
void fn_800731CC(void* state);
s32 fn_8009D044(void (*task)(void));
s32 fn_8009D0AC(void (*task)(void), s32 ms);
s32 fn_80074920(const void* a, const void* b, u32 size); /* compares bytes */
void fn_8009D014(void);  /* disables the stack's interrupts */
void fn_8009CFE4(void);  /* restores them */
void fn_8007439C(s32* queue); /* prepares a thread queue */
void fn_80074548(void);       /* sleeps */
void fn_80074528(s32 queue);  /* wakes a queue */
s32 fn_8009D6DC(s32 h);       /* closes a UDP socket */
s32 udp_send(s32 h, AveAddr* from, AveAddr* to, s32 port, AveAddr* via, s8 count, UserPiece* pieces);
s32 udp_open(AveAddr* local, s32 a, AveAddr* remote, s32 b, s32 c, RecvCallback cb);

#define DISABLE() fn_8009D014()
#define ENABLE() fn_8009CFE4()

/* A message buffer (8 bytes). */
typedef struct DnsBuf {
    /* 0x0 */ s16 mUsed;
    /* 0x2 */ s16 mLen;
    /* 0x4 */ u8* mData;
} DnsBuf;

struct DnsName;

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
    /* 0x00 */ s32 mFamily; /* 0: any */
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

/* The resolver's state (0x40 bytes, lbl_804A2238). */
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

extern DnsState lbl_804A2238;
#define gDns lbl_804A2238

/* A DNS resource record's fixed part. */
typedef struct DnsRR {
    /* 0x0 */ u16 mType;
    /* 0x2 */ u16 mClass;
    /* 0x4 */ s32 mTtl;
    /* 0x8 */ u16 mLen;
} DnsRR;

static inline s32 AddrCmp(AveAddr* a, AveAddr* b) {
    switch (a->mFamily) {
    case 4:
        if (b->mFamily != 4) {
            return -1;
        }
        return fn_80074920(a->mAddr, b->mAddr, 4);
    case 6:
        if (b->mFamily != 6) {
            return -1;
        }
        return fn_80074920(a->mAddr, b->mAddr, 0x10);
    case 0:
    default:
        return -1;
    }
}

static inline DnsBuf* AllocBuf(void) {
    DnsBuf* b;
    s16 i;

    b = gDns.mBufs;
    for (i = 0; i < gDns.mBufCount; i++, b++) {
        if (b->mUsed == 0) {
            b->mUsed = 1;
            return b;
        }
    }
    return 0;
}

static inline DnsQuery* FindQuery(s16 sock) {
    DnsQuery* q;
    s16 i;

    q = gDns.mQueries;
    for (i = 0; i < gDns.mQueryCount; i++, q++) {
        if (q->mUsed == 1 && sock == q->mSock) {
            return q;
        }
    }
    return 0;
}

void fn_80085F98(void);
s32 fn_80087080(DnsQuery* q);
void fn_800876D4(DnsQuery* q, s32 irq);
void fn_80087904(DnsResult* r);
s16 fn_80086740(DnsQuery* q, const u8* name, s16 len);
s16 fn_80086800(DnsQuery* q, const u8* name, s16 len);
DnsName* fn_800871E4(void);
void fn_800866B0(s16 sock);
s16 fn_80086518(s16 query, UdpRecvInfo* info);

s32 dns_term(void) {
    s32 r;
    s16 i;
    DnsState* d = &gDns;
    DnsQuery* q;

    d->mActive = 0;
    r = fn_8009D044(fn_80085F98);
    q = d->mQueries;
    for (i = 0; i < d->mQueryCount; i++, q++) {
        if (q->mUsed != 0) {
            fn_80087080(q);
        }
    }
    fn_800731BC(d);
    return r;
}

s32 dns_init(void) {
    DnsBuf* b;
    AveAddr* s;
    DnsRecord* k;
    DnsName* n;
    DnsRequest* rq;
    DnsQuery* q;
    s16 i;

    if (fn_800736B4(8) != 0) {
        return -9;
    }
    fn_80074940(&gDns, 0, 0x40);
    fn_800731CC(&gDns);
    for (i = 0, b = gDns.mBufs; i < gDns.mBufCount; b++) {
        b->mUsed = 0;
        b->mData = gDns.mBufBase + gDns.mBufSize * i++;
    }
    for (i = 0, s = gDns.mServers; i < gDns.mServerCount; i++, s++) {
        s->mFamily = 0;
    }
    for (i = 0, k = gDns.mRecords; i < gDns.mRecordCount; i++, k++) {
        k->mUsed = 0;
        k->mNext = 0;
    }
    for (i = 0, n = gDns.mNames; i < gDns.mNameCount; i++, n++) {
        n->mUsed = 0;
        n->mCanon[0] = 0;
        n->mCount = 0;
        n->mRecords = 0;
    }
    for (i = 0, rq = gDns.mRequests; i < gDns.mRequestCount; i++, rq++) {
        rq->mUsed = 0;
        rq->mTimer = 0;
        rq->m1C[0] = 0;
    }
    for (i = 0, q = gDns.mQueries; i < gDns.mQueryCount; q++) {
        q->mIndex = i++;
        q->mUsed = 0;
        q->mSock = -1;
        q->mId = 0;
        q->mWait = -1;
        q->mTried = -0x41;
        q->mSent = 0;
        q->mBuf = 0;
        q->mRecvBuf = 0;
        q->u.r.mCallback = 0;
        q->u.r.mCount = 0;
    }
    gDns.mActive = 1;
    return fn_8009D0AC(fn_80085F98, 1000);
}

s32 dns_close(s16 n) {
    DnsState *d = &gDns;

    if (n < 0 || n > d->mQueryCount) {
        return -2;
    }
    if (d->mQueries[n].mUsed == 0) {
        return -2;
    }
    return fn_80087080(&d->mQueries[n]);
}

/* Collects a forward lookup's result: the addresses (count in and out) and
 * the canonical name; with no callback the caller waits for it. */
s32 dns_get_addr(s16 n, AveAddr* addrs, s16* count, u8* name, s16* namelen, DnsCallback cb) {
    DnsQuery* q;
    DnsResult* r;
    s16 e;

    if (n < 0 || n >= gDns.mQueryCount) {
        return -2;
    }
    q = &gDns.mQueries[n];
    if (q->mUsed == 0) {
        return -2;
    }
    if (q->mKind != 1) {
        return -2;
    }
    if (count == 0) {
        return -2;
    }
    if (addrs != 0 && *count <= 0) {
        return -2;
    }
    if (name != 0 && (namelen == 0 || *namelen < 0)) {
        return -2;
    }
    r = &q->u.r;
    r->mAddrs = addrs;
    r->mCount = *count;
    r->mName = name;
    if (namelen != 0) {
        r->mNameLen = *namelen;
    } else {
        r->mNameLen = 0;
    }
    r->mCallback = cb;
    if (cb == 0) {
        DISABLE();
        if (q->mTried > 0 || q->mSent > 0) {
            if (q->mWait != -1) {
                ENABLE();
                return -2;
            }
            fn_8007439C(&q->mWait);
            ENABLE();
            fn_80074548();
        } else {
            ENABLE();
        }
        e = q->mTried;
        if (e < 0) {
            return e;
        }
    } else if (cb == (DnsCallback)-1) {
        e = q->mTried;
        if (e > 0 || q->mSent > 0) {
            return -1;
        }
        if (e < 0) {
            return e;
        }
    } else {
        if (q->mTried <= 0 && q->mSent <= 0) {
            fn_800876D4(q, 1);
        }
        return -1;
    }
    fn_80087904(r);
    if (r->mCount <= 0) {
        return -0x47;
    }
    if (namelen != 0) {
        *namelen = r->mNameLen;
    }
    *count = r->mCount;
    return 0;
}

/* Starts a forward lookup of name (family 0: any, 4 or 6): from the cache
 * if it has the answer, otherwise by asking the first server. */
/* fn_80086398 as an inline: the next server to try, or 0. */
static inline AveAddr* DnsNextServer(DnsQuery* q) {
    DnsState* d = &gDns;
    AveAddr* s;
    s16 i;

    for (i = 0; i < d->mServerCount; i++) {
        s = &d->mServers[(q->mFirst + q->mTried) % d->mServerCount];
        if (s->mFamily != 0) {
            if (q->mTried < d->mTries) {
                return s;
            }
            break;
        }
        q->mTried++;
    }
    return 0;
}

s32 dns_open_addr(const u8* name, s16 len, s32 family) {
    DnsQuery* q;
    DnsName* e;
    DnsRecord* rec;
    DnsBuf* b;
    AveAddr* s;
    DnsResult* r;
    DnsName* ne;
    s16 i;
    s16 err;
    UserPiece p0;
    UserPiece p1;

    if (fn_800736B4(8) == 0) {
        return -9;
    }
    if (name == 0) {
        return -2;
    }
    if (len <= 0 || len > 0xFF) {
        return -2;
    }
    switch (family) {
    case 0:
        break;
    case 4:
        break;
    case 6:
        break;
    default:
        return -2;
    }
    if (name[len - 1] == '.') {
        len--;
    }
    DISABLE();
    q = gDns.mQueries;
    for (i = 0; i < gDns.mQueryCount; i++, q++) {
        if (q->mUsed == 0) {
            q->mUsed = 1;
            break;
        }
    }
    ENABLE();
    if (i == gDns.mQueryCount) {
        q = 0;
    }
    if (q == 0) {
        return -0x40;
    }
    q->mKind = 1;
    i = 0;
    q->u.r.mFamily = family;
    r = &q->u.r;
    e = gDns.mNames;
    for (;;) {
        if (i >= gDns.mNameCount) {
            e = 0;
            break;
        }
        if (e->mUsed == 1 && e->mLen == len && fn_80074920(e->mName, name, len) == 0) {
            break;
        }
        i++;
        e++;
    }
    if (e != 0) {
        q->mTried = 0;
        r->mEntry = e;
        if (q->u.r.mFamily == 0) {
            if (e->mCount > 0) {
                return q->mIndex;
            }
        } else {
            for (rec = e->mRecords; rec != 0; rec = rec->mNext) {
                if (rec->mAddr.mFamily == q->u.r.mFamily) {
                    return q->mIndex;
                }
            }
        }
    }
    b = gDns.mBufs;
    for (i = 0;; i++, b++) {
        if (i >= gDns.mBufCount) {
            b = 0;
            break;
        }
        if (b->mUsed == 0) {
            b->mUsed = 1;
            break;
        }
    }
    q->mBuf = b;
    if (b == 0) {
        fn_80087080(q);
        return -0x43;
    }
    q->mId = gDns.mNextId++;
    q->mTimer = *gDns.mTimes;
    q->mFirst = gDns.mServer;
    q->mTried = 0;
    s = DnsNextServer(q);
    if (s == 0) {
        fn_80087080(q);
        return -0x44;
    }
    q->mSock = udp_open(0, 0, 0, 0x35, (s32)fn_800866B0, (RecvCallback)fn_80086518);
    err = q->mSock;
    if (err < 0) {
        fn_80087080(q);
        return err;
    }
    switch (q->u.r.mFamily) {
    case 6:
    case 0:
        err = fn_80086740(q, name, len);
        break;
    case 4:
        err = fn_80086800(q, name, len);
        break;
    default:
        err = -2;
        break;
    }
    if (err < 0) {
        fn_80087080(q);
        return err;
    }
    if (r->mEntry == 0) {
        ne = fn_800871E4();
        if (ne == 0) {
            fn_80087080(q);
            return -0x43;
        }
        ne->mLen = len;
        fn_80074960(ne->mName, name, len);
        r->mEntry = ne;
    }
    switch (q->u.r.mFamily) {
    case 0:
        p0.mLen = q->mBuf->mLen;
        p0.mAddr = (u32)q->mBuf->mData;
        if (udp_send(q->mSock, 0, s, 0, 0, 1, &p0) < 0) {
            q->mTimer = 1;
            q->mTried++;
        } else {
            q->mTimer = 2;
            q->mSent = 1;
        }
        break;
    case 4:
    case 6:
        p1.mLen = q->mBuf->mLen;
        p1.mAddr = (u32)q->mBuf->mData;
        if (udp_send(q->mSock, 0, s, 0, 0, 1, &p1) < 0) {
            q->mTimer = 1;
        }
        q->mTried++;
        break;
    }
    return q->mIndex;
}

/* Adds a name server (an address of family 4 or 6): its index, or -2 if
 * it is listed already or the list is full. */
s16 dns_set_server(AveAddr* a) {
    s16 r;
    s16 i;
    AveAddr* s;
    AveAddr* free;

    if (fn_800736B4(8) == 0) {
        return -9;
    }
    switch (a->mFamily) {
    case 0:
    default:
        return -2;
    case 4:
    case 6:
        DISABLE();
        s = gDns.mServers;
        free = 0;
        for (i = 0; i < gDns.mServerCount; i++, s++) {
            if (s->mFamily == 0) {
                if (free == 0) {
                    r = i;
                    free = s;
                }
            } else if (a->mFamily == s->mFamily && AddrCmp(a, s) == 0) {
                r = -2;
                free = 0;
                break;
            }
        }
        if (free != 0) {
            fn_80074960(free, a, 0x14);
        } else {
            r = -2;
        }
        ENABLE();
        return r;
    }
}

void fn_8008603C(void);
void fn_80086410(void);
void fn_80087154(DnsRequest* rq, s32 a);

/* The resolver's tick: the cache, then each waiting request's timer, then
 * the queries' retries. */
void fn_80085F98(void) {
    DnsRequest* rq;
    s16 i;

    if (gDns.mActive == 0) {
        return;
    }
    fn_80086410();
    rq = gDns.mRequests;
    for (i = 0; i < gDns.mRequestCount; i++, rq++) {
        if (rq->mUsed == 1 && rq->mTimer > 0) {
            if (--rq->mTimer <= 0) {
                fn_80087154(rq, 1);
            }
        }
    }
    fn_8008603C();
}

void fn_80086F88(DnsQuery* q, s16 err, s32 irq);
void fn_80086220(DnsQuery* q);
AveAddr* fn_80086398(DnsQuery* q);

/* Retries: each query whose timer ran out is asked again, of the next
 * server, or fails when all were tried. A query for any family that had an
 * answer for one asks once more for the other (type 1, then 0x1C). */
void fn_8008603C(void) {
    AveAddr* s;
    DnsQuery* q;
    s16 i;
    s16 err;
    s16 typeA;
    UserPiece p;
    s16 typeAAAA;
    s32 unused0; /* frame filler */

    i = 0;
    q = gDns.mQueries;
    for (; i < gDns.mQueryCount; i++, q++) {
        if (q->mUsed == 1 && q->mSock >= 0 && (q->mTried > 0 || q->mSent > 0)) {
            if (--q->mTimer <= 0) {
                if (q->mTried >= gDns.mTries) {
                    gDns.mServer = 0;
                    fn_80086F88(q, -0x45, 1);
                } else if (q->mSent != 0) {
                    s = fn_80086398(q);
                    if (s == 0) {
                        fn_80086F88(q, -0x44, 1);
                    } else {
                        gDns.mServer = q->mTried % gDns.mServerCount;
                        q->mTimer = gDns.mTimes[q->mTried / gDns.mServerCount];
                        typeA = 1;
                        fn_80074960(q->mBuf->mData + (q->mBuf->mLen - 4), &typeA, 2);
                        p.mLen = q->mBuf->mLen;
                        p.mAddr = (u32)q->mBuf->mData;
                        err = udp_send(q->mSock, 0, s, 0, 0, 1, &p);
                        typeAAAA = 0x1C;
                        fn_80074960(q->mBuf->mData + (q->mBuf->mLen - 4), &typeAAAA, 2);
                        if (err < 0) {
                            q->mTimer = 1;
                        }
                        q->mSent = 0;
                        q->mTried++;
                    }
                } else {
                    fn_80086220(q);
                }
            }
        }
    }
}

/* Sends a query to the next server. */
void fn_80086220(DnsQuery* q) {
    DnsState* d = &gDns;
    AveAddr* s;
    s16 err;
    UserPiece p;

    s = DnsNextServer(q);
    if (s == 0) {
        fn_80086F88(q, -0x44, 1);
        return;
    }
    d->mServer = q->mTried % d->mServerCount;
    q->mTimer = d->mTimes[q->mTried / d->mServerCount];
    p.mLen = q->mBuf->mLen;
    p.mAddr = (u32)q->mBuf->mData;
    err = udp_send(q->mSock, 0, s, 0, 0, 1, &p);
    if (err < 0) {
        q->mTimer = 1;
        q->mTried++;
        return;
    }
    if (q->mKind == 1 && (u32)q->u.r.mFamily == 0) {
        q->mTimer = 2;
        q->mSent = 1;
        return;
    }
    q->mTried++;
}

/* The next server to ask for a query. */
AveAddr* fn_80086398(DnsQuery* q) {
    DnsState* d = &gDns;
    AveAddr* s;
    s16 i;

    for (i = 0; i < d->mServerCount; i++) {
        s = &d->mServers[(q->mFirst + q->mTried) % d->mServerCount];
        if (s->mFamily != 0) {
            if (q->mTried < d->mTries) {
                return s;
            }
            break;
        }
        q->mTried++;
    }
    return 0;
}

void fn_8008730C(DnsName* e, s32 irq);

/* The cache's tick: records whose TTL ran out are dropped, and names left
 * without records are freed. */
void fn_80086410(void) {
    s16 n;
    s16 j;
    DnsRecord* prev;
    DnsRecord* t;
    s16 i;
    DnsRecord* rec;
    DnsName* e;

    i = 0;
    e = gDns.mNames;
    for (; i < gDns.mNameCount; i++, e++) {
        if (e->mUsed == 1) {
            n = e->mCount;
            if (n != 0) {
                rec = e->mRecords;
                prev = 0;
                for (j = 0; j < n && rec != 0; j++) {
                    if (--rec->mTtl > 0) {
                        prev = rec;
                        rec = rec->mNext;
                    } else {
                        t = rec;
                        rec = rec->mNext;
                        if (prev != 0) {
                            prev->mNext = rec;
                        } else {
                            e->mRecords = rec;
                        }
                        e->mCount--;
                        t->mUsed = 0;
                        t->mNext = 0;
                    }
                }
                if (e->mCount <= 0) {
                    fn_8008730C(e, 1);
                }
            }
        }
    }
}

s16 fn_8008695C(DnsQuery* q);

/* The UDP receive callback: query 0 asks for a buffer for an answer from
 * port 53, query 1 hands it over to be parsed. */
s16 fn_80086518(s16 query, UdpRecvInfo* info) {
    DnsQuery* q;
    s16 len;

    if ((u16)info->mPort != 0x35) {
        return 1;
    }
    q = FindQuery(info->mHandle);
    if (q == 0) {
        return 1;
    }
    if (q->mTried < 0) {
        return 1;
    }
    len = info->mLen;
    if (len > gDns.mBufSize) {
        return 1;
    }
    switch (query) {
    case 0:
        if ((q->mRecvBuf = AllocBuf()) == 0) {
            return 1;
        }
        info->m4 = (s32)q->mRecvBuf->mData;
        return 0;
    default:
        q->mRecvBuf->mLen = len;
        if (fn_8008695C(q) < 0) {
            q->mRecvBuf->mUsed = 0;
            q->mRecvBuf = 0;
            return 1;
        }
        q->mRecvBuf->mUsed = 0;
        q->mRecvBuf = 0;
        if (q->mSent == 0) {
            q->mTried = 0;
            fn_800876D4(q, 0);
        }
        return 0;
    }
}

/* A UDP send finished on a socket: its query's timer restarts, and a
 * failed query reports. */
void fn_800866B0(s16 sock) {
    DnsQuery* q;

    if ((q = FindQuery(sock)) != 0) {
        q->mTimer = 1;
        if (q->mTried < 0) {
            fn_800876D4(q, 0);
        }
    }
}

s16 fn_800868BC(u8* dst, const u8* name, s16 len);

/* Builds a query message for name: the header, the name as labels, then
 * the type (AAAA here) and class IN. */
s16 fn_80086740(DnsQuery* q, const u8* name, s16 len) {
    u16 tail[2];
    u8* qd;
    s16 n;
    s16 total;
    u8* m;

    m = q->mBuf->mData;
    *(u16*)m = q->mId;
    qd = m + 0xC;
    m[2] = 1;
    m[3] = 0;
    *(u16*)(m + 4) = 1;
    *(u16*)(m + 6) = 0;
    *(u16*)(m + 8) = 0;
    *(u16*)(m + 0xA) = 0;
    n = fn_800868BC(qd, name, len);
    if (n < 0) {
        return n;
    }
    tail[0] = 0x1C;
    tail[1] = 1;
    qd += n;
    total = n + 0xC;
    fn_80074960(qd, tail, 4);
    q->mBuf->mLen = total + 4;
    return 0;
}

/* The same for type A. */
#pragma push
#pragma opt_propagation off
s16 fn_80086800(DnsQuery* q, const u8* name, s16 len) {
    u16 tail[2];
    u8* qd;
    s16 n;
    s16 total;
    u8* m;

    m = q->mBuf->mData;
    *(u16*)m = q->mId;
    qd = m + 0xC;
    m[2] = 1;
    m[3] = 0;
    *(u16*)(m + 4) = 1;
    *(u16*)(m + 6) = 0;
    *(u16*)(m + 8) = 0;
    *(u16*)(m + 0xA) = 0;
    n = fn_800868BC(qd, name, len);
    if (n < 0) {
        return n;
    }
    tail[0] = 1;
    tail[1] = 1;
    qd += n;
    total = n + 0xC;
    fn_80074960(qd, tail, 4);
    q->mBuf->mLen = total + 4;
    return 0;
}
#pragma pop

/* Encodes a dotted name as DNS labels (a length byte before each part):
 * the encoded length, or -2 for an empty or over-long label. */
s16 fn_800868BC(u8* dst, const u8* name, s16 len) {
    s16 i;
    u8 n;
    u8* lenp;
    u8 c;

    lenp = dst;
    n = 0;
    i = 0;
    dst++;
    for (; i < len; i++, dst++, name++) {
        c = *name;
        if ((s32) c == '.') {
            if (n == 0) {
                return -2;
            }
            *lenp = n;
            lenp = dst;
            n = 0;
        } else {
            if (++n > 0x3F) {
                return -2;
            }
            *dst = c;
        }
    }
    if (n == 0) {
        return -2;
    }
    *lenp = n;
    *dst = 0;
    return len + 2;
}

s16 fn_80086DE0(DnsQuery* q, u8* p, s16 len, s8* out);
s16 fn_80086AD8(DnsQuery* q, u8* p, s16 len);

/* Parses an answer to query q: checks the ID and the response code, skips
 * the questions and takes each answer record. */
s16 fn_8008695C(DnsQuery* q) {
    s32 unused0; /* frame filler */
    s32 unused1; /* frame filler */
    DnsBuf* b;
    u8* m;
    u16 qd;
    s16 left;
    u8* p;
    u16 an;
    s16 k;
    s16 j;

    b = q->mRecvBuf;
    m = b->mData;
    left = b->mLen;
    if (*(u16*)m != q->mId) {
        return -1;
    }
    if (!(m[2] & 0x80)) {
        return -1;
    }
    switch (m[3] & 0xF) {
    case 1:
        fn_80086F88(q, -0x46, 0);
        return -1;
    case 3:
        fn_80086F88(q, -0x47, 0);
        return -1;
    case 0:
        break;
    case 2:
    case 4:
    case 5:
    default:
        q->mTimer = 1;
        return -1;
    }
    if (*(u16*)(m + 6) == 0) {
        q->mTimer = 1;
        return 0;
    }
    p = m + 0xC;
    left -= 0xC;
    if ((qd = *(u16*)(m + 4)) != 0) {
        for (; (s16)qd > 0; qd--) {
            k = fn_80086DE0(q, p, left, 0) + 4;
            left -= k;
            p += k;
        }
    }
    if ((an = *(u16*)(m + 6)) != 0) {
        for (; (s16)an > 0; an--) {
            j = fn_80086AD8(q, p, left);
            left -= j;
            p += j;
        }
    }
    return 0;
}

DnsRecord* fn_800873DC(DnsName* owner);
s32 fn_80087644(DnsName* e, DnsRecord* rec);
s32 fn_80087BA4(DnsRecord* a, DnsRecord* b);

static inline DnsRecord* FindRecord(DnsName* e, DnsRecord* key) {
    s16 i;
    DnsRecord* r;

    if (e == 0 || key == 0) {
        return 0;
    }
    for (r = e->mRecords, i = 0; r != 0 && i < gDns.mRecordCount; r = r->mNext, i++) {
        if (fn_80087BA4(r, key) == 0) {
            return r;
        }
    }
    return 0;
}

/* Takes one answer record: A and AAAA records are cached for the name,
 * CNAME gives its canonical name and PTR a reverse lookup's answer. The
 * record's length. */
s16 fn_80086AD8(DnsQuery* q, u8* p, s16 len) {
    DnsRR rr;
    DnsRecord key;
    DnsRecord* rec;
    DnsName* e;
    DnsRequest* rq;
    s16 n;

    n = fn_80086DE0(q, p, len, 0);
    p += n;
    if (len < n + 0xA) {
        return len;
    }
    fn_80074960(&rr, p, 0xA);
    n += 0xA;
    if (len < n + rr.mLen) {
        return len;
    }
    n += rr.mLen;
    switch (rr.mClass) {
    case 1:
        switch (rr.mType) {
        case 1:
            e = q->u.r.mEntry;
            if (e != 0) {
                key.mType = 1;
                key.mAddr.mFamily = 4;
                fn_80074960(key.mAddr.mAddr, p + 0xA, 4);
                if ((rec = FindRecord(e, &key)) == 0) {
                    rec = fn_800873DC(e);
                    if (rec == 0) {
                        break;
                    }
                    rec->mUsed = 1;
                    rec->mType = 1;
                    rec->mAddr.mFamily = 4;
                    fn_80074960(rec->mAddr.mAddr, p + 0xA, 4);
                    rec->mOwner = e;
                    fn_80087644(e, rec);
                }
                rec->mTtl = rr.mTtl;
            }
            break;
        case 5:
            e = q->u.r.mEntry;
            if (e != 0 && e->mCanon[0] == 0) {
                fn_80086DE0(q, p + 0xA, rr.mLen, e->mCanon);
            }
            break;
        case 0x1C:
            e = q->u.r.mEntry;
            if (e != 0) {
                key.mType = 0x1C;
                key.mAddr.mFamily = 6;
                fn_80074960(key.mAddr.mAddr, p + 0xA, 0x10);
                rec = FindRecord(e, &key);
                if (rec == 0) {
                    rec = fn_800873DC(e);
                    if (rec == 0) {
                        break;
                    }
                    rec->mUsed = 1;
                    rec->mType = 0x1C;
                    rec->mAddr.mFamily = 6;
                    fn_80074960(rec->mAddr.mAddr, p + 0xA, 0x10);
                    rec->mOwner = e;
                    fn_80087644(e, rec);
                }
                rec->mTtl = rr.mTtl;
            }
            break;
        case 0xC:
            rq = q->u.v.mRequest;
            if (rq != 0) {
                rq->mTimer = rr.mTtl;
                fn_80086DE0(q, p + 0xA, rr.mLen, rq->m1C);
            }
            break;
        }
        break;
    }
    return n;
}

void fn_80086EBC(DnsQuery* q, s16 n, u8* p, s8* out);

/* Copies a (possibly compressed) name out of an answer as labels: the
 * bytes it takes in the message. */
s16 fn_80086DE0(DnsQuery* q, u8* p, s16 len, s8* out) {
    s16 n;
    u8 c;

    n = 0;
    while (n < len) {
        c = *p;
        if (c == 0) {
            if (out != 0) {
                *out = 0;
            }
            n++;
            break;
        }
        if (c & 0xC0) {
            fn_80086EBC(q, n, q->mRecvBuf->mData + (u16)(((c & ~0xC0) << 8) | (p[1] & 0xFF)), out);
            n += 2;
            break;
        }
        if (out != 0) {
            fn_80074960(out, p, c + 1);
            out += c + 1;
        }
        n = n + c;
        p += c + 1;
        n += 1;
    }
    return n;
}

/* The rest of a compressed name, following its pointers. */
void fn_80086EBC(DnsQuery* q, s16 n, u8* p, s8* out) {
    s32 unused0; /* frame filler */
    u8* np;
    u8 c;
    s32 k;

    c = *p;
    while (c != 0) {
        if (c & 0xC0) {
            if ((np = q->mRecvBuf->mData + (u16)(((c & ~0xC0) << 8) | (p[1] & 0xFF))) == p) {
                break;
            }
            p = np;
            c = *p;
        } else {
            k = c + 1;
            if (n + k >= 0xFF) {
                break;
            }
            if (out != 0) {
                fn_80074960(out, p, k);
                out += c + 1;
            }
            p += c + 1;
            c = *p;
            n += k;
        }
    }
    if (out != 0) {
        *out = 0;
    }
}

/* Ends query q with an error (or 0) and reports it. */
void fn_80086F88(DnsQuery* q, s16 err, s32 irq) {
    DnsRequest* rq;
    DnsName* e;
    s16 i;
    DnsQuery* p;

    switch (q->mKind) {
    case 1:
        e = q->u.r.mEntry;
        if (e != 0) {
            q->u.r.mEntry = 0;
            fn_8008730C(e, irq);
        }
        break;
    case 0xC:
        rq = q->u.v.mRequest;
        if (rq != 0) {
            q->u.v.mRequest = 0;
            rq->mUsed = 0;
            i = 0;
            rq->mTimer = 0;
            rq->m1C[0] = 0;
            p = gDns.mQueries;
            for (; i < gDns.mQueryCount; i++, p++) {
                if (p->u.v.mRequest == rq) {
                    p->mTried = -0x42;
                    p->mSent = 0;
                    p->u.v.mRequest = 0;
                    fn_800876D4(p, irq);
                }
            }
        }
        break;
    }
    q->mTried = err;
    q->mSent = 0;
    fn_800876D4(q, irq);
}

/* Frees query q (closing its socket). */
s32 fn_80087080(DnsQuery* q) {
    s32 unused0; /* frame filler */
    s32 unused1; /* frame filler */
    DnsBuf* b;
    s32 r;

    if (q->mSock < 0) {
        r = 0;
    } else {
        r = fn_8009D6DC(q->mSock);
        q->mSock = -1;
    }
    DISABLE();
    b = q->mBuf;
    if (b != 0) {
        b->mUsed = 0;
        q->mBuf = 0;
    }
    b = q->mRecvBuf;
    if (b != 0) {
        b->mUsed = 0;
        q->mRecvBuf = 0;
    }
    q->u.r.mCallback = 0;
    *(s32*)&q->u.v.mCallback = 0;
    q->u.r.mEntry = 0;
    q->u.v.mRequest = 0;
    q->mUsed = 0;
    q->mKind = 0;
    q->mTried = -0x41;
    q->mSent = 0;
    if (q->mWait != -1) {
        fn_80074528(q->mWait);
        q->mWait = -1;
    }
    ENABLE();
    return r;
}

/* A reverse lookup's request timed out: its queries end. */
void fn_80087154(DnsRequest* rq, s32 irq) {
    s16 i;
    DnsQuery* q;

    i = 0;
    rq->mUsed = 0;
    rq->mTimer = 0;
    rq->m1C[0] = 0;
    q = gDns.mQueries;
    for (; i < gDns.mQueryCount; i++, q++) {
        if (q->u.v.mRequest == rq) {
            q->mTried = -0x42;
            q->mSent = 0;
            q->u.v.mRequest = 0;
            fn_800876D4(q, irq);
        }
    }
}

/* A free name entry, or else the one not in use by a query whose first
 * record expires soonest (freed first). */
DnsName* fn_800871E4(void) {
    DnsName* best;
    DnsName* e;
    s16 used;
    s16 j;
    DnsQuery* q;
    s16 i;

    i = 0;
    best = 0;
    e = gDns.mNames;
    for (; i < gDns.mNameCount; i++, e++) {
        if (e->mUsed == 0) {
            e->mUsed = 1;
            return e;
        }
        q = gDns.mQueries;
        used = 0;
        for (j = 0; j < gDns.mQueryCount; j++, q++) {
            if (q->u.r.mEntry == e) {
                used = 1;
                break;
            }
        }
        if (used == 0) {
            if (best == 0) {
                best = e;
            } else if (best->mCount != 0 && e->mCount != 0) {
                if (e->mRecords->mTtl < best->mRecords->mTtl) {
                    best = e;
                }
            } else if (e->mCount != 0) {
                best = e;
            }
        }
    }
    if (best != 0) {
        fn_8008730C(best, 1);
        best->mUsed = 1;
    }
    return best;
}

/* Frees a name entry and its records; its queries end. */
void fn_8008730C(DnsName* e, s32 irq) {
    DnsRecord* r;
    DnsRecord* t;
    DnsQuery* q;
    s16 i;
    s16 j;

    i = 0;
    e->mUsed = 0;
    e->mCanon[0] = 0;
    e->mCount = 0;
    r = e->mRecords;
    while (r != 0 && i < gDns.mRecordCount) {
        t = r;
        r = r->mNext;
        i++;
        t->mUsed = 0;
        t->mNext = 0;
    }
    e->mRecords = 0;
    j = 0;
    q = gDns.mQueries;
    for (; j < gDns.mQueryCount; j++, q++) {
        if (q->u.r.mEntry == e) {
            q->mTried = -0x42;
            q->mSent = 0;
            q->u.r.mEntry = 0;
            fn_800876D4(q, irq);
        }
    }
}

s16 fn_800874D4(DnsName* e, DnsRecord* rec);

/* A free record, or else the soonest-expiring one of another name (taken
 * from it). */
DnsRecord* fn_800873DC(DnsName* owner) {
    DnsRecord* best;
    s16 i;
    DnsRecord* r;

    if (owner == 0) {
        return 0;
    }
    r = gDns.mRecords;
    best = 0;
    for (i = 0; i < gDns.mRecordCount; i++, r++) {
        if (r->mUsed == 0) {
            r->mUsed = 1;
            r->mNext = 0;
            return r;
        }
        if (r->mOwner != owner) {
            if (best == 0) {
                best = r;
            } else if (r->mTtl < best->mTtl) {
                best = r;
            }
        }
    }
    if (best == 0) {
        return 0;
    }
    if (fn_800874D4(best->mOwner, best) < 0) {
        return 0;
    }
    best->mUsed = 1;
    best->mNext = 0;
    return best;
}

/* Takes record rec (by its address) out of name e's list. */
s16 fn_800874D4(DnsName* e, DnsRecord* rec) {
    DnsRecord* r;
    DnsRecord* prev;
    s16 i;

    if (rec == 0) {
        return -1;
    }
    if (e == 0) {
        return -1;
    }
    if (e->mUsed == 0 || e->mRecords == 0) {
        return -1;
    }
    prev = 0;
    for (r = e->mRecords, i = 0; r != 0 && i < gDns.mRecordCount; r = r->mNext, i++) {
        if (AddrCmp(&r->mAddr, &rec->mAddr) == 0) {
            e->mCount--;
            if (prev == 0) {
                e->mRecords = r->mNext;
            } else {
                prev->mNext = r->mNext;
            }
            r->mUsed = 0;
            r->mNext = 0;
            return 0;
        }
        prev = r;
    }
    return -1;
}

/* Appends record rec to name e's list. */
s32 fn_80087644(DnsName* e, DnsRecord* rec) {
    s16 i;
    DnsRecord* r;

    if (e == 0 || rec == 0) {
        return -1;
    }
    if (e->mRecords == 0) {
        e->mCount = 1;
        e->mRecords = rec;
        return 0;
    }
    r = e->mRecords;
    for (i = 0; i < gDns.mRecordCount; i++) {
        if (r->mNext == 0) {
            e->mCount++;
            r->mNext = rec;
            return 0;
        }
        r = r->mNext;
    }
    return -1;
}

s16 fn_80087A60(u8* dst, s8* src, s16 len);
s16 fn_80087B3C(s8* p);

/* Reports query q: to its callback, or by waking the waiting thread
 * (irq: called with interrupts on). */
void fn_800876D4(DnsQuery* q, s32 irq) {
    DnsResult* r;
    DnsRevResult* v;
    DnsRequest* rq;

    switch (q->mKind) {
    case 1:
        r = &q->u.r;
        if (q->u.r.mCallback == (DnsCallback)-1) {
            return;
        }
        if (r->mCallback == 0) {
            if (irq != 0) {
                DISABLE();
                if (q->mWait != -1) {
                    fn_80074528(q->mWait);
                    q->mWait = -1;
                }
                ENABLE();
                return;
            }
            if (q->mWait != -1) {
                fn_80074528(q->mWait);
                q->mWait = -1;
                return;
            }
        } else {
            if (q->mTried >= 0) {
                fn_80087904(r);
                if (r->mCount <= 0) {
                    q->mTried = -0x47;
                }
            }
            if (q->mTried < 0) {
                r->mCallback(q->mIndex, r->mAddrs, q->mTried, r->mName, 0);
            } else {
                r->mCallback(q->mIndex, r->mAddrs, r->mCount, r->mName, r->mNameLen);
            }
            r->mCallback = 0;
            return;
        }
        break;
    case 0xC:
        v = &q->u.v;
        if (q->u.v.mCallback == (DnsRevCallback)-1) {
            break;
        }
        if (v->mCallback == 0) {
            if (irq != 0) {
                DISABLE();
                if (q->mWait != -1) {
                    fn_80074528(q->mWait);
                    q->mWait = -1;
                }
                ENABLE();
                return;
            }
            if (q->mWait != -1) {
                fn_80074528(q->mWait);
                q->mWait = -1;
                return;
            }
        } else {
            if (q->mTried < 0) {
                v->mCallback(q->mIndex, v->mName, q->mTried);
            } else {
                rq = v->mRequest;
                if (rq == 0) {
                    v->mLen = -0x42;
                } else if (v->mName == 0) {
                    v->mLen = fn_80087B3C(rq->m1C);
                } else {
                    v->mLen = fn_80087A60(v->mName, rq->m1C, v->mLen);
                }
                v->mCallback(q->mIndex, v->mName, v->mLen);
            }
            v->mCallback = 0;
        }
        break;
    }
}

/* Copies a forward lookup's answer to the caller: the canonical name (or
 * its length) and the addresses of the family asked for. */
void fn_80087904(DnsResult* r) {
    s16 i;
    s16 n;
    u8* out;
    s16 len;
    DnsName* e;
    DnsRecord* rec;
    s8* p;
    s8 c;

    e = r->mEntry;
    if (e == 0) {
        r->mCount = -0x42;
        return;
    }
    if (e->mCanon[0] != 0 && r->mNameLen != 0) {
        if (r->mName == 0) {
            p = e->mCanon;
            len = 0;
            while (len < 0xFF) {
                c = *p;
                if (c == 0) {
                    len--;
                    break;
                }
                if (len + (c + 1) > 0xFF) {
                    len = 0xFF;
                    break;
                }
                p = p + 1 + c;
                len = c + 1 + len;
            }
            r->mNameLen = len;
        } else {
            r->mNameLen = fn_80087A60(r->mName, e->mCanon, r->mNameLen);
        }
    } else {
        r->mNameLen = 0;
    }
    out = (u8*)r->mAddrs;
    n = 0;
    rec = e->mRecords;
    for (i = 0; i < e->mCount; i++, rec = rec->mNext) {
        if (r->mFamily != 0 && r->mFamily != rec->mAddr.mFamily) {
            continue;
        }
        n++;
        if (out == 0) {
            continue;
        }
        fn_80074960(out, &rec->mAddr, 0x14);
        out += 0x14;
        if (n >= r->mCount) {
            break;
        }
    }
    r->mCount = n;
}

/* Turns a name in labels into dotted form (at most len bytes): its length. */
s16 fn_80087A60(u8* dst, s8* src, s16 len) {
    s16 n;
    s8 c;

    n = 0;
    while (n < len) {
        c = *src++;
        if (c == 0) {
            if (n > 0) {
                n--;
                dst--;
            }
            *dst = 0;
            return n;
        }
        if (len >= n + (c + 1)) {
            fn_80074960(dst, src, c);
            dst += c;
            *dst = '.';
            src += c;
            dst++;
        } else {
            fn_80074960(dst, src, len - n);
            return len;
        }
        n += c + 1;
    }
    return n;
}

/* The dotted length of a name in labels. */
s16 fn_80087B3C(s8 *p) {
    s8 c;
    s16 n;

    for (n = 0; n < 0xFF; n += c + 1) {
        c = *p++;
        if (c == 0) {
            return --n;
        }
        if (n + c + 1 <= 0xFF) {
            p += c;
        } else {
            return 0xFF;
        }
    }
    return n;
}

/* Compares two records by type and address (0: the same). */
s32 fn_80087BA4(DnsRecord* a, DnsRecord* b) {
    switch (a->mType) {
    case 1:
        if (b->mType != 1) {
            return -1;
        }
        return AddrCmp(&a->mAddr, &b->mAddr);
    case 0x1C:
        if (b->mType != 0x1C) {
            return -1;
        }
        return AddrCmp(&a->mAddr, &b->mAddr);
    default:
        return -1;
    }
}
