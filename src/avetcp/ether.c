/* AVE-TCP: the Ethernet driver glue over the SDK's ETH library, and PPPoE
 * discovery. Frames to send queue as descriptors to a send thread; received
 * ones are dispatched by their ethertype (registered protocols: kind 1 is
 * IP, delivered to the IP layer, kind 2 is PPPoE discovery, queued for the
 * discovery code) and destination (our MAC, broadcast or a joined multicast
 * address); the link state is polled by a 100 ms timer task. Then the PPPoE
 * discovery stage: PADI/PADO/PADR/PADS/PADT and their tags. Names are
 * placeholders. */
#include "avetcp/avetcp.h"

typedef struct {
    u8 unk0[0x20];
} OSMessageQueue;

void OSInitMessageQueue(OSMessageQueue* mq, void* msgArray, s32 msgCount);
int OSSendMessage(OSMessageQueue* mq, void* msg, s32 flags);
int OSReceiveMessage(OSMessageQueue* mq, void* msg, s32 flags);

s32 ETHGetLinkStateAsync(s32* state);
void ETHSendAsync(void* frame, s32 length, void (*callback)(u8 status));
void ETHSetProtoType(u16* types, s32 count);
void ETHSetRecvCallback(s32 (*alloc)(u16 type, s32 len), void (*done)(u8* frame, s32 len));
void ETHGetMACAddr(u8* mac);
void ETHAddMulticastAddress(u8* mac);
s32 ETHInit(s32 mode);
void ETHSetMACAddr(u8* macaddr);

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
    /* 0x4088 */ EtherIf mEth; /* the interface (lbl_804A7A98) */
} EtherQueues;

extern EtherQueues lbl_804A3A10;
#define gEthQ lbl_804A3A10
extern OSMessageQueue lbl_804A5A30; /* gEthQ.mRecvQ */
extern OSMessageQueue lbl_804A7A50; /* gEthQ.mDoneQ */
extern EtherIf lbl_804A7A98;        /* the interface */
#define gEth lbl_804A7A98

extern s16 lbl_804D6B00; /* the link state seen by the poll: 1 up, 0 down, -1 unknown */
extern s32 lbl_804D8CB8; /* started */
extern s32 lbl_804D8CBC; /* opened as an interface */
extern s32 lbl_804D8CC0; /* opened for PPPoE */
extern void* lbl_804D8CC4; /* the send thread */
extern s32 lbl_804D8CC8; /* the last link state */
extern u32 lbl_804D8CCC; /* polls with the same state */
extern u32 lbl_804D8CD0; /* polls needed */
extern u32 lbl_804D8CD4;
extern s32 lbl_804D8CD8; /* the adapter mode */
extern s32 lbl_804D8CDC; /* frames being sent */
extern u8 lbl_804D9F48[6]; /* ff:ff:ff:ff:ff:ff */

s32 fn_80074920(const void* a, const void* b, u32 size); /* compares bytes */
void fn_80074940(void* dst, s32 c, u32 size);           /* fills bytes */
s16 fn_800748E0(const u8* s);                           /* a string's length */
s16 fn_80074614(void (*entry)(void), void** thread);    /* makes a thread */
void fn_800745A8(void* thread);                         /* starts a thread */
void fn_8007456C(void* arg0);
void fn_800745C8(void* thread);
void fn_80073DF8(s32* start);                           /* the time now */
s32 fn_8008398C(s32 a, s32 b, s32 len, u8* frame);      /* hands a frame to IP */
void fn_80094C80(void (*task)(void));                   /* stops a timer task */
void fn_80094D08(s32 ms, s32 a, void (*task)(void), s32 b); /* starts one */
void fn_800A1790(u8* frame);                            /* frees a frame */
u8* fn_800A19BC(u32 len);                               /* allocates one */
EtherDesc* fn_800A1C10(u8* frame);                      /* its descriptor */
s16 fn_800A1C1C(void);
void fn_800A1C18(void);
PppoeSession* fn_800A3F0C(u8* tags, u16 len);
PppoeSession* fn_800A400C(u8* frame, u16 len);

void fn_800A2008(u8 status);
void fn_800A2410(EtherIf* e);
s32 fn_800A2E14(u16 type, s32 len);
void fn_800A2DD8(u8* frame, s32 len);

/* The link poll (a 100 ms timer task): the state counts once it has been
 * the same for the polls needed. */
