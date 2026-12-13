/* AVE-TCP: the Ethernet driver glue over the SDK's ETH library, and PPPoE
 * discovery. Frames to send queue as descriptors to a send thread; received
 * ones are dispatched by their ethertype (registered protocols: kind 1 is
 * IP, delivered to the IP layer, kind 2 is PPPoE discovery, queued for the
 * discovery code) and destination (our MAC, broadcast or a joined multicast
 * address); the link state is polled by a 100 ms timer task. Then the PPPoE
 * discovery stage: PADI/PADO/PADR/PADS/PADT and their tags. */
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
extern s32 gModuleInitFlag; /* started */
extern s32 gDixInitFlag; /* opened as an interface */
extern s32 gPppoeInitFlag; /* opened for PPPoE */
extern void* gSendThreadId; /* the send thread */
extern s32 gLinkCurrentStatus; /* the last link state */
extern u32 gLinkStatusCount; /* polls with the same state */
extern u32 gLinkStatusThresh; /* polls needed */
extern u32 gDummyMAC;
extern s32 gNegoMode; /* the adapter mode */
extern s32 cbcnt; /* frames being sent */
extern u8 lbl_804D9F48[6]; /* ff:ff:ff:ff:ff:ff */

s32 AT_memcmp(const void* a, const void* b, u32 size); /* compares bytes */
void AT_memset(void* dst, s32 c, u32 size);           /* fills bytes */
s16 AT_strlen(const u8* s);                           /* a string's length */
s16 AT_CreateTask(void (*entry)(void), void** thread);    /* makes a thread */
void AT_StartTask(void* thread);                         /* starts a thread */
void AT_TerminateTask(void* arg0);
void AT_DeleteTask(void* thread);
void AT_GetCurrentMiliSec(s32* start);                           /* the time now */
s32 AT_DixReceive(s32 a, s32 b, s32 len, u8* frame);      /* hands a frame to IP */
void AT_TASK_ResetTimer(void (*task)(void));                   /* stops a timer task */
void AT_TASK_SetTimer(s32 ms, s32 a, void (*task)(void), s32 b); /* starts one */
void AT_GC_FreeBuffer(u8* frame);                            /* frees a frame */
u8* AT_GC_AllocBuffer(u32 len);                               /* allocates one */
EtherDesc* AT_GC_SeekBufstr(u8* frame);                      /* its descriptor */
s16 AT_GC_BufferInit(void);
void AT_GC_BufferTerm(void);
PppoeSession* searchSessionByHostUniqTag(u8* tags, u16 len);
PppoeSession* searchSessionBySessionId(u8* frame, u16 len);

void ether_send_callback(u8 status);
void set_proto_type(EtherIf* e);
s32 eth_receiver0(u16 type, s32 len);
void eth_receiver1(u8* frame, s32 len);

/* The link poll (a 100 ms timer task): the state counts once it has been
 * the same for the polls needed. */
void getLinkStatus(void) {
    s32 state;

    if (ETHGetLinkStateAsync(&state) == 1) {
        if (state != gLinkCurrentStatus) {
            gLinkCurrentStatus = state;
            gLinkStatusCount = 1;
        } else if (gLinkStatusCount != 0) {
            gLinkStatusCount++;
        }
        if (gLinkStatusCount >= gLinkStatusThresh) {
            if (gLinkCurrentStatus == 1) {
                lbl_804D6B00 = 1;
            } else {
                lbl_804D6B00 = 0;
            }
            gLinkStatusCount = 0;
            gLinkStatusThresh = 10;
        }
    }
}



