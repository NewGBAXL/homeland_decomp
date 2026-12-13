/* AVE-TCP: the DHCP client. A state machine run by a timer task: discover
 * (state 1), request (2), bound (3), renew (4), rebind (5) and inform (6),
 * with the messages built in lbl_804A2538 and the options it learns kept
 * in a table of 12 entries (lbl_80176530). */
#include "avetcp/avetcp.h"

void AT_memset(void* dst, s32 c, u32 size);            /* fills bytes */
s32 AT_memcmp(const void* a, const void* b, u32 size); /* compares bytes */
u16 AT_strlen(const u8* s);                             /* a string's length */
void AT_strcpy(u8* dst, const u8* src);                 /* copies a string */
void AT_GetCurrentMiliSec(s32* now);  /* the time, in ms */
void AT_GetCurrentSec(s32* now);  /* the time, in seconds */
void AT_GetCounter(s32* r);    /* a random number */
s32 udp_close(s32 h);      /* closes a UDP socket */
s32 AT_TASK_SetTimer(s32 ms, s32 a, void (*task)(void)); /* starts a timer task */
s32 AT_TASK_ResetTimer(void (*task)(void));                /* stops it */
s32 udp_send(s32 h, AveAddr* from, AveAddr* to, s32 port, AveAddr* via, s8 count, UserPiece* pieces);
s32 udp_open(AveAddr* local, s32 a, AveAddr* remote, s32 b, s32 c, RecvCallback cb);
s16 if_config(s16 n, void* cfg);
s16 if_get(s16 n, void* buf, s32 size, void* mac);
s16 if_down(s16 n, s32 family);

/* An interface address for if_config (0x1C bytes). */
typedef struct DhcpIfAddr {
    /* 0x00 */ s32 mFamily;
    /* 0x04 */ s32 mAddr;
    /* 0x08 */ s32 mMask;
    /* 0x0C */ s32 mGateway;
    /* 0x10 */ u8 unk10[0xC];
} DhcpIfAddr;

/* A learned option (0xC bytes). */
typedef struct DhcpOption {
    /* 0x0 */ s16 mId;
    /* 0x2 */ s16 mSet;
    /* 0x4 */ s16 mKind; /* 0: a string, 1: bytes */
    /* 0x6 */ s16 mSize;
    /* 0x8 */ u8* mData;
} DhcpOption;

extern DhcpOption lbl_80176530[12];
extern u8 lbl_804A2538[];   /* the message buffers */
extern u8 lbl_804D6AF0[5];  /* the retry waits, in seconds */
extern s16 lbl_804D6AE8;    /* the interface (-1: not started) */
extern volatile s32 lbl_804D6AEC; /* the state */
extern s32 lbl_804D8C00;    /* the step within the state */
extern s32 lbl_804D8C04;    /* an answer came */
extern s32 lbl_804D8C08;    /* the interface is up */
extern s16 lbl_804D8C0C;    /* the socket */
extern u8 lbl_804D8C10[8];  /* the MAC address */
extern s32 lbl_804D8C18;    /* the server */
extern u32 lbl_804D8C1C;    /* the address */
extern s32 lbl_804D8C20;    /* the mask */
extern s32 lbl_804D8C24;    /* the broadcast address */
extern u32* lbl_804D8C34;
extern u32* lbl_804D8C38;
extern u32* lbl_804D8C3C;
extern s32 lbl_804D8C40;    /* the magic cookie */
extern s32 lbl_804D8C44;    /* the transaction ID */
extern s32 lbl_804D8C48;
extern u32 lbl_804D8C4C;    /* the lease asked for */
extern s32 lbl_804D8C50;
extern s32 lbl_804D8C54;
extern u32 lbl_804D8C58;    /* the lease, in seconds */
extern u32 lbl_804D8C5C;    /* T1 */
extern u32 lbl_804D8C60;    /* T2 */
extern u32 lbl_804D8C64;    /* the seconds since bound */
extern s32 lbl_804D8C68;
extern s32 lbl_804D8C6C;
extern s32 lbl_804D8C70;
extern s32 lbl_804D8C74;    /* the timeout, in ms */
extern s16 lbl_804D8C78;    /* the parameters asked for */
extern s32 lbl_804D8C7C;
extern s32 lbl_804D8C80;
extern u32 lbl_804D8C84;
extern s32 lbl_804D8C88;
extern u32 lbl_804D8C8C;
extern s32 lbl_804D8C90;
extern u32 lbl_804D8C94;
extern s32 lbl_804D8C98;
extern s32 lbl_804D8C9C;
extern u32 lbl_804D8CA0;
extern s32 lbl_804D8CA4;
extern s32 lbl_804D8CA8;
extern s32 lbl_804D8CAC;    /* the last error */
/* the API getters write it as a volatile (their store comes before the state load) */
#define DHCP_ERR_V (*(volatile s32 *) &lbl_804D8CAC)

#define gMsg lbl_804A2538
#define gHostName (lbl_804A2538 + 0x1294)
#define gParams (lbl_804A2538 + 0x1394)

s32 dhcp_discover(void);
s32 dhcp_request(void);
s32 dhcp_release(void);
s32 set_if_state(s32 up);
s32 DHCP_set_inf();
u8 SearchOption(u8* opts, u8 code, u8** out);
void dhcp_calc_lease(u8* opts);
s32 dhcp_open_for_request(void);
s32 DHCP_get_inf(s16 id, void* out);

