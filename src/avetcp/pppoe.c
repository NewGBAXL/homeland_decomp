/* AVE-TCP: the Ethernet driver glue over the SDK's ETH library, and PPPoE
 * discovery. Frames to send queue as descriptors to a send thread; received
 * ones are dispatched by their ethertype (registered protocols: kind 1 is
 * IP, delivered to the IP layer, kind 2 is PPPoE discovery, queued for the
 * discovery code) and destination (our MAC, broadcast or a joined multicast
 * address); the link state is polled by a 100 ms timer task. Then the PPPoE
 * discovery stage: PADI/PADO/PADR/PADS/PADT and their tags. */
#include "avetcp/avetcp.h"
#include "ethif.h"
#include "pppoe.h"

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

#define gEthQ gSendQueue
#define gEth Dcb

s32 AT_memcmp(const void* a, const void* b, u32 size); /* compares bytes */
void AT_memset(void* dst, s32 c, u32 size);           /* fills bytes */
u32 AT_strlen(const u8* s);                           /* a string's length (strlen) */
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

u8 PoeNiInfo[0xc];
PppoeSession PoeSession[1];

/* Builds the Ethernet and PPPoE headers of a frame; the frame's length
 * (at least 60 bytes). */
s16 createHeader(u8* frame, u8* dst, u8* src, u16 ethertype, u8 code, u16 session, u16 len) {
    u8* f;
    u8 ver;
    u16 t;
    u16 id;
    u16 n;
    u8* pp;
    s16 size;

    f = frame;
    AT_memcpy(f, dst, 6);
    AT_memcpy(f + 6, src, 6);
    t = ethertype;
    AT_memcpy(f + 0xC, &t, 2);
    pp = f + 0xE;
    ver = 0x11;
    AT_memcpy(pp, &ver, 1);
    AT_memcpy(pp + 1, &code, 1);
    id = session;
    AT_memcpy(pp + 2, &id, 2);
    n = len;
    AT_memcpy(pp + 4, &n, 2);
    size = len + 0x14;
    if (size < 0x3C) {
        size = 0x3C;
    }
    return size;
}

s16 createPADR(PppoeSession* s);
s16 createPADI(PppoeSession* s);
s16 pppoendi_ethSend(void* frame, u16 len); /* ethif.c */
void pppoendi_dispEthernet(int a); /* ethif.c; given 0, as in pppoe_2 */

/* The end-of-list tag at p (4 bytes). */
static inline s16 PutEndTag(u8* p) {
    u16 t;
    u16 n;

    s16 len = 0;

    t = 0;
    AT_memcpy(p, &t, 2);
    p += 2;
    len += 2;
    n = 0;
    AT_memcpy(p, &n, 2);
    len += 2;
    return len;
}


/* Builds the session's next discovery frame for its state.
 * NONMATCHING (98.5%): for the PADT the original materializes len (4) again
 * after the check, freeing r3 for the 0x8863 constant. */
s16 createPacket(PppoeSession* s) {
    s16 len;
    u8* peer;
    u16 type;
    u8 code;
    u8* p;

    switch (s->mState) {
    case 0:
    case 1:
        len = createPADI(s);
        if (len < 0) {
            goto out;
        }
        peer = s->m1A;
        type = 0x8863;
        code = 9;
        break;
    case 2:
    case 3:
        len = createPADR(s);
        if (len < 0) {
            goto out;
        }
        peer = s->mPeerMac;
        type = 0x8863;
        code = 0x19;
        break;
    case 5:
        if (s->mId == 0) {
            return -1;
        }
        p = s->mFrame + 0x14;
        if ((len = PutEndTag(p)) < 0) {
            goto out;
        }
        peer = s->mPeerMac;
        type = 0x8863;
        code = 0xA7;
        break;
    default:
        return -1;
    }
    len = createHeader(s->mFrame, peer, s->mMac, type, code, s->mId, len);
    s->mFrameLen = len;
out:
    return len;
}



/* The PADR tags: the service name, the cookie, and the AC cookie and relay
 * ID the offer gave. */
s16 createPADR(PppoeSession* s) {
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
    s16 total;
    s16 len;
    s16 cookie;
    s16 relay;

    p = s->mFrame + 0x14;
    t0 = 0x101;
    AT_memcpy(p, &t0, 2);
    len = AT_strlen(PPPOE_SERVICE(s));
    n0 = len;
    AT_memcpy(p + 2, &n0, 2);
    p += 4;
    AT_memcpy(p, PPPOE_SERVICE(s), len);
    total = len + 4;
    p += len;
    if (total < 0) {
        return -1;
    }
    t1 = 0x103;
    AT_memcpy(p, &t1, 2);
    n1 = 8;
    AT_memcpy(p + 2, &n1, 2);
    AT_memcpy(p + 4, s->mCookie, 8);
    cookie = 0;
    total += 0xC;
    p += 0xC;
    if (s->m28 != 0) {
        t2 = 0x104;
        AT_memcpy(p, &t2, 2);
        n2 = s->m2C;
        AT_memcpy(p + 2, &n2, 2);
        p += 4;
        AT_memcpy(p, s->m28, s->m2C);
        cookie = s->m2C + 4;
        p += s->m2C;
    }
    if (cookie < 0) {
        return -1;
    }
    total += cookie;
    relay = 0;
    if (s->m30 != 0) {
        t3 = 0x110;
        AT_memcpy(p, &t3, 2);
        n3 = s->m34;
        AT_memcpy(p + 2, &n3, 2);
        p += 4;
        AT_memcpy(p, s->m30, s->m34);
        relay = s->m34 + 4;
        p += s->m34;
    }
    if (relay < 0) {
        return -1;
    }
    total += relay;
    end0 = 0;
    AT_memcpy(p, &end0, 2);
    end1 = 0;
    AT_memcpy(p + 2, &end1, 2);
    return total + 4;
}