void fn_800A1E6C(void) {
    s32 state;

    if (ETHGetLinkStateAsync(&state) == 1) {
        if (state != lbl_804D8CC8) {
            lbl_804D8CC8 = state;
            lbl_804D8CCC = 1;
        } else if (lbl_804D8CCC != 0) {
            lbl_804D8CCC++;
        }
        if (lbl_804D8CCC >= lbl_804D8CD0) {
            if (lbl_804D8CC8 == 1) {
                lbl_804D6B00 = 1;
            } else {
                lbl_804D6B00 = 0;
            }
            lbl_804D8CCC = 0;
            lbl_804D8CD0 = 10;
        }
    }
}

/* Queues a frame of len bytes. */
s32 fn_800A1F0C(OSMessageQueue* q, u8* frame, s32 len, s32 unused) {
    EtherDesc* d;
    s32 ok;

    d = fn_800A1C10(frame);
    if (d != 0) {
        d->mLen = len;
        ok = OSSendMessage(q, d, 0);
    } else {
        ok = 0;
    }
    if (ok == 1) {
        return 0;
    }
    return -1;
}

/* The send thread: sends each queued frame and waits for it. */
void fn_800A1F7C(void) {
    EtherDesc* d;
    void* done;
    u8* frame;
    s32 len;

    while (1) {
        OSReceiveMessage(&gEthQ.mSendQ, &d, 1);
        len = d->mLen;
        frame = d->mFrame;
        if (len > 0) {
            ETHSendAsync(frame, len, fn_800A2008);
            OSReceiveMessage(&lbl_804A7A50, &done, 1);
            lbl_804D8CDC--;
        }
        fn_800A1790(frame);
    }
}

/* A frame was sent. */
void fn_800A2008(u8 status) {
    lbl_804D8CDC++;
    OSSendMessage(&lbl_804A7A50, (void*)status, 0);
}

/* Dispatches a received frame by its protocol kind. */
#define ETH_DELIVER(kind, frame, len)                                   \
    switch (kind) {                                                     \
    case 1:                                                             \
        fn_8008398C(0, 1, (len) - 4, frame);                            \
        break;                                                          \
    case 2:                                                             \
        fn_800A1F0C(&q->mRecvQ, frame, (len) - 4, 1);                   \
        break;                                                          \
    }
#define ETH_DROP(kind, frame)                                           \
    switch (kind) {                                                     \
    case 1:                                                             \
        fn_8008398C(0, 1, 0, frame);                                    \
        break;                                                          \
    case 2:                                                             \
        fn_800A1790(frame);                                             \
        break;                                                          \
    }

/* A received frame: its protocol, then its destination. */
void fn_800A2048(EtherIf* e, u8* frame, s32 len) {
    EtherProto* p;
    u16* type;
    s32 i;
    EtherQueues* q;
    s32 j;
    EtherMulti* m;
    u16 kind;

    p = e->mProtos;
    type = (u16*)(frame + 0xC);
    kind = 0;
    i = 0;
    q = &gEthQ;
    for (; i < 5; i++, p++) {
        if (p->mKind != 0 && p->mType == *type) {
            kind = p->mKind;
            break;
        }
    }
    if (i == 5) {
        return;
    }
    if (fn_80074920(frame + 6, e, 6) == 0) {
        ETH_DROP(kind, frame);
        return;
    }
    if (frame[0] & 1) {
        if (fn_80074920(frame, lbl_804D9F48, 6) == 0) {
            ETH_DELIVER(kind, frame, len);
            return;
        }
        j = 0;
        m = e->mMulti;
        for (; j < 6; j++, m++) {
            if (m->mRefs > 0 && fn_80074920(frame, m->mAddr, 6) == 0) {
                ETH_DELIVER(kind, frame, len);
                return;
            }
        }
        ETH_DROP(kind, frame);
        return;
    }
    if (fn_80074920(frame, e, 6) != 0) {
        ETH_DROP(kind, frame);
        return;
    }
    ETH_DELIVER(kind, frame, len);
}

/* Registers a protocol (an ethertype and its kind). */
s16 fn_800A2390(EtherIf* e, s32 kind, u16 type) {
    EtherProto* p;
    s32 i;

    p = e->mProtos;
    for (i = 5; i != 0; i--, p++) {
        if (p->mKind != 0) {
            if (p->mType != type) {
                continue;
            }
            break;
        } else {
            p->mKind = kind;
            p->mType = type;
            e->mProtoCount++;
            if (e->mProtoCount > 0) {
                fn_800A2410(e);
            }
            return 0;
        }
    }
    return -1;
}