#define CLOSE_SOCK()                                                                                     \
    udp_close(lbl_804D8C0C);                                                                            \
    lbl_804D8C0C = -1;                                                                                    \
    if (lbl_804D6AEC == 1 || lbl_804D6AEC == 2 || lbl_804D6AEC == 6) {                                    \
        lbl_804D8C08 = set_if_state(0);                                                                    \
    }

/* The timer task: steps the state, and counts down the lease. */
void dhcp_timer(void) {
    s32 now;

    lbl_804D8CAC = 0;
    if (lbl_804D6AEC == 1) {
        dhcp_discover();
    } else if (lbl_804D6AEC == 2) {
        dhcp_request();
    } else if (lbl_804D6AEC == 6) {
        dhcp_release();
    } else if (lbl_804D6AEC == 3 || lbl_804D6AEC == 4 || lbl_804D6AEC == 5) {
        if (lbl_804D8C58 == -1) {
            return;
        }
        AT_GetCurrentMiliSec(&now);
        lbl_804D8C50 += now - lbl_804D8C54;
        lbl_804D8C54 = now;
        lbl_804D8C64 += lbl_804D8C50 / 1000;
        lbl_804D8C50 %= 1000;
        if (lbl_804D8C64 >= lbl_804D8C58) {
            if (lbl_804D8C0C > -1) {
                udp_close(lbl_804D8C0C);
                lbl_804D8C0C = -1;
            }
            lbl_804D6AEC = -1;
            lbl_804D8CAC = 9;
            return;
        }
        if (lbl_804D6AEC != 5 && lbl_804D8C64 >= lbl_804D8C60) {
            lbl_804D6AEC = 5;
            lbl_804D8C00 = 0;
        }
        if (lbl_804D6AEC != 4 && lbl_804D6AEC != 5 && lbl_804D8C64 >= lbl_804D8C5C) {
            lbl_804D6AEC = 4;
            lbl_804D8C00 = 0;
        }
        if (lbl_804D6AEC == 4) {
            dhcp_request();
        } else if (lbl_804D6AEC == 5) {
            dhcp_request();
        }
    }
}



/* Takes the options of an ACK: the address, mask, broadcast address, the
 * lease, the domain name, the name servers and the router. */
s32 dhcp_get_param(u8* msg) {
    u8 *gb = (u8 *)lbl_804D8C7C;
    u8* opts;
    u8* v;
    s32 mask;
    u8 n;
    s32 unused0; /* frame filler */
    s32 unused1; /* frame filler */

    opts = msg + 0xEC;
    DHCP_set_inf(0xF, 4, msg + 0x10);
    gb = 0;
    if (SearchOption(opts, 1, &v) == 4) {
        DHCP_set_inf(1, 4, v);
        gb++;
    } else {
        if (!(lbl_804D8C1C & 0x80000000)) {
            mask = 0xFF000000;
        } else if ((lbl_804D8C1C & 0xC0000000) == 0x80000000) {
            mask = 0xFFFF0000;
        } else if ((lbl_804D8C1C & 0xE0000000) == 0xC0000000) {
            mask = 0xFFFFFF00;
        } else {
            mask = 0;
        }
        DHCP_set_inf(1, 0, 0);
        lbl_804D8C20 = mask;
    }
    if (SearchOption(opts, 0x1C, &v) == 4) {
        DHCP_set_inf(2, 4, v);
        gb++;
    } else {
        DHCP_set_inf(2, 0, 0);
        lbl_804D8C24 = (lbl_804D8C1C & lbl_804D8C20) | ~lbl_804D8C20;
    }
    if (lbl_804D8C34 != 0) {
        *lbl_804D8C34 = lbl_804D8C1C;
        lbl_804D8C34 = 0;
    }
    if (lbl_804D8C38 != 0) {
        *lbl_804D8C38 = lbl_804D8C20;
        lbl_804D8C38 = 0;
    }
    if (lbl_804D8C3C != 0) {
        *lbl_804D8C3C = lbl_804D8C24;
        lbl_804D8C3C = 0;
    }
    dhcp_calc_lease(opts);
    n = SearchOption(opts, 0xF, &v);
    if (n != 0) {
        DHCP_set_inf(3, n, v);
    } else {
        DHCP_set_inf(3, 1, 0);
    }
    n = SearchOption(opts, 6, &v);
    if (n >= 4 && !(n & 3)) {
        DHCP_set_inf(4, 4, v);
        if (n > 4) {
            DHCP_set_inf(5, 4, v + 4);
        } else {
            DHCP_set_inf(5, 4, 0);
        }
    } else {
        DHCP_set_inf(4, 4, 0);
        DHCP_set_inf(5, 4, 0);
    }
    n = SearchOption(opts, 3, &v);
    if (n >= 4 && !(n & 3)) {
        DHCP_set_inf(6, 4, v);
    } else {
        DHCP_set_inf(6, 4, 0);
    }
    return 0;
}