s16 createAcNameTag(u8** p, PppoeSession* s);


/* The PADI tags: the service name, the AC name, the cookie. */
s16 createPADI(PppoeSession* s) {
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
    AT_memcpy(p, &t0, 2);
    p += 2;
    len = AT_strlen(PPPOE_SERVICE(s));
    n0 = len;
    AT_memcpy(p, &n0, 2);
    p += 2;
    AT_memcpy(p, PPPOE_SERVICE(s), len);
    total = len + 4;
    p += len;
    if (total < 0) {
        return -1;
    }
    ac = createAcNameTag(&p, s);
    if (ac < 0) {
        return -1;
    }
    total += ac;
    t1 = 0x103;
    AT_memcpy(p, &t1, 2);
    n1 = 8;
    p += 2;
    AT_memcpy(p, &n1, 2);
    p += 2;
    AT_memcpy(p, s->mCookie, 8);
    end0 = 0;
    p += 8;
    AT_memcpy(p, &end0, 2);
    end1 = 0;
    p += 2;
    AT_memcpy(p, &end1, 2);
    return total + 0x10;
}



/* The end-of-list tag (s unused; the tag writers share a signature, and
 * timeoutproc passes it). */
s16 createEndOfListTag(u8** p, PppoeSession* s) {
    u16 t;
    u16 n;
    s16 unused0; /* sizes the original frame */

    t = 0;
    AT_memcpy(*p, &t, 2);
    *p += 2;
    n = 0;
    AT_memcpy(*p, &n, 2);
    *p += 2;
    return 4;
}



/* The AC name tag, if the session has one. */
s16 createAcNameTag(u8** p, PppoeSession* s) {
    u16 t;
    u16 n;
    s16 len;

    if (PPPOE_AC_NAME(s)[0] == 0) {
        return 0;
    }
    t = 0x102;
    AT_memcpy(*p, &t, 2);
    *p += 2;
    len = AT_strlen(PPPOE_AC_NAME(s));
    n = len;
    AT_memcpy(*p, &n, 2);
    *p += 2;
    AT_memcpy(*p, PPPOE_AC_NAME(s), len);
    *p += len;
    return len + 4;
}



s16 pppoendi_status(void); /* ethif.c: the link state (< 0: down) */

/* Restarts the session's timer: timeout ms, retries left. */
static inline void PoeRestart(PppoeSession* s, s32 timeout, s16 retries) {
    AT_GetCurrentMiliSec(&s->mStart);
    s->mTimeout = timeout;
    s->mRetries = retries;
}

/* An LCP Terminate-Request (code 5, id 1) in a session frame. */
static inline void PoeSendLcpTerm(PppoeSession* s) {
    u16 type;
    u16 n;
    u8* p;

    p = s->mFrame + 0x14;
    type = 0xC021;
    AT_memcpy(p, &type, 2);
    p[2] = 5;
    p[3] = 1;
    n = 4;
    AT_memcpy(p + 4, &n, 2);
    s->mFrameLen = createHeader(s->mFrame, s->mPeerMac, s->mMac, 0x8864, 0, s->mId, 6);
    pppoendi_ethSend(s->mFrame, s->mFrameLen);
}

/* A PADT for the session. */
static inline void PoeSendPadt(PppoeSession* s) {
    u8* p;
    s16 len;

    p = s->mFrame + 0x14;
    len = createEndOfListTag(&p, s);
    if (len < 0) {
        len = -1;
    }
    if (len >= 0) {
        s->mFrameLen = createHeader(s->mFrame, s->mPeerMac, s->mMac, 0x8863, 0xA7, s->mId, len);
        pppoendi_ethSend(s->mFrame, s->mFrameLen);
    }
}

/* The discovery timer: resends the session's frame or gives up.
 * NONMATCHING (94%): its frame is 8 bytes bigger in the original. */
