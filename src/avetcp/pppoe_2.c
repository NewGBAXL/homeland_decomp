/* AVE-TCP: PPPoE sessions (one, 0xE18 bytes). Finding a session by a
 * discovery tag or a session ID, the session header for outgoing PPP
 * frames (ethertype 0x8864), closing, and the module start/stop. */
#include "avetcp/avetcp.h"

#define PPPOE_MAX 1

extern PppoeSession lbl_804A82F0[]; /* the sessions */
extern u8 AT_PppDialParam[];

s32 AT_memcmp(const void* a, const void* b, u32 size); /* compares bytes */
s32 pppoendi_ethSend(void* frame, u16 len);                   /* sends a frame */
void pppoendi_dispEthernet(int a);
s16 createPacket(PppoeSession* s);
void AT_PPP_DIAL_UnAssign(void* task);
void AT_PPP_DIAL_Assign(void* task);

#define sSessions lbl_804A82F0

/* The session whose cookie tag (0x0103) is in the given discovery tags. */
PppoeSession* searchSessionByHostUniqTag(u8* tagsIn, u16 len) {
    u16 type;
    u16 size;
    PppoeSession* s;
    PppoeSession* found;
    u8* tags = tagsIn;
    s16 i;
    u8* cookie;

    found = 0;
    while (len != 0) {
        AT_memcpy(&type, tags, 2);
        if (type == 0) {
            break;
        }
        AT_memcpy(&size, tags + 2, 2);
        switch (type) {
        case 0x103:
            if (size != 8) {
                found = 0;
                goto out;
            }
            s = sSessions;
            cookie = tags + 4;
            i = 0;
            found = 0;
            for (; i < PPPOE_MAX; s++, i++) {
                found = s;
                if (AT_memcmp(cookie, found->mCookie, 8) == 0) {
                    break;
                }
            }
            if (i >= PPPOE_MAX) {
                found = 0;
                goto out;
            }
            break;
        }
        tags += size + 4;
        len -= size + 4;
    }
out:
    return found;
}



/* The session with the PPPoE header's session ID. */
PppoeSession* searchSessionBySessionId(u8* frame, u16 len) {
    u16 id;
    PppoeSession* s;
    PppoeSession* found;
    s16 i;

    if (len < 0x14) {
        return 0;
    }
    AT_memcpy(&id, frame + 0x10, 2);
    if (id == 0) {
        return 0;
    }
    s = sSessions;
    i = 0;
    found = 0;
    for (; i < PPPOE_MAX; s++, i++) {
        found = s;
        if (id == found->mId) {
            break;
        }
    }
    if (i >= PPPOE_MAX) {
        found = 0;
    }
    return found;
}



s16 pppoe_get_error(s16 n) {
    if (n < 0 || n >= PPPOE_MAX) {
        return -1;
    }
    return sSessions[n].m4;
}



s16 pppoe_state(s16 n) {
    if (n < 0 || n >= PPPOE_MAX) {
        return -1;
    }
    return sSessions[n].mState;
}


typedef struct AveTime {
    s32 mSec;
    s32 mSub;
} AveTime;
void AT_GetCurrentMiliSec(AveTime* now);                /* the current time */
void timeoutproc(PppoeSession* s);            /* a session timed out */
u16 pppoendi_getPacket(u8** frame, u16* len);        /* takes a received frame */
void pppoendi_relPacket(u8* frame);                  /* releases it */
s16 discoveryRecv(u8* frame, u16 len);          /* a discovery frame */


/* Receives: expires timed-out sessions, then takes a frame and returns
 * the number of the session its payload (copied to buf) is for. */
s16 pppoe_proc(u8* buf, u16 size, u16* outLen) {
    PppoeSession* sessions = sSessions;
    u16 type;
    u8* frame;
    u16 len;
    s32 sfill1;
    u16 plen;
    AveTime now;
    s16 i;
    PppoeSession* s;
    s16 result;
    u8* payload;

    AT_GetCurrentMiliSec(&now);
    for (s = sessions, i = 0; i < PPPOE_MAX; s++, i++) {
        if (s->mState != -1 && s->mTimeout != 0 && now.mSec - s->mStart > s->mTimeout) {
            timeoutproc(s);
        }
    }
    if (!pppoendi_getPacket(&frame, &len)) {
        if (outLen != 0) {
            *outLen = 0;
        }
        return 0;
    }
    AT_memcpy(&type, frame + 0xC, 2);
    if (type != 0x8863 && type != 0x8864) {
        result = 0;
    } else if (AT_memcmp(frame, (u8*)&sessions[PPPOE_MAX], 6) != 0) {
        result = 0;
    } else if (frame[0xE] != 0x11) {
        result = 0;
    } else if (type == 0x8863) {
        result = discoveryRecv(frame, len);
    } else {
        result = 0;
        AT_memcpy(&plen, frame + 0x12, 2);
        payload = frame + 0x14;
        if (buf != 0 && plen <= size) {
            s = searchSessionBySessionId(frame, len);
            if (s != 0 && s->mState == 4) {
                result = s - sessions;
                AT_memcpy(buf, payload, plen);
                if (outLen != 0) {
                    *outLen = plen;
                }
                pppoendi_relPacket(frame);
                return result;
            }
        }
    }
    pppoendi_relPacket(frame);
    if (outLen != 0) {
        *outLen = 0;
    }
    return result;
}