/* Builds the inform message (DHCPINFORM): its length. */
s32 dhcp_compose_release(u8* m) {
    u8* g;
    u8* p;
    u16 n;
    s8 k;

    g = lbl_804A2538;
    AT_memset(m, 0, 0x5DC);
    m[0] = 1;
    m[1] = 1;
    m[2] = 6;
    m[3] = 0;
    AT_GetCurrentMiliSec(&lbl_804D8C54);
    lbl_804D8C44 = lbl_804D8C54;
    AT_memcpy(m + 4, &lbl_804D8C44, 4);
    *(u32*)(m + 0xC) = lbl_804D8C1C;
    AT_memcpy(m + 0x1C, lbl_804D8C10, 6);
    *(s32*)(m + 0xEC) = lbl_804D8C40;
    p = m + 0xEC + 0xA;
    m[0xF0] = 0x35;
    m[0xF1] = 1;
    m[0xF2] = 7;
    m[0xF3] = 0x3D;
    m[0xF4] = 7;
    m[0xF5] = 1;
    AT_memcpy(p, lbl_804D8C10, 6);
    p[6] = 0x36;
    p[7] = 4;
    p += 8;
    AT_memcpy(p, &lbl_804D8C18, 4);
    p += 4;
    n = AT_strlen((g + 0x1294));
    if (n >= 0xFF) {
        p[0] = 0xC;
        p[1] = 0xFF;
        p += 2;
        AT_memcpy(p, (g + 0x1294), 0xFF);
        p += 0xFF;
    } else if (n != 0) {
        p[0] = 0xC;
        k = n;
        k += 1;
        p[1] = k;
        p += 2;
        AT_memcpy(p, (g + 0x1294), k);
        p += k;
    }
    *p = 0xFF;
    return (p + 1) - m;
}



/* Builds the request message (DHCPREQUEST): its length. */
s32 dhcp_compose_request(u8* m) {
    u8* g;
    u32 lease;
    s16 i;
    s8 k;
    u16 n;
    u8* p;
    u8* q;
    s32 unused0; /* frame filler */

    g = lbl_804A2538;
    AT_memset(m, 0, 0x5DC);
    m[0] = 1;
    m[1] = 1;
    m[2] = 6;
    m[3] = 0;
    AT_memcpy(m + 4, &lbl_804D8C44, 4);
    *(u16*)(m + 0xA) = 0;
    if (lbl_804D6AEC == 4 || lbl_804D6AEC == 5) {
        *(u32*)(m + 0xC) = lbl_804D8C1C;
    }
    AT_memcpy(m + 0x1C, lbl_804D8C10, 6);
    *(s32*)(m + 0xEC) = lbl_804D8C40;
    m[0xF0] = 0x35;
    m[0xF1] = 1;
    p = m + 0xEC;
    p += 0xA;
    m[0xF2] = 3;
    m[0xF3] = 0x3D;
    m[0xF4] = 7;
    m[0xF5] = 1;
    AT_memcpy(p, lbl_804D8C10, 6);
    p += 6;
    p[0] = 0x37;
    q = g + 0x1394;
    p[1] = lbl_804D8C78 + 5;
    i = 0;
    p[2] = 1;
    p[3] = 3;
    p[4] = 6;
    p[5] = 0xF;
    p[6] = 0x1C;
    p += 7;
    for (; i < lbl_804D8C78; i++) {
        *p++ = *q++;
    }
    if (lbl_804D6AEC != 4 && lbl_804D6AEC != 5) {
        p[0] = 0x36;
        p[1] = 4;
        p += 2;
        AT_memcpy(p, &lbl_804D8C18, 4);
        p += 4;
    }
    if (lbl_804D8C4C != 0) {
        p[0] = 0x33;
        p[1] = 4;
        p += 2;
        lease = lbl_804D8C4C;
        AT_memcpy(p, &lease, 4);
        p += 4;
    }
    if (lbl_804D6AEC != 4 && lbl_804D6AEC != 5) {
        p[0] = 0x32;
        p[1] = 4;
        p += 2;
        AT_memcpy(p, &lbl_804D8C1C, 4);
        p += 4;
    }
    n = AT_strlen((g + 0x1294));
    if (n >= 0xFF) {
        p[0] = 0xC;
        p[1] = 0xFF;
        p += 2;
        AT_memcpy(p, (g + 0x1294), 0xFF);
        p += 0xFF;
    } else if (n != 0) {
        p[0] = 0xC;
        k = n;
        k += 1;
        p[1] = k;
        p += 2;
        AT_memcpy(p, (g + 0x1294), k);
        p += k;
    }
    *p = 0xFF;
    return (p + 1) - m;
}