void timeoutproc(PppoeSession* s) {
    switch (s->mState) {
    case 0:
        if (s->mRetries > 0) {
            if (pppoendi_status() >= 0) {
                if (s->m6 != 0) {
                    PoeSendLcpTerm(s);
                    PoeSendPadt(s);
                }
                s->mId = 0;
                if (createPacket(s) >= 0) {
                    pppoendi_ethSend(s->mFrame, s->mFrameLen);
                    s->mState = 1;
                    PoeRestart(s, 3000, 2);
                    return;
                }
            }
            PoeRestart(s, s->mTimeout, s->mRetries - 1);
            return;
        }
        s->mTimeout = 0;
        s->mState = -1;
        return;
    case 1:
    case 3:
        if (s->mRetries > 0) {
            if (createPacket(s) >= 0) {
                pppoendi_ethSend(s->mFrame, s->mFrameLen);
            }
            PoeRestart(s, s->mTimeout * 2, s->mRetries - 1);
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
    case 2:
    case 4:
    case 5:
        break;
    }
}


s16 parsePADTTag(PppoeSession* s, u8* tags, u16 len);
s16 parsePADSTag(PppoeSession* s, u8* tags, u16 len);
s16 parsePADOTag(PppoeSession* s, u8* tags, u16 len);


/* A received discovery frame: PADO (7), PADS (0x65) or PADT (0xA7). */
s16 discoveryRecv(u8* frame, u16 len) {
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
    AT_memcpy(&size, pp + 4, 2);
    AT_memcpy(&code, pp + 1, 1);
    switch (code) {
    case 7:
        s = searchSessionByHostUniqTag(tags, size);
        if (s == 0) {
            result = 0;
        } else if (s->mState != 1) {
            result = 0;
        } else {
            AT_memcpy(s->mRx, frame, len);
            s->mRxLen = len;
            if (parsePADOTag(s, s->mRx + 0x14, size) <= 0) {
                result = 0;
            } else {
                s->mTimeout = 0;
                s->mPeerMac = s->mRx + 6;
                s->mState = 2;
                result = createPacket(s);
                if (result >= 0) {
                    result = pppoendi_ethSend(s->mFrame, s->mFrameLen);
                    if (result == 0) {
                        s->mState = 3;
                        AT_GetCurrentMiliSec(&s->mStart);
                        s->mTimeout = 3000;
                        s->mRetries = 2;
                    }
                }
            }
        }
        break;
    case 0x65:
        s = searchSessionByHostUniqTag(tags, size);
        if (s == 0) {
            result = 0;
        } else if (s->mState != 3) {
            result = 0;
        } else {
            result = parsePADSTag(s, tags, size);
            if (result != 0) {
                if (result < 0) {
                    s->mTimeout = 0;
                    if (s->mState != -1) {
                        pppoendi_dispEthernet(0);
                    }
                    s->mState = -1;
                } else {
                    s->mTimeout = 0;
                    AT_memcpy(&id, pp + 2, 2);
                    s->mId = id;
                    s->mState = 4;
                }
            }
        }
        break;
    case 0xA7:
        s = searchSessionBySessionId(frame, len);
        if (s == 0) {
            result = 0;
        } else {
            result = 0;
            s->mTimeout = 0;
            parsePADTTag(s, tags, size);
            if (s->mState == 4) {
                s->mState = 5;
                if (createPacket(s) < 0) {
                    break;
                }
                result = pppoendi_ethSend(s->mFrame, s->mFrameLen);
            } else {
                if (s->mState != -1) {
                    pppoendi_dispEthernet(0);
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
s16 parsePADTTag(PppoeSession* s, u8* tags, u16 len) {
    u8* p;
    u16 type;
    u16 size;
    s32 unused0; /* frame filler */

    p = tags;
    while (len != 0) {
        AT_memcpy(&type, p, 2);
        if (type == 0) {
            break;
        }
        AT_memcpy(&size, p + 2, 2);
        p += size + 4;
        len -= size + 4;
    }
    return 0;
}



/* A PADS's tags: the relay ID, or an error (service, AC system, generic).
 * NONMATCHING (91%): the original's switch tests 0x110 first, then 0x202.
 * Here the tree splits at 0x201 first. More break-only cases (0x101-0x105)
 * and reordering the cases didn't change that. tags and len also get each
 * other's registers. */
s16 parsePADSTag(PppoeSession* s, u8* tags, u16 len) {
    u16 type;
    u16 size;
    s16 result;
    u8* data;

    result = 1;
    while (len != 0) {
        AT_memcpy(&type, tags, 2);
        if (type == 0) {
            break;
        }
        AT_memcpy(&size, tags + 2, 2);
        data = tags + 4;
        switch (type) {
        case 0x102:
            break;
        case 0x110:
            s->m30 = data;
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
s16 parsePADOTag(PppoeSession* s, u8* tags, u16 len) {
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
        AT_memcpy(&type, tags, 2);
        if (type == 0) {
            break;
        }
        AT_memcpy(&size, tags + 2, 2);
        data = tags + 4;
        switch (type) {
        case 0x101:
            if (PPPOE_SERVICE(s)[0] != 0 &&
                AT_memcmp(PPPOE_SERVICE(s), data, AT_strlen(PPPOE_SERVICE(s))) == 0) {
                s->mServiceOk = 1;
            }
            break;
        case 0x102:
            if (PPPOE_AC_NAME(s)[0] != 0 &&
                AT_memcmp(PPPOE_AC_NAME(s), data, AT_strlen(PPPOE_AC_NAME(s))) == 0) {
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
