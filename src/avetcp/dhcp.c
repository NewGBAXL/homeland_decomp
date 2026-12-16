/* AVE-TCP: the DHCP client. A state machine run by a timer task: discover
 * (state 1), request (2), bound (3), renew (4), rebind (5) and inform (6),
 * with the messages built in dhcp_sendBuf and the options it learns kept
 * in a table of 12 entries (dhcp_inf_tbl). */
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
s16 udp_open(AveAddr* local, s32 a, AveAddr* remote, s32 b, s32 c, RecvCallback cb);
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

/* the API getters write it as a volatile (their store comes before the state load) */
#define DHCP_ERR_V (*(volatile s32 *) &dhcp_errno)

#define gMsg dhcp_sendBuf
#define gHostName (dhcp_sendBuf + 0x1294)
#define gParams (dhcp_sendBuf + 0x1394)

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
    udp_close(dhcp_nh);                                                                            \
    dhcp_nh = -1;                                                                                    \
    if (dhcp_state == 1 || dhcp_state == 2 || dhcp_state == 6) {                                    \
        dhcp_if_up = set_if_state(0);                                                                    \
    }

static u8 dhcp_sendBuf[0x5dc]; /* the message buffers */
static u8 dhcp_recvBuf[0x5dc];
static u8 dhcp_tmpRecvBuf[0x5dc];
static u8 dhcp_getDomain[0x100];
static u8 dhcp_hostname[0x100];
static u8 dhcp_addpara_list[0xfc];
static s32 dhcp_sub_state; /* the step within the state */
static s32 dhcp_rcvFlag; /* an answer came */
static s32 dhcp_if_up; /* the interface is up */
static s16 dhcp_nh; /* the socket */
static u8 dhcp_mac_addr[8]; /* the MAC address */
static s32 dhcp_getServer; /* the server */
static u32 dhcp_getIpAddr; /* the address */
static s32 dhcp_getNetMask; /* the mask */
static s32 dhcp_getBcAddr; /* the broadcast address */
static u8 dhcp_getDnsSrv1[0x4];
static u8 dhcp_getDnsSrv2[0x4];
static u8 dhcp_getGateway[0x4];
static u32* dhcp_pIpAddr;
static u32* dhcp_pNetMask;
static u32* dhcp_pBcAddr;
static s32 magic_cookie; /* the magic cookie */
static s32 transaction_id; /* the transaction ID */
static s32 dhcp_reqIpAddr;
static u32 dhcp_reqLeaseTime; /* the lease asked for */
static s32 dhcp_msTimer;
static s32 dhcp_lastTime;
static u32 dhcp_leaseTime; /* the lease, in seconds */
static u32 dhcp_t1Time; /* T1 */
static u32 dhcp_t2Time; /* T2 */
static u32 dhcp_leaseTimer; /* the seconds since bound */
static s32 dhcp_retransCount;
static s32 dhcp_leaseStart;
static s32 dhcp_leaseEnd;
static s32 dhcp_timeout; /* the timeout, in ms */
static s16 dhcp_addpara_num; /* the parameters asked for */
static s32 dhcp_broadcast_v;
static s32 lastTime_266;
static u32 retransCount_267;
static s32 startTime_268;
static u32 retransInterval_269;
static s32 lastTime_288;
static u32 retransCount_289;
static s32 retransTime_290;
static s32 startTime_291;
static u32 retransInterval_292;
static s32 lastTime_344;
static s32 retransCount_345;
static s32 dhcp_errno; /* the last error */
s16 dhcp_ifnum = -1; /* the interface (-1: not started) */
volatile s32 dhcp_state = -2; /* the state */
static u8 backoff_511[5] = {4, 8, 0x10, 0x20, 0x40}; /* the retry waits, in seconds */
static DhcpOption dhcp_inf_tbl[12] = {
    {1, 0, 1, 4, (u8*)&dhcp_getNetMask},
    {2, 0, 1, 4, (u8*)&dhcp_getBcAddr},
    {3, 0, 0, 256, (u8*)&dhcp_getDomain},
    {4, 0, 1, 4, (u8*)&dhcp_getDnsSrv1},
    {5, 0, 1, 4, (u8*)&dhcp_getDnsSrv2},
    {6, 0, 1, 4, (u8*)&dhcp_getGateway},
    {7, 0, 1, 4, (u8*)&dhcp_leaseTime},
    {8, 0, 1, 4, (u8*)&dhcp_t1Time},
    {9, 0, 1, 4, (u8*)&dhcp_t2Time},
    {14, 0, 1, 4, (u8*)&dhcp_getServer},
    {15, 0, 1, 4, (u8*)&dhcp_getIpAddr},
    {16, 0, 0, 256, (u8*)&dhcp_hostname},
};