/* Builds the discover message (DHCPDISCOVER): its length. */
s32 dhcp_compose_discover(u8* m) {
    u8* g;
    u32 lease;
    s16 i;
    s8 k;
    u16 n;
    u8* p;
    u8* q;
    s32 unused0; /* frame filler */

    g = lbl_804A2538;
    AT_memset(m, 0, 0x5DC);
    m[0] = 1;
    i = 0;
    m[1] = 1;
    m[2] = 6;
    m[3] = 0;
    AT_GetCurrentMiliSec(&lbl_804D8C54);
    lbl_804D8C44 = lbl_804D8C54;
    AT_memcpy(m + 4, &lbl_804D8C44, 4);
    *(u16*)(m + 0xA) = 0;
    AT_memcpy(m + 0x1C, lbl_804D8C10, 6);
    *(s32*)(m + 0xEC) = lbl_804D8C40;
    p = m + 0xEC;
    p += 0xA;
    m[0xF0] = 0x35;
    m[0xF1] = 1;
    m[0xF2] = 1;
    m[0xF3] = 0x3D;
    m[0xF4] = 7;
    m[0xF5] = 1;
    AT_memcpy(p, lbl_804D8C10, 6);
    p += 6;
    p[0] = 0x37;
    p[1] = lbl_804D8C78 + 5;
    q = g + 0x1394;
    p[2] = 1;
    p[3] = 3;
    p[4] = 6;
    p[5] = 0xF;
    p[6] = 0x1C;
    p += 7;
    for (; i < lbl_804D8C78; i++) {
        *p++ = *q++;
    }
    if (lbl_804D8C4C != 0) {
        p[0] = 0x33;
        p[1] = 4;
        p += 2;
        lease = lbl_804D8C4C;
        AT_memcpy(p, &lease, 4);
        p += 4;
    }
    n = AT_strlen((g + 0x1294));
    if (n >= 0xFF) {
        p[0] = 0xC;
        p[1] = 0xFF;
        p += 2;
        AT_memcpy(p, (g + 0x1294), 0xFF);
        p += 0xFF;
    } else if (n != 0) {
        p[0] = 0xC;
        k = n;
        k += 1;
        p[1] = k;
        p += 2;
        AT_memcpy(p, (g + 0x1294), k);
        p += k;
    }
    *p = 0xFF;
    return (p + 1) - m;
}


s32 dhcp_compose_release(u8* m);
s32 dhcp_compose_request(u8* m);
s32 dhcp_compose_discover(u8* m);
s32 dhcp_udp_receiver(s16 query, UdpRecvInfo* info);


/* Inform (state 6): configures the address, then sends DHCPINFORM until
 * the retries run out. */
s32 dhcp_release(void) {
    s32 now;
    DhcpIfAddr cfg;
    UserPiece piece;
    AveAddr to;
    AveAddr from;
    s16 n;

    AT_GetCurrentMiliSec(&now);
    switch (lbl_804D8C00) {
    case 0:
        CLOSE_SOCK();
        cfg.mFamily = 4;
        cfg.mAddr = 0;
        cfg.mMask = -1;
        cfg.mGateway = -1;
        if (if_config(lbl_804D6AE8, &cfg) != 0) {
            lbl_804D8CAC = 3;
            lbl_804D8C00 = -1;
            lbl_804D6AEC = -2;
            break;
        }
        lbl_804D8C08 = 1;
        if (dhcp_open_for_request() != 0) {
            break;
        }
        lbl_804D8CA8 = lbl_804D8C68;
    case 1:
        if (lbl_804D8C00 == 0) {
            lbl_804D8C00 = 1;
        } else if ((u32)(now - lbl_804D8CA4) < 300) {
            break;
        }
        n = dhcp_compose_release(gMsg);
        from.mFamily = 4;
        to.mFamily = 4;
        *(s32*)from.mAddr = 0;
        *(s32*)to.mAddr = -1;
        if (n <= 300) {
            n = 300;
        }
        piece.mLen = n;
        piece.mAddr = (u32)gMsg;
        if (udp_send(lbl_804D8C0C, &from, &to, 0x43, 0, 1, &piece) < 0) {
            CLOSE_SOCK();
            lbl_804D8CAC = 5;
            lbl_804D8C00 = -1;
            lbl_804D6AEC = -2;
        } else {
            lbl_804D8CA8--;
            lbl_804D8CA4 = now;
            if (lbl_804D8CA8 <= 0) {
                CLOSE_SOCK();
                lbl_804D6AEC = 0;
                lbl_804D8C00 = 0;
                DHCP_set_inf(0xF, 0, 0);
                DHCP_set_inf(0xE, 0, 0);
            }
        }
        break;
    }
    return lbl_804D6AEC;
}



/* Request, renew and rebind (states 2, 4 and 5): sends DHCPREQUEST and
 * waits for the ACK, retrying. */