/* Gives the driver the registered ethertypes. */
void fn_800A2410(EtherIf* e) {
    u16* t;
    s32 n;
    s32 i;

    t = (u16*)e; /* walks from the struct base: stores at t[0x26] = mTypes */
    n = 0;
    for (i = 0; i < 5; i++) {
        if (e->mProtos[i].mKind != 0) {
            n++;
            t[0x26] = e->mProtos[i].mType;
            t++;
        }
    }
    for (i = n; i < 5; i++) {
        e->mTypes[n] = 0;
    }
    if (n > 0) {
        ETHSetProtoType(e->mTypes, n);
        ETHSetRecvCallback(fn_800A2E14, fn_800A2DD8);
    }
}

/* Stops: the poll, the send thread and the queued frames. */
void fn_800A254C(EtherIf* e) {
    EtherDesc* d;

    if (lbl_804D8CC4 != 0) {
        fn_8007456C(lbl_804D8CC4);
        fn_800745C8(lbl_804D8CC4);
        lbl_804D8CC4 = 0;
    }
    fn_80094C80(fn_800A1E6C);
    ETHSetRecvCallback(0, 0);
    for (;;) {
        if (OSReceiveMessage(&gEthQ.mSendQ, &d, 0) == 0) {
            break;
        }
        fn_800A1790(d->mFrame);
    }
    fn_800A1C18();
    lbl_804D6B00 = -1;
    lbl_804D8CC8 = 0;
    lbl_804D8CCC = 0;
    lbl_804D8CB8 = 0;
}

/* Starts: the adapter, its MAC and multicast addresses, the queues, the
 * send thread and the link poll. */
s16 fn_800A25F4(EtherIf* e) {
    s16 result;
    s32 i;
    EtherMulti* m;

    if (lbl_804D8CB8 == 1) {
        return 0;
    }
    fn_80074940(e, 0, sizeof(EtherIf));
    if (ETHInit(lbl_804D8CD8) != 1) {
        result = -1;
    } else {
        if (lbl_804D8CD4 != 0) {
            ETHSetMACAddr((u8*)lbl_804D8CD4);
        }
        ETHGetMACAddr(e->mMac);
        i = 0;
        m = e->mMulti;
        do {
            if (m->mRefs > 0) {
                ETHAddMulticastAddress(m->mAddr);
            }
            i++;
            m++;
        } while (i < 6);
        fn_800A2410(e);
        result = 0;
    }
    if (result < 0) {
        return -1;
    }
    if (fn_800A1C1C() < 0) {
        return -1;
    }
    OSInitMessageQueue(&gEthQ.mSendQ, gEthQ.mSendMsgs, 0x800);
    OSInitMessageQueue(&gEthQ.mRecvQ, gEthQ.mRecvMsgs, 0x800);
    OSInitMessageQueue(&gEthQ.mDoneQ, gEthQ.mDoneMsgs, 0xA);
    if (fn_80074614(fn_800A1F7C, &lbl_804D8CC4) < 0) {
        return -1;
    }
    fn_800745A8(lbl_804D8CC4);
    lbl_804D8CB8 = 1;
    lbl_804D6B00 = -1;
    lbl_804D8CC8 = 0;
    lbl_804D8CCC = 1;
    lbl_804D8CD0 = 1;
    fn_80094D08(100, 0, fn_800A1E6C, 1);
    return 0;
}

s16 fn_800A277C(void) {
    return 0;
}

/* Sends a frame of len bytes (copied into a new frame buffer). */
s32 fn_800A2784(void* data, int len) {
    s32 unused0; /* frame filler */
    u16 n;
    u8* frame;
    EtherDesc* d;

    frame = fn_800A19BC(n = len);
    if (frame == 0) {
        return -1;
    }
    fn_80074960(frame, data, n);
    d = fn_800A1C10(frame);
    if (d != 0) {
        d->mLen = n;
        OSSendMessage(&gEthQ.mSendQ, d, 0);
    }
    return 0;
}

void fn_800A2810(u8* frame) {
    fn_800A1790(frame);
}

/* Takes a received PPPoE discovery frame, if any. */
u16 fn_800A2830(u8** frame, s16* len) {
    EtherDesc* d;

    if (OSReceiveMessage(&lbl_804A5A30, &d, 0) == 1) {
        *frame = d->mFrame;
        *(u16*)len = d->mLen;
        return d->mLen;
    }
    return 0;
}

/* Closes PPPoE: unregisters its two ethertypes and drops the queued
 * discovery frames. */