/* The timer task: steps the state, and counts down the lease. */
void dhcp_timer(void) {
    s32 now;

    dhcp_errno = 0;
    if (dhcp_state == 1) {
        dhcp_discover();
    } else if (dhcp_state == 2) {
        dhcp_request();
    } else if (dhcp_state == 6) {
        dhcp_release();
    } else if (dhcp_state == 3 || dhcp_state == 4 || dhcp_state == 5) {
        if (dhcp_leaseTime == -1) {
            return;
        }
        AT_GetCurrentMiliSec(&now);
        dhcp_msTimer += now - dhcp_lastTime;
        dhcp_lastTime = now;
        dhcp_leaseTimer += dhcp_msTimer / 1000;
        dhcp_msTimer %= 1000;
        if (dhcp_leaseTimer >= dhcp_leaseTime) {
            if (dhcp_nh > -1) {
                udp_close(dhcp_nh);
                dhcp_nh = -1;
            }
            dhcp_state = -1;
            dhcp_errno = 9;
            return;
        }
        if (dhcp_state != 5 && dhcp_leaseTimer >= dhcp_t2Time) {
            dhcp_state = 5;
            dhcp_sub_state = 0;
        }
        if (dhcp_state != 4 && dhcp_state != 5 && dhcp_leaseTimer >= dhcp_t1Time) {
            dhcp_state = 4;
            dhcp_sub_state = 0;
        }
        if (dhcp_state == 4) {
            dhcp_request();
        } else if (dhcp_state == 5) {
            dhcp_request();
        }
    }
}



/* Takes the options of an ACK: the address, mask, broadcast address, the
 * lease, the domain name, the name servers and the router. */