s32 dhcp_request(void) {
    s32 now;
    UserPiece piece;
    AveAddr from;
    AveAddr to;
    s32 r;
    s16 n;
    s32 server;
    u32 left;
    u8 wait;

    AT_GetCurrentMiliSec(&now);
    switch (lbl_804D8C00) {
    case 0:
        lbl_804D8C44 = now;
        if (lbl_804D6AEC == 2) {
            lbl_804D8C94 = 0;
            AT_GetCurrentMiliSec(&lbl_804D8C9C);
        }
        if (dhcp_open_for_request() != 0) {
            break;
        }
        lbl_804D8C00 = 1;
    case 1:
        n = dhcp_compose_request(gMsg);
        lbl_804D8C04 = 0;
        if (lbl_804D6AEC == 4) {
            server = lbl_804D8C18;
        } else {
            server = -1;
        }
        to.mFamily = 4;
        from.mFamily = 4;
        *(s32*)from.mAddr = 0;
        *(s32*)to.mAddr = server;
        if (n <= 300) {
            n = 300;
        }
        piece.mLen = n;
        piece.mAddr = (u32)gMsg;
        if (udp_send(lbl_804D8C0C, &from, &to, 0x43, 0, 1, &piece) < 0) {
            CLOSE_SOCK();
            lbl_804D8CAC = 5;
            lbl_804D8C00 = -1;
            lbl_804D6AEC = -2;
        } else {
            lbl_804D8C90 = now;
            if (lbl_804D6AEC == 2) {
                if (lbl_804D8C94 >= 5) {
                    wait = lbl_804D6AF0[4];
                } else {
                    wait = lbl_804D6AF0[lbl_804D8C94];
                }
                AT_GetCounter(&r);
                lbl_804D8CA0 = r % 2000 + wait * 1000 - 1000;
            }
            if (lbl_804D6AEC == 4) {
                left = lbl_804D8C60 - lbl_804D8C64;
                if (left >= 120) {
                    lbl_804D8C98 = (left >> 1) * 1000;
                } else {
                    lbl_804D8C98 = 0;
                }
            } else if (lbl_804D6AEC == 5) {
                left = lbl_804D8C58 - lbl_804D8C64;
                if (left >= 120) {
                    lbl_804D8C98 = (left >> 1) * 1000;
                } else {
                    lbl_804D8C98 = 0;
                }
            }
            lbl_804D8C00 = 2;
        }
        break;
    case 2:
        if (lbl_804D8C04 != 0) {
            if (lbl_804D6AEC == 4 || lbl_804D6AEC == 5) {
                dhcp_calc_lease(gMsg + 0x6C8);
                lbl_804D8C64 = 0;
            }
            CLOSE_SOCK();
            dhcp_get_param(gMsg + 0x5DC);
            lbl_804D8C00 = 0;
            lbl_804D6AEC = 3;
        } else if (lbl_804D6AEC == 2) {
            if (now - lbl_804D8C9C >= lbl_804D8C74) {
                CLOSE_SOCK();
                lbl_804D6AEC = -1;
                lbl_804D8C00 = -1;
                lbl_804D8CAC = 7;
            } else if ((u32)(now - lbl_804D8C90) >= lbl_804D8CA0) {
                lbl_804D8C00 = 1;
                lbl_804D8C94++;
            }
        } else if (lbl_804D6AEC == 4) {
            if (lbl_804D8C98 != 0 && (u32)(now - lbl_804D8C90) >= lbl_804D8C98) {
                lbl_804D8C00 = 1;
            } else {
                lbl_804D8CAC = 8;
            }
        } else if (lbl_804D6AEC == 5) {
            if (lbl_804D8C98 != 0 && (u32)(now - lbl_804D8C90) >= lbl_804D8C98) {
                lbl_804D8C00 = 1;
            } else {
                lbl_804D8CAC = 9;
            }
        }
        break;
    }
    return lbl_804D6AEC;
}



/* Discover (state 1): brings the interface up with no address, opens the
 * socket and sends DHCPDISCOVER until an offer comes. */
s32 dhcp_discover(void) {
    s32 now;
    s32 r;
    DhcpIfAddr cfg;
    AveAddr any;
    UserPiece piece;
    AveAddr to;
    AveAddr from;
    DhcpIfAddr cfg2;
    s16 n;
    u8 wait;

    AT_GetCurrentMiliSec(&now);
    switch (lbl_804D8C00) {
    case 0:
        CLOSE_SOCK();
        cfg.mFamily = 4;
        cfg.mAddr = 0;
        cfg.mMask = -1;
        cfg.mGateway = -1;
        if (if_config(lbl_804D6AE8, &cfg) != 0) {
            if_down(lbl_804D6AE8, 4);
            cfg2.mFamily = 4;
            cfg2.mAddr = 0;
            cfg2.mMask = -1;
            cfg2.mGateway = -1;
            if (if_config(lbl_804D6AE8, &cfg2) != 0) {
                lbl_804D8C00 = -1;
                lbl_804D6AEC = -2;
                lbl_804D8CAC = 3;
                break;
            }
        }
        any.mFamily = 4;
        lbl_804D8C08 = 1;
        *(s32*)any.mAddr = 0;
        if ((lbl_804D8C0C = udp_open(0, 0x44, &any, 0x43, 0, (RecvCallback)dhcp_udp_receiver)) < 0) {
            if_down(lbl_804D6AE8, 4);
            lbl_804D8C08 = 0;
            lbl_804D8C00 = -1;
            lbl_804D6AEC = -2;
            lbl_804D8CAC = 4;
            break;
        }
        lbl_804D8C84 = 0;
        AT_GetCurrentMiliSec(&lbl_804D8C88);
        lbl_804D8C00 = 1;
    case 1:
        n = dhcp_compose_discover(gMsg);
        from.mFamily = 4;
        to.mFamily = 4;
        lbl_804D8C04 = 0;
        *(s32*)from.mAddr = 0;
        *(s32*)to.mAddr = -1;
        if (n <= 300) {
            n = 300;
        }
        piece.mLen = n;
        piece.mAddr = (u32)gMsg;
        if (udp_send(lbl_804D8C0C, &from, &to, 0x43, 0, 1, &piece) < 0) {
            CLOSE_SOCK();
            lbl_804D8CAC = 5;
            lbl_804D8C00 = -1;
            lbl_804D6AEC = -2;
        } else {
            lbl_804D8C80 = now;
            if (lbl_804D8C84 >= 5) {
                wait = lbl_804D6AF0[4];
            } else {
                wait = lbl_804D6AF0[lbl_804D8C84];
            }
            AT_GetCounter(&r);
            lbl_804D8C8C = r % 2000;
            lbl_804D8C8C += wait * 1000 - 1000;
            lbl_804D8C00 = 2;
        }
        break;
    case 2:
        if (lbl_804D8C04 != 0) {
            lbl_804D8C00 = 0;
            lbl_804D6AEC = 2;
        } else if (now - lbl_804D8C88 >= lbl_804D8C74) {
            CLOSE_SOCK();
            lbl_804D6AEC = -1;
            lbl_804D8C00 = -1;
            lbl_804D8CAC = 6;
        } else if ((u32)(now - lbl_804D8C80) >= lbl_804D8C8C) {
            lbl_804D8C00 = 1;
            lbl_804D8C84++;
        }
        break;
    }
    return lbl_804D6AEC;
}