s32 fn_800A28B0(void) {
    EtherQueues* q;
    EtherIf* e;
    EtherProto* p;
    s32 i;
    EtherDesc* d;
    s32 unused; /* the original's frame has a slot below d */

    q = &gEthQ;
    p = q->mEth.mProtos;
    e = &q->mEth;
    for (i = 5; i != 0; i--, p++) {
        if (p->mKind != 0 && p->mType == 0x8864) {
            p->mKind = 0;
            p->mType = 0;
            e->mProtoCount--;
            break;
        }
    }
    p = e->mProtos;
    for (i = 5; i != 0; i--, p++) {
        if (p->mKind != 0 && p->mType == 0x8863) {
            p->mKind = 0;
            p->mType = 0;
            e->mProtoCount--;
            break;
        }
    }
    for (;;) {
        if (OSReceiveMessage(&q->mRecvQ, &d, 0) == 0) {
            break;
        }
        fn_800A1790(d->mFrame);
    }
    if (lbl_804D8CBC == 0) {
        fn_800A254C(e);
    }
    lbl_804D8CC0 = 0;
    return 0;
}

/* Opens PPPoE: starts the adapter and registers the discovery and session
 * ethertypes; out gets our MAC and the broadcast address. */
s32 fn_800A29C0(u8* out) {
    if (fn_800A25F4(&gEth) < 0) {
        return -1;
    }
    fn_800A2390(&gEth, 2, 0x8863);
    fn_800A2390(&gEth, 2, 0x8864);
    fn_80074960(out, &gEth, 6);
    fn_80074960(out + 6, lbl_804D9F48, 6);
    lbl_804D8CC0 = 1;
    return 0;
}

/* The interface operations (for unk_80084800's IfOps). */
s32 fn_800A2A6C(s16 unit, u8* frame, s16 len) {
    s32 unused0; /* frame filler */
    s32 unused1; /* frame filler */
    int n;
    EtherDesc* d;

    if (len <= 0 || len > 0x5EA) {
        return -0x113;
    }
    if (len < 0x3C) {
        n = 0x3C;
    } else {
        n = len;
    }
    if (unit != 0) {
        return -0x113;
    }
    d = fn_800A1C10(frame);
    if (d != 0) {
        d->mLen = n;
        OSSendMessage(&gEthQ.mSendQ, d, 0);
    }
    return 0;
}

s32 fn_800A2AF8(s16 unit, u8* out) {
    u8* mac;

    if (unit != 0) {
        return -0x113;
    }
    mac = gEth.mMac;
    if (lbl_804D8CB8 == 0) {
        return -0x113;
    }
    fn_80074960(out, mac, 6);
    return 6;
}

/* Leaves a multicast address. */
s32 fn_800A2B58(s16 unit, u8* addr) {
    s32 unused0; /* frame filler */
    s32 i;
    EtherMulti* m;

    if (unit != 0) {
        return -0x113;
    }
    m = gEth.mMulti;
    i = 0;
    for (; i < 6; i++, m++) {
        if (m->mRefs > 0 && fn_80074920(m->mAddr, addr, 6) == 0) {
            m->mRefs--;
            return 0;
        }
    }
    return -0x113;
}

/* Joins a multicast address. */
s32 fn_800A2BFC(s16 unit, u8* addr) {
    s32 unused0; /* frame filler */
    s32 i;
    EtherMulti* free;
    EtherMulti* m;

    if (unit != 0) {
        return -0x113;
    }
    m = gEth.mMulti;
    i = 0;
    free = 0;
    for (; i < 6; i++, m++) {
        if (m->mRefs < 0) {
            return -0x113;
        }
        if (m->mRefs == 0) {
            if (free == 0) {
                free = m;
            }
        } else if (fn_80074920(m->mAddr, addr, 6) == 0) {
            m->mRefs++;
            return 0;
        }
    }
    if (free == 0) {
        return -0x113;
    }
    free->mRefs++;
    fn_80074960(free->mAddr, addr, 6);
    ETHAddMulticastAddress(addr);
    return 0;
}

/* Unregisters an ethertype. */
#pragma push
#pragma opt_propagation off
s32 fn_800A2D00(s16 unit, u16 type) {
    EtherIf* e;
    EtherProto* p;
    s32 i;
    s16 result;

    if (unit != 0) {
        return -0x113;
    }
    e = &gEth;
    p = e->mProtos;
    for (i = 5; i != 0; i--, p++) {
        if (p->mKind != 0 && p->mType == type) {
            result = 0;
            p->mKind = result;
            p->mType = result;
            e->mProtoCount--;
            goto done;
        }
    }
    result = -1;
done:
    if (result < 0) {
        return -0x113;
    }
    return 0;
}
#pragma pop