s32 dhcp_get_param(u8* msg) {
    u8 *gb = (u8 *)dhcp_broadcast_v;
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
        if (!(dhcp_getIpAddr & 0x80000000)) {
            mask = 0xFF000000;
        } else if ((dhcp_getIpAddr & 0xC0000000) == 0x80000000) {
            mask = 0xFFFF0000;
        } else if ((dhcp_getIpAddr & 0xE0000000) == 0xC0000000) {
            mask = 0xFFFFFF00;
        } else {
            mask = 0;
        }
        DHCP_set_inf(1, 0, 0);
        dhcp_getNetMask = mask;
    }
    if (SearchOption(opts, 0x1C, &v) == 4) {
        DHCP_set_inf(2, 4, v);
        gb++;
    } else {
        DHCP_set_inf(2, 0, 0);
        dhcp_getBcAddr = (dhcp_getIpAddr & dhcp_getNetMask) | ~dhcp_getNetMask;
    }
    if (dhcp_pIpAddr != 0) {
        *dhcp_pIpAddr = dhcp_getIpAddr;
        dhcp_pIpAddr = 0;
    }
    if (dhcp_pNetMask != 0) {
        *dhcp_pNetMask = dhcp_getNetMask;
        dhcp_pNetMask = 0;
    }
    if (dhcp_pBcAddr != 0) {
        *dhcp_pBcAddr = dhcp_getBcAddr;
        dhcp_pBcAddr = 0;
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

    g = dhcp_sendBuf;
    AT_memset(m, 0, 0x5DC);
    m[0] = 1;
    m[1] = 1;
    m[2] = 6;
    m[3] = 0;
    AT_GetCurrentMiliSec(&dhcp_lastTime);
    transaction_id = dhcp_lastTime;
    AT_memcpy(m + 4, &transaction_id, 4);
    *(u32*)(m + 0xC) = dhcp_getIpAddr;
    AT_memcpy(m + 0x1C, dhcp_mac_addr, 6);
    *(s32*)(m + 0xEC) = magic_cookie;
    p = m + 0xEC + 0xA;
    m[0xF0] = 0x35;
    m[0xF1] = 1;
    m[0xF2] = 7;
    m[0xF3] = 0x3D;
    m[0xF4] = 7;
    m[0xF5] = 1;
    AT_memcpy(p, dhcp_mac_addr, 6);
    p[6] = 0x36;
    p[7] = 4;
    p += 8;
    AT_memcpy(p, &dhcp_getServer, 4);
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

    g = dhcp_sendBuf;
    AT_memset(m, 0, 0x5DC);
    m[0] = 1;
    m[1] = 1;
    m[2] = 6;
    m[3] = 0;
    AT_memcpy(m + 4, &transaction_id, 4);
    *(u16*)(m + 0xA) = 0;
    if (dhcp_state == 4 || dhcp_state == 5) {
        *(u32*)(m + 0xC) = dhcp_getIpAddr;
    }
    AT_memcpy(m + 0x1C, dhcp_mac_addr, 6);
    *(s32*)(m + 0xEC) = magic_cookie;
    m[0xF0] = 0x35;
    m[0xF1] = 1;
    p = m + 0xEC;
    p += 0xA;
    m[0xF2] = 3;
    m[0xF3] = 0x3D;
    m[0xF4] = 7;
    m[0xF5] = 1;
    AT_memcpy(p, dhcp_mac_addr, 6);
    p += 6;
    p[0] = 0x37;
    q = g + 0x1394;
    p[1] = dhcp_addpara_num + 5;
    i = 0;
    p[2] = 1;
    p[3] = 3;
    p[4] = 6;
    p[5] = 0xF;
    p[6] = 0x1C;
    p += 7;
    for (; i < dhcp_addpara_num; i++) {
        *p++ = *q++;
    }
    if (dhcp_state != 4 && dhcp_state != 5) {
        p[0] = 0x36;
        p[1] = 4;
        p += 2;
        AT_memcpy(p, &dhcp_getServer, 4);
        p += 4;
    }
    if (dhcp_reqLeaseTime != 0) {
        p[0] = 0x33;
        p[1] = 4;
        p += 2;
        lease = dhcp_reqLeaseTime;
        AT_memcpy(p, &lease, 4);
        p += 4;
    }
    if (dhcp_state != 4 && dhcp_state != 5) {
        p[0] = 0x32;
        p[1] = 4;
        p += 2;
        AT_memcpy(p, &dhcp_getIpAddr, 4);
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

    g = dhcp_sendBuf;
    AT_memset(m, 0, 0x5DC);
    m[0] = 1;
    i = 0;
    m[1] = 1;
    m[2] = 6;
    m[3] = 0;
    AT_GetCurrentMiliSec(&dhcp_lastTime);
    transaction_id = dhcp_lastTime;
    AT_memcpy(m + 4, &transaction_id, 4);
    *(u16*)(m + 0xA) = 0;
    AT_memcpy(m + 0x1C, dhcp_mac_addr, 6);
    *(s32*)(m + 0xEC) = magic_cookie;
    p = m + 0xEC;
    p += 0xA;
    m[0xF0] = 0x35;
    m[0xF1] = 1;
    m[0xF2] = 1;
    m[0xF3] = 0x3D;
    m[0xF4] = 7;
    m[0xF5] = 1;
    AT_memcpy(p, dhcp_mac_addr, 6);
    p += 6;
    p[0] = 0x37;
    p[1] = dhcp_addpara_num + 5;
    q = g + 0x1394;
    p[2] = 1;
    p[3] = 3;
    p[4] = 6;
    p[5] = 0xF;
    p[6] = 0x1C;
    p += 7;
    for (; i < dhcp_addpara_num; i++) {
        *p++ = *q++;
    }
    if (dhcp_reqLeaseTime != 0) {
        p[0] = 0x33;
        p[1] = 4;
        p += 2;
        lease = dhcp_reqLeaseTime;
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
    switch (dhcp_sub_state) {
    case 0:
        CLOSE_SOCK();
        cfg.mFamily = 4;
        cfg.mAddr = 0;
        cfg.mMask = -1;
        cfg.mGateway = -1;
        if (if_config(dhcp_ifnum, &cfg) != 0) {
            dhcp_errno = 3;
            dhcp_sub_state = -1;
            dhcp_state = -2;
            break;
        }
        dhcp_if_up = 1;
        if (dhcp_open_for_request() != 0) {
            break;
        }
        retransCount_345 = dhcp_retransCount;
    case 1:
        if (dhcp_sub_state == 0) {
            dhcp_sub_state = 1;
        } else if ((u32)(now - lastTime_344) < 300) {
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
        if (udp_send(dhcp_nh, &from, &to, 0x43, 0, 1, &piece) < 0) {
            CLOSE_SOCK();
            dhcp_errno = 5;
            dhcp_sub_state = -1;
            dhcp_state = -2;
        } else {
            retransCount_345--;
            lastTime_344 = now;
            if (retransCount_345 <= 0) {
                CLOSE_SOCK();
                dhcp_state = 0;
                dhcp_sub_state = 0;
                DHCP_set_inf(0xF, 0, 0);
                DHCP_set_inf(0xE, 0, 0);
            }
        }
        break;
    }
    return dhcp_state;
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
    switch (dhcp_sub_state) {
    case 0:
        transaction_id = now;
        if (dhcp_state == 2) {
            retransCount_289 = 0;
            AT_GetCurrentMiliSec(&startTime_291);
        }
        if (dhcp_open_for_request() != 0) {
            break;
        }
        dhcp_sub_state = 1;
    case 1:
        n = dhcp_compose_request(gMsg);
        dhcp_rcvFlag = 0;
        if (dhcp_state == 4) {
            server = dhcp_getServer;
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
        if (udp_send(dhcp_nh, &from, &to, 0x43, 0, 1, &piece) < 0) {
            CLOSE_SOCK();
            dhcp_errno = 5;
            dhcp_sub_state = -1;
            dhcp_state = -2;
        } else {
            lastTime_288 = now;
            if (dhcp_state == 2) {
                if (retransCount_289 >= 5) {
                    wait = backoff_511[4];
                } else {
                    wait = backoff_511[retransCount_289];
                }
                AT_GetCounter(&r);
                retransInterval_292 = r % 2000 + wait * 1000 - 1000;
            }
            if (dhcp_state == 4) {
                left = dhcp_t2Time - dhcp_leaseTimer;
                if (left >= 120) {
                    retransTime_290 = (left >> 1) * 1000;
                } else {
                    retransTime_290 = 0;
                }
            } else if (dhcp_state == 5) {
                left = dhcp_leaseTime - dhcp_leaseTimer;
                if (left >= 120) {
                    retransTime_290 = (left >> 1) * 1000;
                } else {
                    retransTime_290 = 0;
                }
            }
            dhcp_sub_state = 2;
        }
        break;
    case 2:
        if (dhcp_rcvFlag != 0) {
            if (dhcp_state == 4 || dhcp_state == 5) {
                dhcp_calc_lease(gMsg + 0x6C8);
                dhcp_leaseTimer = 0;
            }
            CLOSE_SOCK();
            dhcp_get_param(gMsg + 0x5DC);
            dhcp_sub_state = 0;
            dhcp_state = 3;
        } else if (dhcp_state == 2) {
            if (now - startTime_291 >= dhcp_timeout) {
                CLOSE_SOCK();
                dhcp_state = -1;
                dhcp_sub_state = -1;
                dhcp_errno = 7;
            } else if ((u32)(now - lastTime_288) >= retransInterval_292) {
                dhcp_sub_state = 1;
                retransCount_289++;
            }
        } else if (dhcp_state == 4) {
            if (retransTime_290 != 0 && (u32)(now - lastTime_288) >= retransTime_290) {
                dhcp_sub_state = 1;
            } else {
                dhcp_errno = 8;
            }
        } else if (dhcp_state == 5) {
            if (retransTime_290 != 0 && (u32)(now - lastTime_288) >= retransTime_290) {
                dhcp_sub_state = 1;
            } else {
                dhcp_errno = 9;
            }
        }
        break;
    }
    return dhcp_state;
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
    switch (dhcp_sub_state) {
    case 0:
        CLOSE_SOCK();
        cfg.mFamily = 4;
        cfg.mAddr = 0;
        cfg.mMask = -1;
        cfg.mGateway = -1;
        if (if_config(dhcp_ifnum, &cfg) != 0) {
            if_down(dhcp_ifnum, 4);
            cfg2.mFamily = 4;
            cfg2.mAddr = 0;
            cfg2.mMask = -1;
            cfg2.mGateway = -1;
            if (if_config(dhcp_ifnum, &cfg2) != 0) {
                dhcp_sub_state = -1;
                dhcp_state = -2;
                dhcp_errno = 3;
                break;
            }
        }
        any.mFamily = 4;
        dhcp_if_up = 1;
        *(s32*)any.mAddr = 0;
        if ((dhcp_nh = udp_open(0, 0x44, &any, 0x43, 0, (RecvCallback)dhcp_udp_receiver)) < 0) {
            if_down(dhcp_ifnum, 4);
            dhcp_if_up = 0;
            dhcp_sub_state = -1;
            dhcp_state = -2;
            dhcp_errno = 4;
            break;
        }
        retransCount_267 = 0;
        AT_GetCurrentMiliSec(&startTime_268);
        dhcp_sub_state = 1;
    case 1:
        n = dhcp_compose_discover(gMsg);
        from.mFamily = 4;
        to.mFamily = 4;
        dhcp_rcvFlag = 0;
        *(s32*)from.mAddr = 0;
        *(s32*)to.mAddr = -1;
        if (n <= 300) {
            n = 300;
        }
        piece.mLen = n;
        piece.mAddr = (u32)gMsg;
        if (udp_send(dhcp_nh, &from, &to, 0x43, 0, 1, &piece) < 0) {
            CLOSE_SOCK();
            dhcp_errno = 5;
            dhcp_sub_state = -1;
            dhcp_state = -2;
        } else {
            lastTime_266 = now;
            if (retransCount_267 >= 5) {
                wait = backoff_511[4];
            } else {
                wait = backoff_511[retransCount_267];
            }
            AT_GetCounter(&r);
            retransInterval_269 = r % 2000;
            retransInterval_269 += wait * 1000 - 1000;
            dhcp_sub_state = 2;
        }
        break;
    case 2:
        if (dhcp_rcvFlag != 0) {
            dhcp_sub_state = 0;
            dhcp_state = 2;
        } else if (now - startTime_268 >= dhcp_timeout) {
            CLOSE_SOCK();
            dhcp_state = -1;
            dhcp_sub_state = -1;
            dhcp_errno = 6;
        } else if ((u32)(now - lastTime_266) >= retransInterval_269) {
            dhcp_sub_state = 1;
            retransCount_267++;
        }
        break;
    }
    return dhcp_state;
}



/* Sets the host name sent with the messages. */
s32 DHCP_hostname(const u8* name) {
    u32 n;

    dhcp_errno = 0;
    if (name == 0) {
        dhcp_errno = 1;
        return -1;
    }
    n = AT_strlen(name);
    if (n < 0x100 && n != 0) {
        DHCP_set_inf(0x10, n, name);
        return 0;
    }
    dhcp_errno = 1;
    return -1;
}



s32 DHCP_get_state(void) {
    return dhcp_state;
}



s32 DHCP_timer(void) {
    return dhcp_state;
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
        AT_GetCurrentSec(&dhcp_leaseStart);
        dhcp_leaseEnd = dhcp_leaseStart + dhcp_leaseTime;
        if (SearchOption(opts, 0x3A, &v) == 4) {
            AT_memcpy(&t, v, 4);
            t2 = t;
            DHCP_set_inf(8, 4, &t2);
        } else {
            DHCP_set_inf(8, 0, 0);
            dhcp_t1Time = dhcp_leaseTime >> 1;
        }
        if (SearchOption(opts, 0x3B, &v) == 4) {
            AT_memcpy(&t, v, 4);
            t2 = t;
            DHCP_set_inf(9, 4, &t2);
            return;
        }
        DHCP_set_inf(9, 0, 0);
        dhcp_t2Time = (dhcp_leaseTime >> 1) + ((dhcp_leaseTime >> 2) + (dhcp_leaseTime >> 3));
        return;
    }
    DHCP_set_inf(7, 0, 0);
    dhcp_leaseTime = -1;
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
    if (dhcp_state != 3 && dhcp_state != 4 && dhcp_state != 5) {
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
    if (dhcp_state != 3 && dhcp_state != 4 && dhcp_state != 5) {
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

    g = dhcp_sendBuf;
    if (query == 0) {
        info->m4 = (s32)(g + 0xBB8);
        return 0;
    }
    m = g + 0xBB8;
    opts = m + 0xEC;
    if (g[0xBB8] != 2 || m[1] != 1 || m[2] != 6) {
        return 0;
    }
    if (AT_memcmp(m + 4, &transaction_id, 4) != 0) {
        return 0;
    }
    if (AT_memcmp(m + 0x1C, dhcp_mac_addr, 6) != 0) {
        return 0;
    }
    if (AT_memcmp(opts, &magic_cookie, 4) != 0) {
        return 0;
    }
    if (dhcp_sub_state != 2) {
        return 0;
    }
    switch (dhcp_state) {
    case 3:
        break;
    case 1:
        if (dhcp_rcvFlag == 0 && SearchOption(opts, 0x35, &v) == 1 && *v == 2 &&
            SearchOption(opts, 0x36, &v) == 4) {
            DHCP_set_inf(0xE, 4, v);
            dhcp_getIpAddr = *(u32*)(m + 0x10);
            dhcp_rcvFlag = 1;
        }
        break;
    case 2:
        if (dhcp_rcvFlag == 0 && SearchOption(opts, 0x35, &v) == 1 && *v == 5) {
            AT_memcpy(g + 0x5DC, m, info->mLen);
            dhcp_rcvFlag = 1;
        }
        break;
    case 4:
        if (dhcp_rcvFlag == 0 && SearchOption(opts, 0x35, &v) == 1 && *v == 5 &&
            dhcp_getIpAddr == *(u32*)(m + 0x10)) {
            AT_memcpy(g + 0x5DC, m, info->mLen);
            dhcp_rcvFlag = 1;
        }
        break;
    case 5:
        if (dhcp_rcvFlag == 0 && SearchOption(opts, 0x35, &v) == 1 && *v == 5 &&
            dhcp_getIpAddr == *(u32*)(m + 0x10)) {
            AT_memcpy(g + 0x5DC, m, info->mLen);
            dhcp_rcvFlag = 1;
        }
        break;
    }
    return 0;
}



/* Stops the client. */
void DHCP_terminate(void) {
    AT_TASK_ResetTimer(dhcp_timer);
    if (dhcp_nh != -1) {
        udp_close(dhcp_nh);
        dhcp_nh = -1;
    }
    dhcp_if_up = set_if_state(0);
    dhcp_ifnum = -1;
}



/* Starts an inform (state 6) with count tries. */
s32 DHCP_release_nb(s32 a, s32 b, s32 count) {
    if (dhcp_ifnum < 0) {
        return -1;
    }
    dhcp_retransCount = count;
    dhcp_state = 6;
    dhcp_sub_state = 0;
    dhcp_errno = 0;
    return 0;
}



/* Starts getting a lease (without blocking): the address, mask and
 * broadcast address are written to addr, mask and bcast when bound. */
s32 DHCP_request_nb(s32 unused, s32 a, u32 lease, s32 b, u32* addr, u32* mask, u32* bcast, s32 timeout) {
    dhcp_errno = 0;
    if (dhcp_ifnum < 0) {
        return -1;
    }
    if (dhcp_state != 0) {
        dhcp_errno = 2;
        return -1;
    }
    if (addr == 0 || mask == 0 || bcast == 0) {
        dhcp_errno = 1;
        return -1;
    }
    dhcp_pIpAddr = addr;
    dhcp_pNetMask = mask;
    dhcp_pBcAddr = bcast;
    dhcp_state = 1;
    dhcp_reqIpAddr = a;
    dhcp_reqLeaseTime = lease;
    dhcp_timeout = timeout * 1000;
    dhcp_sub_state = 0;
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

    if (dhcp_ifnum >= 0) {
        return -1;
    }
    g = dhcp_sendBuf;
    dhcp_state = 0;
    dhcp_sub_state = 0;
    dhcp_rcvFlag = 0;
    dhcp_addpara_num = 0;
    for (i = 0; i < 0xFA; i++) {
        g[0x1394 + i] = 0;
    }
    dhcp_if_up = set_if_state(0);
    j = 0;
    dhcp_nh = -1;
    o = dhcp_inf_tbl;
    do {
        o->mSet = 0;
        AT_memset(o->mData, 0, o->mSize);
        j++;
        o++;
    } while (j < 12);
    r = 0;
    dhcp_pIpAddr = 0;
    dhcp_pNetMask = 0;
    dhcp_pBcAddr = 0;
    magic_cookie = 0x63825363;
    transaction_id = 0;
    dhcp_reqIpAddr = 0;
    dhcp_reqLeaseTime = 0;
    AT_memset(g + 0x1294, 0, 0x100);
    dhcp_msTimer = 0;
    cfg.mFamily = 4;
    cfg.mAddr = 0;
    cfg.mMask = 0;
    dhcp_lastTime = 0;
    dhcp_leaseTime = 0;
    dhcp_t1Time = 0;
    dhcp_t2Time = 0;
    dhcp_leaseTimer = 0;
    dhcp_retransCount = 0;
    dhcp_leaseStart = 0;
    dhcp_leaseEnd = 0;
    dhcp_timeout = 0;
    dhcp_errno = 0;
    dhcp_ifnum = n;
    cfg.mGateway = 0;
    if (if_config(n, &cfg) < 0) {
        r = -1;
    } else if (if_get(n, &cfg, 0x1C, dhcp_mac_addr) < 0) {
        if_down(n, 4);
        r = -1;
    } else {
        if_down(n, 4);
    }
    if (r != 0) {
        dhcp_errno = 3;
        dhcp_ifnum = -1;
        return -1;
    }
    AT_TASK_SetTimer(0x50, 0, dhcp_timer);
    return 0;
}



/* Opens the client's socket for renew, rebind and inform. */
s32 dhcp_open_for_request(void) {
    AveAddr any;
    s32 unused0; /* frame filler */

    if (dhcp_state == 4 || dhcp_state == 5 || dhcp_state == 6) {
        if (dhcp_nh > -1) {
            udp_close(dhcp_nh);
        }
        any.mFamily = 4;
        *(s32*)any.mAddr = 0;
        if ((dhcp_nh = udp_open(0, 0x44, &any, 0x43, 0, (RecvCallback)dhcp_udp_receiver)) < 0) {
            if (dhcp_state == 6) {
                dhcp_if_up = set_if_state(0);
            }
            dhcp_errno = 4;
            dhcp_sub_state = -1;
            dhcp_state = -2;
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

    if (if_get(dhcp_ifnum, buf, 0x1C, mac) < 0) {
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
            if (if_config(dhcp_ifnum, &cfg) != 0) {
                if_down(dhcp_ifnum, 4);
                cfg2.mFamily = 4;
                cfg2.mAddr = 0;
                cfg2.mGateway = -1;
                cfg2.mMask = -1;
                if (if_config(dhcp_ifnum, &cfg2) != 0) {
                    dhcp_errno = 3;
                    dhcp_sub_state = -1;
                    dhcp_state = -2;
                    return 0;
                }
            }
            return 1;
        case 0:
            if_down(dhcp_ifnum, 4);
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

    o = dhcp_inf_tbl;
    r = -1;
    for (i = 0; i < 12; i++, o++) {
        if (id == o->mId) {
            if (dhcp_inf_tbl[i].mSet != 0) {
                r = 0;
            }
            if (out != 0) {
                switch (dhcp_inf_tbl[i].mKind) {
                case 0:
                    AT_strcpy(out, dhcp_inf_tbl[i].mData);
                    break;
                case 1:
                    AT_memcpy(out, dhcp_inf_tbl[i].mData, dhcp_inf_tbl[i].mSize);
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

    o = dhcp_inf_tbl;
    r = -1;
    for (i = 0; i < 12; i++, o++) {
        if (id == o->mId) {
            e = dhcp_inf_tbl;
            e += i;
            r = 0;
            switch (e->mKind) {
            case 0:
            case 1:
                if (data != 0) {
                    dhcp_inf_tbl[i].mSet = 1;
                    AT_memcpy(dhcp_inf_tbl[i].mData, data, dhcp_inf_tbl[i].mSize);
                    if (e->mKind == 0) {
                        if (len < dhcp_inf_tbl[i].mSize) {
                            end = dhcp_inf_tbl[i].mData;
                            end += len;
                        } else {
                            end = dhcp_inf_tbl[i].mData;
                            end += dhcp_inf_tbl[i].mSize - 1;
                        }
                        *end = 0;
                    }
                } else {
                    dhcp_inf_tbl[i].mSet = 0;
                    if (len > 0) {
                        AT_memset(dhcp_inf_tbl[i].mData, 0, dhcp_inf_tbl[i].mSize);
                    }
                }
                break;
            }
            break;
        }
    }
    return r;
}