/* Sets the host name sent with the messages. */
s32 DHCP_hostname(const u8* name) {
    u32 n;

    lbl_804D8CAC = 0;
    if (name == 0) {
        lbl_804D8CAC = 1;
        return -1;
    }
    n = AT_strlen(name);
    if (n < 0x100 && n != 0) {
        DHCP_set_inf(0x10, n, name);
        return 0;
    }
    lbl_804D8CAC = 1;
    return -1;
}



s32 DHCP_get_state(void) {
    return lbl_804D6AEC;
}



s32 DHCP_timer(void) {
    return lbl_804D6AEC;
}



/* Takes the lease times of a message's options: the lease, T1 and T2
 * (half and seven eighths of the lease when not given). */
void dhcp_calc_lease(u8* opts) {
    u8* v;
    u32 t;
    u32 t2;

    if (SearchOption(opts, 0x33, &v) == 4) {
        AT_memcpy(&t, v, 4);
        t2 = t;
        DHCP_set_inf(7, 4, &t2);
        AT_GetCurrentSec(&lbl_804D8C6C);
        lbl_804D8C70 = lbl_804D8C6C + lbl_804D8C58;
        if (SearchOption(opts, 0x3A, &v) == 4) {
            AT_memcpy(&t, v, 4);
            t2 = t;
            DHCP_set_inf(8, 4, &t2);
        } else {
            DHCP_set_inf(8, 0, 0);
            lbl_804D8C5C = lbl_804D8C58 >> 1;
        }
        if (SearchOption(opts, 0x3B, &v) == 4) {
            AT_memcpy(&t, v, 4);
            t2 = t;
            DHCP_set_inf(9, 4, &t2);
            return;
        }
        DHCP_set_inf(9, 0, 0);
        lbl_804D8C60 = (lbl_804D8C58 >> 1) + ((lbl_804D8C58 >> 2) + (lbl_804D8C58 >> 3));
        return;
    }
    DHCP_set_inf(7, 0, 0);
    lbl_804D8C58 = -1;
}



/* Finds option code in a message's options: its length, and its value in
 * *out. */
u8 SearchOption(u8* opts, u8 code, u8** out) {
    u8* p;
    u8 c;

    p = opts + 4;
    while (opts - p < 0x4D4) {
        c = *p++;
        if (c == 0) {
            continue;
        }
        if (c == 0xFF) {
            return 0;
        }
        if (c == code) {
            c = *p++;
            *out = p;
            return c;
        }
        c = *p++;
        p += c;
    }
    return 0;
}



/* The router learned (as option 6 of the table). */
s32 DHCP_get_gateway(s32 unused, void* addr) {
    DHCP_ERR_V = 0;
    if (lbl_804D6AEC != 3 && lbl_804D6AEC != 4 && lbl_804D6AEC != 5) {
        DHCP_ERR_V = 2;
        return -1;
    }
    if (DHCP_get_inf(6, addr) != 0) {
        DHCP_ERR_V = 0x10;
    }
    return 0;
}



/* The domain name and the two name servers learned. */
s32 DHCP_get_dns(s32 unused, void* domain, void* dns1, void* dns2) {
    DHCP_ERR_V = 0;
    if (lbl_804D6AEC != 3 && lbl_804D6AEC != 4 && lbl_804D6AEC != 5) {
        DHCP_ERR_V = 2;
        return -1;
    }
    if (DHCP_get_inf(4, dns1) != 0) {
        DHCP_ERR_V = 0xE;
    }
    if (DHCP_get_inf(5, dns2) != 0 && DHCP_ERR_V == 0) {
        DHCP_ERR_V = 0xF;
    }
    if (DHCP_get_inf(3, domain) != 0 && DHCP_ERR_V == 0) {
        DHCP_ERR_V = 0xD;
    }
    return 0;
}



/* The UDP receive callback (port 68): query 0 gives the receive buffer,
 * query 1 checks an answer (an offer, an ACK) for the current state. */