/* Registers an IP ethertype. */
s32 fn_800A2D80(s16 unit, u16 type) {
    EtherIf* e;

    if (unit != 0) {
        return -0x113;
    }
    e = &gEth;
    if (fn_800A2390(e, 1, type) < 0) {
        return -0x113;
    }
    return 0;
}

/* The driver's receive-done callback. */
void fn_800A2DD8(u8* frame, s32 len) {
    if (frame != 0) {
        fn_800A2048(&gEth, frame, len);
    }
}

/* The driver's receive-buffer callback: a buffer for a frame of len bytes
 * of the given ethertype. */
/* A frame buffer of len bytes for protocol type: from IP's receive
   slots or the buddy pool, by how the protocol was registered. */
s32 fn_800A2E14(u16 type, s32 len) {
    struct {
        u8 mAddrs[0xC];
        u16 mType;
    } hdr;
    EtherIf* e;
    s32 i;
    s32 buf;
    s32 unused; /* the original left one: it sizes the frame */

    e = &gEth;
    buf = 0;
    if (len <= 0 || len > 0x5EE) {
        return 0;
    }
    for (i = 0; i < e->mProtoCount; i++) {
        if (e->mProtos[i].mKind != 0 && e->mProtos[i].mType == type) {
            switch (e->mProtos[i].mKind) {
            case 1:
                hdr.mType = type;
                buf = fn_8008398C(0, 0, len - 4, (u8 *)&hdr);
                break;
            case 2:
                buf = (s32)fn_800A19BC(len);
                break;
            }
            break;
        }
    }
    return buf;
}

/* Closes the interface (PPPoE may keep the adapter running). */
void fn_800A2EF0(void) {
    EtherIf* e;

    e = &gEth;
    if (lbl_804D8CC0 == 0) {
        fn_800A254C(e);
    }
    lbl_804D8CBC = 0;
}

/* Opens the interface. */
s32 fn_800A2F2C(s16 unit) {
    EtherIf* e;

    if (unit != 0) {
        return -0x113;
    }
    e = &gEth;
    if (fn_800A25F4(e) < 0) {
        return -0x113;
    }
    lbl_804D8CBC = 1;
    return 0;
}

/* The link state: the poll's when known, else the driver's. */
s16 GetEtherLinkState(void) {
    s32 state;

    if (lbl_804D6B00 != -1) {
        return lbl_804D6B00;
    }
    if (ETHGetLinkStateAsync(&state) == 1) {
        if (state == 1) {
            return 1;
        }
        return 0;
    }
    return -1;
}

/* Builds the Ethernet and PPPoE headers of a frame; the frame's length
 * (at least 60 bytes). */
s16 fn_800A2FE0(u8* frame, u8* dst, u8* src, u16 ethertype, u8 code, u16 session, u16 len) {
    u8* f;
    u8 ver;
    u16 t;
    u16 id;
    u16 n;
    u8* pp;
    s16 size;

    f = frame;
    fn_80074960(f, dst, 6);
    fn_80074960(f + 6, src, 6);
    t = ethertype;
    fn_80074960(f + 0xC, &t, 2);
    pp = f + 0xE;
    ver = 0x11;
    fn_80074960(pp, &ver, 1);
    fn_80074960(pp + 1, &code, 1);
    id = session;
    fn_80074960(pp + 2, &id, 2);
    n = len;
    fn_80074960(pp + 4, &n, 2);
    size = len + 0x14;
    if (size < 0x3C) {
        size = 0x3C;
    }
    return size;
}
s16 fn_800A31EC(PppoeSession* s);
s16 fn_800A33F4(PppoeSession* s);

/* The end-of-list tag at p (4 bytes). */
static inline s16 PutEndTag(u8* p) {
    u16 t;
    u16 n;

    t = 0;
    fn_80074960(p, &t, 2);
    n = 0;
    fn_80074960(p + 2, &n, 2);
    return 4;
}