/* Queues a frame of len bytes. */
s32 enq_packet(OSMessageQueue* q, u8* frame, s32 len, s32 unused) {
    EtherDesc* d;
    s32 ok;

    d = AT_GC_SeekBufstr(frame);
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
void ether_send_thread(void) {
    EtherDesc* d;
    void* done;
    u8* frame;
    s32 len;

    while (1) {
        OSReceiveMessage(&gEthQ.mSendQ, &d, 1);
        len = d->mLen;
        frame = d->mFrame;
        if (len > 0) {
            ETHSendAsync(frame, len, ether_send_callback);
            OSReceiveMessage(&lbl_804A7A50, &done, 1);
            cbcnt--;
        }
        AT_GC_FreeBuffer(frame);
    }
}



/* A frame was sent. */
void ether_send_callback(u8 status) {
    cbcnt++;
    OSSendMessage(&lbl_804A7A50, (void*)status, 0);
}


/* Dispatches a received frame by its protocol kind. */
#define ETH_DELIVER(kind, frame, len)                                   \
    switch (kind) {                                                     \
    case 1:                                                             \
        AT_DixReceive(0, 1, (len) - 4, frame);                            \
        break;                                                          \
    case 2:                                                             \
        enq_packet(&q->mRecvQ, frame, (len) - 4, 1);                   \
        break;                                                          \
    }
#define ETH_DROP(kind, frame)                                           \
    switch (kind) {                                                     \
    case 1:                                                             \
        AT_DixReceive(0, 1, 0, frame);                                    \
        break;                                                          \
    case 2:                                                             \
        AT_GC_FreeBuffer(frame);                                             \
        break;                                                          \
    }


/* A received frame: its protocol, then its destination. */
void check_dix_header(EtherIf* e, u8* frame, s32 len) {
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
    if (AT_memcmp(frame + 6, e, 6) == 0) {
        ETH_DROP(kind, frame);
        return;
    }
    if (frame[0] & 1) {
        if (AT_memcmp(frame, lbl_804D9F48, 6) == 0) {
            ETH_DELIVER(kind, frame, len);
            return;
        }
        j = 0;
        m = e->mMulti;
        for (; j < 6; j++, m++) {
            if (m->mRefs > 0 && AT_memcmp(frame, m->mAddr, 6) == 0) {
                ETH_DELIVER(kind, frame, len);
                return;
            }
        }
        ETH_DROP(kind, frame);
        return;
    }
    if (AT_memcmp(frame, e, 6) != 0) {
        ETH_DROP(kind, frame);
        return;
    }
    ETH_DELIVER(kind, frame, len);
}



/* Registers a protocol (an ethertype and its kind). */
s16 receive_packet(EtherIf* e, s32 kind, u16 type) {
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
                set_proto_type(e);
            }
            return 0;
        }
    }
    return -1;
}



/* Gives the driver the registered ethertypes. */
void set_proto_type(EtherIf* e) {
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
        ETHSetRecvCallback(eth_receiver0, eth_receiver1);
    }
}



/* Stops: the poll, the send thread and the queued frames. */
void module_terminate(EtherIf* e) {
    EtherDesc* d;

    if (gSendThreadId != 0) {
        AT_TerminateTask(gSendThreadId);
        AT_DeleteTask(gSendThreadId);
        gSendThreadId = 0;
    }
    AT_TASK_ResetTimer(getLinkStatus);
    ETHSetRecvCallback(0, 0);
    for (;;) {
        if (OSReceiveMessage(&gEthQ.mSendQ, &d, 0) == 0) {
            break;
        }
        AT_GC_FreeBuffer(d->mFrame);
    }
    AT_GC_BufferTerm();
    lbl_804D6B00 = -1;
    gLinkCurrentStatus = 0;
    gLinkStatusCount = 0;
    gModuleInitFlag = 0;
}



/* Starts: the adapter, its MAC and multicast addresses, the queues, the
 * send thread and the link poll. */