s32 dhcp_udp_receiver(s16 query, UdpRecvInfo* info) {
    u8* v;
    u8* g;
    u8* m;
    u8* opts;

    g = lbl_804A2538;
    if (query == 0) {
        info->m4 = (s32)(g + 0xBB8);
        return 0;
    }
    m = g + 0xBB8;
    opts = m + 0xEC;
    if (g[0xBB8] != 2 || m[1] != 1 || m[2] != 6) {
        return 0;
    }
    if (AT_memcmp(m + 4, &lbl_804D8C44, 4) != 0) {
        return 0;
    }
    if (AT_memcmp(m + 0x1C, lbl_804D8C10, 6) != 0) {
        return 0;
    }
    if (AT_memcmp(opts, &lbl_804D8C40, 4) != 0) {
        return 0;
    }
    if (lbl_804D8C00 != 2) {
        return 0;
    }
    switch (lbl_804D6AEC) {
    case 3:
        break;
    case 1:
        if (lbl_804D8C04 == 0 && SearchOption(opts, 0x35, &v) == 1 && *v == 2 &&
            SearchOption(opts, 0x36, &v) == 4) {
            DHCP_set_inf(0xE, 4, v);
            lbl_804D8C1C = *(u32*)(m + 0x10);
            lbl_804D8C04 = 1;
        }
        break;
    case 2:
        if (lbl_804D8C04 == 0 && SearchOption(opts, 0x35, &v) == 1 && *v == 5) {
            AT_memcpy(g + 0x5DC, m, info->mLen);
            lbl_804D8C04 = 1;
        }
        break;
    case 4:
        if (lbl_804D8C04 == 0 && SearchOption(opts, 0x35, &v) == 1 && *v == 5 &&
            lbl_804D8C1C == *(u32*)(m + 0x10)) {
            AT_memcpy(g + 0x5DC, m, info->mLen);
            lbl_804D8C04 = 1;
        }
        break;
    case 5:
        if (lbl_804D8C04 == 0 && SearchOption(opts, 0x35, &v) == 1 && *v == 5 &&
            lbl_804D8C1C == *(u32*)(m + 0x10)) {
            AT_memcpy(g + 0x5DC, m, info->mLen);
            lbl_804D8C04 = 1;
        }
        break;
    }
    return 0;
}



/* Stops the client. */
void DHCP_terminate(void) {
    AT_TASK_ResetTimer(dhcp_timer);
    if (lbl_804D8C0C != -1) {
        udp_close(lbl_804D8C0C);
        lbl_804D8C0C = -1;
    }
    lbl_804D8C08 = set_if_state(0);
    lbl_804D6AE8 = -1;
}



/* Starts an inform (state 6) with count tries. */
s32 DHCP_release_nb(s32 a, s32 b, s32 count) {
    if (lbl_804D6AE8 < 0) {
        return -1;
    }
    lbl_804D8C68 = count;
    lbl_804D6AEC = 6;
    lbl_804D8C00 = 0;
    lbl_804D8CAC = 0;
    return 0;
}



/* Starts getting a lease (without blocking): the address, mask and
 * broadcast address are written to addr, mask and bcast when bound. */
s32 DHCP_request_nb(s32 unused, s32 a, u32 lease, s32 b, u32* addr, u32* mask, u32* bcast, s32 timeout) {
    lbl_804D8CAC = 0;
    if (lbl_804D6AE8 < 0) {
        return -1;
    }
    if (lbl_804D6AEC != 0) {
        lbl_804D8CAC = 2;
        return -1;
    }
    if (addr == 0 || mask == 0 || bcast == 0) {
        lbl_804D8CAC = 1;
        return -1;
    }
    lbl_804D8C34 = addr;
    lbl_804D8C38 = mask;
    lbl_804D8C3C = bcast;
    lbl_804D6AEC = 1;
    lbl_804D8C48 = a;
    lbl_804D8C4C = lease;
    lbl_804D8C74 = timeout * 1000;
    lbl_804D8C00 = 0;
    return 0;
}



/* Starts the client on interface n: clears its state and the option table,
 * checks the interface, and starts the timer task. */
s32 DHCP_init(s16 n) {
    DhcpIfAddr cfg;
    DhcpOption* o;
    u8* g;
    s16 i;
    u32 j;
    s32 r;

    if (lbl_804D6AE8 >= 0) {
        return -1;
    }
    g = lbl_804A2538;
    lbl_804D6AEC = 0;
    lbl_804D8C00 = 0;
    lbl_804D8C04 = 0;
    lbl_804D8C78 = 0;
    for (i = 0; i < 0xFA; i++) {
        g[0x1394 + i] = 0;
    }
    lbl_804D8C08 = set_if_state(0);
    j = 0;
    lbl_804D8C0C = -1;
    o = lbl_80176530;
    do {
        o->mSet = 0;
        AT_memset(o->mData, 0, o->mSize);
        j++;
        o++;
    } while (j < 12);
    r = 0;
    lbl_804D8C34 = 0;
    lbl_804D8C38 = 0;
    lbl_804D8C3C = 0;
    lbl_804D8C40 = 0x63825363;
    lbl_804D8C44 = 0;
    lbl_804D8C48 = 0;
    lbl_804D8C4C = 0;
    AT_memset(g + 0x1294, 0, 0x100);
    lbl_804D8C50 = 0;
    cfg.mFamily = 4;
    cfg.mAddr = 0;
    cfg.mMask = 0;
    lbl_804D8C54 = 0;
    lbl_804D8C58 = 0;
    lbl_804D8C5C = 0;
    lbl_804D8C60 = 0;
    lbl_804D8C64 = 0;
    lbl_804D8C68 = 0;
    lbl_804D8C6C = 0;
    lbl_804D8C70 = 0;
    lbl_804D8C74 = 0;
    lbl_804D8CAC = 0;
    lbl_804D6AE8 = n;
    cfg.mGateway = 0;
    if (if_config(n, &cfg) < 0) {
        r = -1;
    } else if (if_get(n, &cfg, 0x1C, lbl_804D8C10) < 0) {
        if_down(n, 4);
        r = -1;
    } else {
        if_down(n, 4);
    }
    if (r != 0) {
        lbl_804D8CAC = 3;
        lbl_804D6AE8 = -1;
        return -1;
    }
    AT_TASK_SetTimer(0x50, 0, dhcp_timer);
    return 0;
}