/* Builds the session's next discovery frame for its state. */
s16 fn_800A30B4(PppoeSession* s) {
    s16 len;
    u8* peer;
    u16 type;
    u8 code;

    switch (s->mState) {
    case 0:
    case 1:
        len = fn_800A33F4(s);
        if (len < 0) {
            return len;
        }
        peer = s->m1A;
        type = 0x8863;
        code = 9;
        break;
    case 2:
    case 3:
        len = fn_800A31EC(s);
        if (len < 0) {
            return len;
        }
        peer = s->mPeerMac;
        type = 0x8863;
        code = 0x19;
        break;
    case 5:
        if (s->mId == 0) {
            return -1;
        }
        if ((len = PutEndTag(s->mFrame + 0x14)) < 0) {
            return len;
        }
        peer = s->mPeerMac;
        type = 0x8863;
        code = 0xA7;
        break;
    default:
        return -1;
    }
    len = fn_800A2FE0(s->mFrame, peer, s->mMac, type, code, s->mId, len);
    s->mFrameLen = len;
    return len;
}

/* The PADR tags: the service name, the cookie, and the AC cookie and relay
 * ID the offer gave. */
s16 fn_800A31EC(PppoeSession* s) {
    u16 t0;
    u16 n0;
    u16 t1;
    u16 n1;
    u16 t2;
    u16 n2;
    u16 t3;
    u16 n3;
    u16 end0;
    u16 end1;
    u8* p;
    s16 len;
    s16 total;
    s16 cookie;
    s16 relay;

    p = s->mFrame + 0x14;
    t0 = 0x101;
    fn_80074960(p, &t0, 2);
    len = fn_800748E0(PPPOE_SERVICE(s));
    n0 = len;
    fn_80074960(p + 2, &n0, 2);
    p += 4;
    fn_80074960(p, PPPOE_SERVICE(s), len);
    total = len + 4;
    p += len;
    if (total < 0) {
        return -1;
    }
    t1 = 0x103;
    fn_80074960(p, &t1, 2);
    n1 = 8;
    fn_80074960(p + 2, &n1, 2);
    fn_80074960(p + 4, s->mCookie, 8);
    cookie = 0;
    p += 0xC;
    if (s->m28 != 0) {
        t2 = 0x104;
        fn_80074960(p, &t2, 2);
        n2 = s->m2C;
        fn_80074960(p + 2, &n2, 2);
        p += 4;
        fn_80074960(p, s->m28, (s16)s->m2C);
        cookie = s->m2C + 4;
        p += s->m2C;
    }
    if (cookie < 0) {
        return -1;
    }
    relay = 0;
    if (s->m30 != 0) {
        t3 = 0x110;
        fn_80074960(p, &t3, 2);
        n3 = s->m34;
        fn_80074960(p + 2, &n3, 2);
        p += 4;
        fn_80074960(p, s->m30, (s16)s->m34);
        relay = s->m34 + 4;
        p += s->m34;
    }
    if (relay < 0) {
        return -1;
    }
    end0 = 0;
    fn_80074960(p, &end0, 2);
    end1 = 0;
    fn_80074960(p + 2, &end1, 2);
    return total + 0xC + cookie + relay + 4;
}

s16 fn_800A35EC(u8** p, PppoeSession* s);

/* The PADI tags: the service name, the AC name, the cookie. */
s16 fn_800A33F4(PppoeSession* s) {
    u16 end1;
    u16 end0;
    u16 n0;
    u16 t1;
    u16 n1;
    u16 t0;
    u8* p;
    s16 len;
    s16 total;
    s16 ac;

    p = s->mFrame + 0x14;
    t0 = 0x101;
    fn_80074960(p, &t0, 2);
    p += 2;
    len = fn_800748E0(PPPOE_SERVICE(s));
    n0 = len;
    fn_80074960(p, &n0, 2);
    p += 2;
    fn_80074960(p, PPPOE_SERVICE(s), len);
    total = len + 4;
    p += len;
    if (total < 0) {
        return -1;
    }
    ac = fn_800A35EC(&p, s);
    if (ac < 0) {
        return -1;
    }
    t1 = 0x103;
    fn_80074960(p, &t1, 2);
    n1 = 8;
    p += 2;
    fn_80074960(p, &n1, 2);
    p += 2;
    fn_80074960(p, s->mCookie, 8);
    end0 = 0;
    p += 8;
    fn_80074960(p, &end0, 2);
    end1 = 0;
    p += 2;
    fn_80074960(p, &end1, 2);
    return total + ac + 0x10;
}

/* The end-of-list tag. */
s16 fn_800A3574(u8** p) {
    u16 t;
    u16 n;
    s16 unused1;
    s32 unused0;

    t = 0;
    fn_80074960(*p, &t, 2);
    *p += 2;
    n = 0;
    fn_80074960(*p, &n, 2);
    *p += 2;
    return 4;
}