/* Puts the Ethernet and PPPoE session headers in front of a PPP frame of
 * len bytes and sends it. */
s32 pppoe_send(s16 n, u8* frame, s16 len) {
    PppoeSession* s;
    u8* hdr;
    u16 type;
    u8 verType;
    u8 code;
    u16 id;
    s16 size;

    if (n < 0 || n >= PPPOE_MAX) {
        return -1;
    }
    s = &sSessions[n];
    if (s->mState != 4) {
        return -1;
    }
    hdr = frame + 0xE;
    verType = 0x11;
    AT_memcpy(hdr, &verType, 1);
    code = 0;
    AT_memcpy(hdr + 1, &code, 1);
    id = s->mId;
    AT_memcpy(hdr + 2, &id, 2);
    size = len;
    AT_memcpy(hdr + 4, &size, 2);
    type = 0x8864;
    hdr = s->mMac;
    AT_memcpy(frame, s->mPeerMac, 6);
    AT_memcpy(frame + 6, hdr, 6);
    AT_memcpy(frame + 0xC, &type, 2);
    s->mFrameLen = len + 0x14;
    if (s->mFrameLen < 0x3C) {
        s->mFrameLen = 0x3C;
    }
    return pppoendi_ethSend(frame, s->mFrameLen);
}



/* Closes a session (sending the terminate frame when it was open). */
s32 pppoe_close(s16 n) {
    PppoeSession* s;
    s16 state;

    if (n < 0 || n >= PPPOE_MAX) {
        return -1;
    }
#define CLOSE_DOWN()            \
    if (state != -1) {          \
        pppoendi_dispEthernet(0);         \
    }                           \
    s->mState = -1;

    s = &sSessions[n];
    switch (state = s->mState) {
    case 0:
        CLOSE_DOWN();
        break;
    case 1:
        CLOSE_DOWN();
        break;
    case 2:
        CLOSE_DOWN();
        break;
    case 3:
        s->mState = 5;
        break;
    case 4:
        s->mState = 5;
        if (createPacket(s) >= 0) {
            pppoendi_ethSend(s->mFrame, s->mFrameLen);
        }
        break;
    case 5:
        if (state != -1) {
            pppoendi_dispEthernet(0);
        }
        if (s->mId != 0) {
            s->mState = 6;
        } else {
            s->mState = -1;
        }
        break;
    }
    return 0;
}


s16 pppoendi_initEthernet(u8* mac); /* the adapter's MAC */


/* Opens a session with the given settings (reusing one the peer closed);
 * returns its number, or -1. */
s16 pppoe_open(const PppoeConfig* config) {
    PppoeSession* sessions = sSessions;
    AveTime now;
    PppoeSession* self;
    s16 i;
    PppoeSession* s;
    PppoeSession* found;
    s16 n;
    s16 reused;

    reused = 0;
    for (s = sessions, i = 0; i < PPPOE_MAX; s++, i++) {
        if (s->mState == 6) {
            s->mState = -1;
            reused = 1;
            break;
        }
    }
    found = 0;
    for (s = sessions, i = 0; i < PPPOE_MAX; s++, i++) {
        found = s;
        if (s->mState == -1) {
            n = i;
            break;
        }
    }
    if (found == 0) {
        return -1;
    }
    if (pppoendi_initEthernet((u8*)&sessions[PPPOE_MAX]) < 0) {
        return -1;
    }
    found->m4 = 0;
    found->mConfig = *config;
    found->m6 = reused;
    self = found;
    AT_GetCurrentMiliSec(&now);
    AT_memcpy(found->mCookie, &self, 4);
    AT_memcpy(found->mCookie + 4, &now, 4);
    AT_memcpy(found->mMac, (u8*)&sessions[PPPOE_MAX], 6);
    AT_memcpy(found->m1A, (u8*)&sessions[PPPOE_MAX] + 6, 6);
    found->m28 = 0;
    found->m30 = 0;
    found->mRetries = 0;
    found->mTimeout = 0;
    found->mState = 0;
    AT_GetCurrentMiliSec((AveTime*)&found->mStart);
    found->mTimeout = 200;
    found->mRetries = 50;
    return n;
}



s32 pppoe_disp(void) {
    return 0;
}



s32 pppoe_init(void) {
    sSessions[0].mState = -1;
    return 0;
}