/* Opens the client's socket for renew, rebind and inform. */
s32 dhcp_open_for_request(void) {
    AveAddr any;
    s32 unused0; /* frame filler */

    if (lbl_804D6AEC == 4 || lbl_804D6AEC == 5 || lbl_804D6AEC == 6) {
        if (lbl_804D8C0C > -1) {
            udp_close(lbl_804D8C0C);
        }
        any.mFamily = 4;
        *(s32*)any.mAddr = 0;
        if ((lbl_804D8C0C = udp_open(0, 0x44, &any, 0x43, 0, (RecvCallback)dhcp_udp_receiver)) < 0) {
            if (lbl_804D6AEC == 6) {
                lbl_804D8C08 = set_if_state(0);
            }
            lbl_804D8CAC = 4;
            lbl_804D8C00 = -1;
            lbl_804D6AEC = -2;
            return -1;
        }
    }
    return 0;
}



/* Brings the interface down (up 0) or up with no address (1): whether it
 * is up. */
s32 set_if_state(s32 up) {
    u8 mac[8];
    u8 buf[0x1C];
    DhcpIfAddr cfg;
    DhcpIfAddr cfg2;
    s32 cur;
    s32 r;
    s32 unused0; /* frame filler */
    s32 unused1; /* frame filler */

    if (if_get(lbl_804D6AE8, buf, 0x1C, mac) < 0) {
        cur = 0;
    } else {
        cur = 1;
    }
    r = cur;
    if (cur != up) {
        switch (up) {
        case 1:
            cfg.mFamily = 4;
            cfg.mAddr = 0;
            cfg.mMask = -1;
            cfg.mGateway = -1;
            if (if_config(lbl_804D6AE8, &cfg) != 0) {
                if_down(lbl_804D6AE8, 4);
                cfg2.mFamily = 4;
                cfg2.mAddr = 0;
                cfg2.mGateway = -1;
                cfg2.mMask = -1;
                if (if_config(lbl_804D6AE8, &cfg2) != 0) {
                    lbl_804D8CAC = 3;
                    lbl_804D8C00 = -1;
                    lbl_804D6AEC = -2;
                    return 0;
                }
            }
            return 1;
        case 0:
            if_down(lbl_804D6AE8, 4);
            r = 0;
            break;
        }
    }
    return r;
}



/* Copies option id's value out (a string or bytes): 0 if it was given. */
s32 DHCP_get_inf(s16 id, void* out) {
    DhcpOption* o;
    s32 i;
    s32 r;

    o = lbl_80176530;
    r = -1;
    for (i = 0; i < 12; i++, o++) {
        if (id == o->mId) {
            if (lbl_80176530[i].mSet != 0) {
                r = 0;
            }
            if (out != 0) {
                switch (lbl_80176530[i].mKind) {
                case 0:
                    AT_strcpy(out, lbl_80176530[i].mData);
                    break;
                case 1:
                    AT_memcpy(out, lbl_80176530[i].mData, lbl_80176530[i].mSize);
                    break;
                }
            }
            break;
        }
    }
    return r;
}



/* Stores option id's value (len bytes; a string is cut to its size), or
 * clears it. */
s32 DHCP_set_inf(id, len, data)
s16 id;
s16 len;
const void* data;
{
    DhcpOption* o;
    DhcpOption* e;
    u8* end;
    s32 i;
    s32 r;

    o = lbl_80176530;
    r = -1;
    for (i = 0; i < 12; i++, o++) {
        if (id == o->mId) {
            e = lbl_80176530;
            e += i;
            r = 0;
            switch (e->mKind) {
            case 0:
            case 1:
                if (data != 0) {
                    lbl_80176530[i].mSet = 1;
                    AT_memcpy(lbl_80176530[i].mData, data, lbl_80176530[i].mSize);
                    if (e->mKind == 0) {
                        if (len < lbl_80176530[i].mSize) {
                            end = lbl_80176530[i].mData;
                            end += len;
                        } else {
                            end = lbl_80176530[i].mData;
                            end += lbl_80176530[i].mSize - 1;
                        }
                        *end = 0;
                    }
                } else {
                    lbl_80176530[i].mSet = 0;
                    if (len > 0) {
                        AT_memset(lbl_80176530[i].mData, 0, lbl_80176530[i].mSize);
                    }
                }
                break;
            }
            break;
        }
    }
    return r;
}