/* The AC name tag, if the session has one. */
s16 fn_800A35EC(u8** p, PppoeSession* s) {
    u16 t;
    u16 n;
    int len;

    if (PPPOE_AC_NAME(s)[0] == 0) {
        return 0;
    }
    t = 0x102;
    fn_80074960(*p, &t, 2);
    *p += 2;
    len = fn_800748E0(PPPOE_AC_NAME(s));
    n = len;
    fn_80074960(*p, &n, 2);
    *p += 2;
    fn_80074960(*p, PPPOE_AC_NAME(s), len);
    *p += len;
    return len + 4;
}

/* The discovery timer: resends the session's frame or gives up. */
void fn_800A36AC(PppoeSession* s) {
    u16 type;
    u16 n;
    u8* p;
    s16 len;
    s16 retries;
    s32 timeout;

    switch (s->mState) {
    case 0:
        if (s->mRetries > 0) {
            if (fn_800A277C() >= 0) {
                if (s->m6 != 0) {
                    p = s->mFrame + 0x14;
                    type = 0xC021;
                    fn_80074960(p, &type, 2);
                    p[2] = 5;
                    p[3] = 1;
                    n = 4;
                    fn_80074960(p + 4, &n, 2);
                    s->mFrameLen = fn_800A2FE0(s->mFrame, s->mPeerMac, s->mMac, 0x8864, 0, s->mId, 6);
                    fn_800A2784(s->mFrame, s->mFrameLen);
                    len = fn_800A3574(&p);
                    if (len < 0) {
                        len = -1;
                    }
                    if (len >= 0) {
                        s->mFrameLen =
                            fn_800A2FE0(s->mFrame, s->mPeerMac, s->mMac, 0x8863, 0xA7, s->mId, len);
                        fn_800A2784(s->mFrame, s->mFrameLen);
                    }
                }
                s->mId = 0;
                if (fn_800A30B4(s) >= 0) {
                    fn_800A2784(s->mFrame, s->mFrameLen);
                    s->mState = 1;
                    fn_80073DF8(&s->mStart);
                    s->mTimeout = 3000;
                    s->mRetries = 2;
                    return;
                }
            }
            retries = s->mRetries;
            timeout = s->mTimeout;
            fn_80073DF8(&s->mStart);
            s->mTimeout = timeout;
            s->mRetries = retries - 1;
            return;
        }
        s->mTimeout = 0;
        s->mState = -1;
        return;
    case 1:
    case 3:
        if (s->mRetries > 0) {
            if (fn_800A30B4(s) >= 0) {
                fn_800A2784(s->mFrame, s->mFrameLen);
            }
            retries = s->mRetries;
            timeout = s->mTimeout * 2;
            fn_80073DF8(&s->mStart);
            s->mTimeout = timeout;
            s->mRetries = retries - 1;
            return;
        }
        s->mTimeout = 0;
        if (s->mState == 1) {
            s->m4 = 1;
        } else {
            s->m4 = 2;
        }
        s->mState = 5;
        break;
    }
}

s16 fn_800A3B84(PppoeSession* s, u8* tags, u16 len);
s16 fn_800A3C04(PppoeSession* s, u8* tags, u16 len);
s16 fn_800A3D28(PppoeSession* s, u8* tags, u16 len);