s16 module_initialize(EtherIf* e) {
    s16 result;
    s32 i;
    EtherMulti* m;

    if (gModuleInitFlag == 1) {
        return 0;
    }
    AT_memset(e, 0, sizeof(EtherIf));
    if (ETHInit(gNegoMode) != 1) {
        result = -1;
    } else {
        if (gDummyMAC != 0) {
            ETHSetMACAddr((u8*)gDummyMAC);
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
        set_proto_type(e);
        result = 0;
    }
    if (result < 0) {
        return -1;
    }
    if (AT_GC_BufferInit() < 0) {
        return -1;
    }
    OSInitMessageQueue(&gEthQ.mSendQ, gEthQ.mSendMsgs, 0x800);
    OSInitMessageQueue(&gEthQ.mRecvQ, gEthQ.mRecvMsgs, 0x800);
    OSInitMessageQueue(&gEthQ.mDoneQ, gEthQ.mDoneMsgs, 0xA);
    if (AT_CreateTask(ether_send_thread, &gSendThreadId) < 0) {
        return -1;
    }
    AT_StartTask(gSendThreadId);
    gModuleInitFlag = 1;
    lbl_804D6B00 = -1;
    gLinkCurrentStatus = 0;
    gLinkStatusCount = 1;
    gLinkStatusThresh = 1;
    AT_TASK_SetTimer(100, 0, getLinkStatus, 1);
    return 0;
}



s16 pppoendi_status(void) {
    return 0;
}



/* Sends a frame of len bytes (copied into a new frame buffer). */
s32 pppoendi_ethSend(void* data, int len) {
    s32 unused0; /* frame filler */
    u16 n;
    u8* frame;
    EtherDesc* d;

    frame = AT_GC_AllocBuffer(n = len);
    if (frame == 0) {
        return -1;
    }
    AT_memcpy(frame, data, n);
    d = AT_GC_SeekBufstr(frame);
    if (d != 0) {
        d->mLen = n;
        OSSendMessage(&gEthQ.mSendQ, d, 0);
    }
    return 0;
}



void pppoendi_relPacket(u8* frame) {
    AT_GC_FreeBuffer(frame);
}



/* Takes a received PPPoE discovery frame, if any. */
u16 pppoendi_getPacket(u8** frame, s16* len) {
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
s32 pppoendi_dispEthernet(void) {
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
        AT_GC_FreeBuffer(d->mFrame);
    }
    if (gDixInitFlag == 0) {
        module_terminate(e);
    }
    gPppoeInitFlag = 0;
    return 0;
}



/* Opens PPPoE: starts the adapter and registers the discovery and session
 * ethertypes; out gets our MAC and the broadcast address. */
s32 pppoendi_initEthernet(u8* out) {
    if (module_initialize(&gEth) < 0) {
        return -1;
    }
    receive_packet(&gEth, 2, 0x8863);
    receive_packet(&gEth, 2, 0x8864);
    AT_memcpy(out, &gEth, 6);
    AT_memcpy(out + 6, lbl_804D9F48, 6);
    gPppoeInitFlag = 1;
    return 0;
}



/* The interface operations (for dl's IfOps). */
s32 dixif_send(s16 unit, u8* frame, s16 len) {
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
    d = AT_GC_SeekBufstr(frame);
    if (d != 0) {
        d->mLen = n;
        OSSendMessage(&gEthQ.mSendQ, d, 0);
    }
    return 0;
}



s32 dixif_get_macaddress(s16 unit, u8* out) {
    u8* mac;

    if (unit != 0) {
        return -0x113;
    }
    mac = gEth.mMac;
    if (gModuleInitFlag == 0) {
        return -0x113;
    }
    AT_memcpy(out, mac, 6);
    return 6;
}



/* Leaves a multicast address. */
s32 dixif_rm_multicast(s16 unit, u8* addr) {
    s32 unused0; /* frame filler */
    s32 i;
    EtherMulti* m;

    if (unit != 0) {
        return -0x113;
    }
    m = gEth.mMulti;
    i = 0;
    for (; i < 6; i++, m++) {
        if (m->mRefs > 0 && AT_memcmp(m->mAddr, addr, 6) == 0) {
            m->mRefs--;
            return 0;
        }
    }
    return -0x113;
}



/* Joins a multicast address. */
s32 dixif_set_multicast(s16 unit, u8* addr) {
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
        } else if (AT_memcmp(m->mAddr, addr, 6) == 0) {
            m->mRefs++;
            return 0;
        }
    }
    if (free == 0) {
        return -0x113;
    }
    free->mRefs++;
    AT_memcpy(free->mAddr, addr, 6);
    ETHAddMulticastAddress(addr);
    return 0;
}



/* Unregisters an ethertype. */
#pragma push
#pragma opt_propagation off
s32 dixif_close_type(s16 unit, u16 type) {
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
s32 dixif_receive_type(s16 unit, u16 type) {
    EtherIf* e;

    if (unit != 0) {
        return -0x113;
    }
    e = &gEth;
    if (receive_packet(e, 1, type) < 0) {
        return -0x113;
    }
    return 0;
}



/* The driver's receive-done callback. */
void eth_receiver1(u8* frame, s32 len) {
    if (frame != 0) {
        check_dix_header(&gEth, frame, len);
    }
}



/* The driver's receive-buffer callback: a buffer for a frame of len bytes
 * of the given ethertype. */
/* A frame buffer of len bytes for protocol type: from IP's receive
   slots or the buddy pool, by how the protocol was registered. */
s32 eth_receiver0(u16 type, s32 len) {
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
                buf = AT_DixReceive(0, 0, len - 4, (u8 *)&hdr);
                break;
            case 2:
                buf = (s32)AT_GC_AllocBuffer(len);
                break;
            }
            break;
        }
    }
    return buf;
}



/* Closes the interface (PPPoE may keep the adapter running). */
void dixif_term(void) {
    EtherIf* e;

    e = &gEth;
    if (gPppoeInitFlag == 0) {
        module_terminate(e);
    }
    gDixInitFlag = 0;
}



/* Opens the interface. */
s32 dixif_init(s16 unit) {
    EtherIf* e;

    if (unit != 0) {
        return -0x113;
    }
    e = &gEth;
    if (module_initialize(e) < 0) {
        return -0x113;
    }
    gDixInitFlag = 1;
    return 0;
}



/* The link state: the poll's when known, else the driver's. */
s16 AT_LinkUpStatus(void) {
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