/* A received discovery frame: PADO (7), PADS (0x65) or PADT (0xA7). */
s16 fn_800A3904(u8* frame, u16 len) {
    u16 id;
    u8 code;
    u16 size;
    u8* pp;
    u8* tags;
    s16 result;
    PppoeSession* s;
    s32 unused0; /* frame filler */

    pp = frame + 0xE;
    tags = pp + 6;
    result = -1;
    fn_80074960(&size, pp + 4, 2);
    fn_80074960(&code, pp + 1, 1);
    switch (code) {
    case 7:
        s = fn_800A3F0C(tags, size);
        if (s == 0) {
            result = 0;
        } else if (s->mState != 1) {
            result = 0;
        } else {
            fn_80074960(s->mRx, frame, len);
            s->mRxLen = len;
            if (fn_800A3D28(s, s->mRx + 0x14, size) <= 0) {
                result = 0;
            } else {
                s->mTimeout = 0;
                s->mPeerMac = s->mRx + 6;
                s->mState = 2;
                result = fn_800A30B4(s);
                if (result >= 0) {
                    result = fn_800A2784(s->mFrame, s->mFrameLen);
                    if (result == 0) {
                        s->mState = 3;
                        fn_80073DF8(&s->mStart);
                        s->mTimeout = 3000;
                        s->mRetries = 2;
                    }
                }
            }
        }
        break;
    case 0x65:
        s = fn_800A3F0C(tags, size);
        if (s == 0) {
            result = 0;
        } else if (s->mState != 3) {
            result = 0;
        } else {
            result = fn_800A3C04(s, tags, size);
            if (result != 0) {
                if (result < 0) {
                    s->mTimeout = 0;
                    if (s->mState != -1) {
                        fn_800A28B0();
                    }
                    s->mState = -1;
                } else {
                    s->mTimeout = 0;
                    fn_80074960(&id, pp + 2, 2);
                    s->mId = id;
                    s->mState = 4;
                }
            }
        }
        break;
    case 0xA7:
        s = fn_800A400C(frame, len);
        if (s == 0) {
            result = 0;
        } else {
            result = 0;
            s->mTimeout = 0;
            fn_800A3B84(s, tags, size);
            if (s->mState == 4) {
                s->mState = 5;
                if (fn_800A30B4(s) >= 0) {
                    result = fn_800A2784(s->mFrame, s->mFrameLen);
                }
            } else {
                if (s->mState != -1) {
                    fn_800A28B0();
                }
                s->mState = -1;
                result = 0;
            }
        }
        break;
    }
    return result;
}

/* A PADT's tags (only walked). */
s16 fn_800A3B84(PppoeSession* s, u8* tags, u16 len) {
    u8* p;
    u16 type;
    u16 size;
    s32 unused0; /* frame filler */

    p = tags;
    while (len != 0) {
        fn_80074960(&type, p, 2);
        if (type == 0) {
            break;
        }
        fn_80074960(&size, p + 2, 2);
        p += size + 4;
        len -= size + 4;
    }
    return 0;
}

/* A PADS's tags: the relay ID, or an error (service, AC system, generic). */
s16 fn_800A3C04(PppoeSession* s, u8* tags, u16 len) {
    u16 type;
    u16 size;
    s32 result;

    result = 1;
    while (len != 0) {
        fn_80074960(&type, tags, 2);
        if (type == 0) {
            break;
        }
        fn_80074960(&size, tags + 2, 2);
        switch (type) {
        case 0x110:
            s->m30 = tags + 4;
            s->m34 = size;
            break;
        case 0x201:
            s->m4 = 3;
            result = -1;
            goto out;
        case 0x202:
            s->m4 = 4;
            result = -1;
            goto out;
        case 0x203:
            s->m4 = 5;
            result = -1;
            goto out;
        }
        tags += size + 4;
        len -= size + 4;
    }
out:
    return result;
}

/* A PADO's tags: does it offer our service (and AC name)? Takes its AC
 * cookie and relay ID. */
s16 fn_800A3D28(PppoeSession* s, u8* tags, u16 len) {
    u16 type;
    u16 size;
    s16 result;
    u8* data;

    result = 0;
    s->mServiceOk = 1;
    if (PPPOE_SERVICE(s)[0] != 0) {
        s->mServiceOk = 0;
    }
    s->mAcNameOk = 1;
    if (PPPOE_AC_NAME(s)[0] != 0) {
        s->mAcNameOk = 0;
    }
    while (len != 0) {
        fn_80074960(&type, tags, 2);
        if (type == 0) {
            break;
        }
        fn_80074960(&size, tags + 2, 2);
        data = tags + 4;
        switch (type) {
        case 0x101:
            if (PPPOE_SERVICE(s)[0] != 0 &&
                fn_80074920(PPPOE_SERVICE(s), data, fn_800748E0(PPPOE_SERVICE(s))) == 0) {
                s->mServiceOk = 1;
            }
            break;
        case 0x102:
            if (PPPOE_AC_NAME(s)[0] != 0 &&
                fn_80074920(PPPOE_AC_NAME(s), data, fn_800748E0(PPPOE_AC_NAME(s))) == 0) {
                s->mAcNameOk = 1;
            }
            break;
        case 0x104:
            s->m28 = data;
            s->m2C = size;
            break;
        case 0x110:
            s->m30 = data;
            s->m34 = size;
            break;
        case 0x201:
            result = -1;
            goto out;
        case 0x202:
            result = -1;
            goto out;
        case 0x203:
            result = -1;
            goto out;
        }
        tags += size + 4;
        len -= size + 4;
    }
out:
    if (result == 0 && s->mServiceOk != 0 && s->mAcNameOk != 0) {
        result = 1;
    }
    return result;
}
