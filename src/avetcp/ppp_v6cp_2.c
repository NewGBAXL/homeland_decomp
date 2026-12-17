/* AVE-TCP: ppp_v6cp_2 (m2c draft; see docs/avetcp.md).
 * NONMATCHING: m2c draft. */
#include "avetcp/avetcp.h"
#include "ppp_v6cp.h"

/* still largely m2c output: fields are reached by offset */
#define FIELD(expr, type_ptr, offset) (((type_ptr)(expr))[(offset) / sizeof(*(type_ptr)0)])
#define FIELD_B(expr, type_ptr, offset) (*(type_ptr)((s8*)(expr) + (offset)))

s32 PP_ComDial();
u32 AT_strlen();
s32 PP_fsm_send(u8 *arg0, u8 arg1, u8 arg2, u8 *arg3);
s16 PP_ntohopt();
s16 PP_pullup();
u16 PP_len_p();
u32 PP_alloc_mbuf_work();
u16 PP_get16();
s32 PP_get32();
s8 * PP_put32();

s32 ipv6cp_reject(u8 *arg0, u8 *arg1, s32 arg2);
s32 ipv6cp_nak(u8 *arg0, u8 *arg1, s32 arg2);
s32 ipv6cp_ack(u8 *arg0, u8 *arg1, u32 arg2);
s16 ipv6cp_request(u8 *arg0, u8 *arg1, s32 arg2);
s16 ipv6cp_check(s32 arg0, u8 *arg1, u8 *arg2, u8 *arg3, s16 arg4);
u32 ipv6cp_makereq(u8 *arg0);
void ipv6cp_makeoptions(u8 *arg0, s32 arg1, s16 arg2);
void ipv6cp_option(u8 **arg0, u8 *arg1, s32 arg2, s32 arg3, s32 arg4);
s32 AT_GC_PPP_Dial(u8 *arg0);

static u8 PP_tpp_buf[4];
static u8 PP_tpp_c;

static inline u32 OptKind(u32 k) {
    s32 ok;
    if (k < 8U) {
        return k;
    }
    ok = 0;
    if (k >= 0x80U && k < 0x90U) {
        ok = 1;
    }
    if (ok != 0) {
        return k - 0x78;
    }
    return 0;
}

s32 ipv6cp_reject(u8 *arg0, u8 *arg1, s32 arg2) {
    u8 *st;
    s32 left;
    s16 n;
    s16 sfill0;
    u8 opt[4];

    st = FIELD(arg0, u8 **, 0x30);
    left = *(s16 *)(arg1 + 2);
    if (arg1[1] != arg0[1]) {
        return -1;
    }
    while (left > 0 && PP_ntohopt(opt, &arg2) != -1) {
        left -= opt[1];
        if (left < 0) {
            return -1;
        }
        if (!(*(s16 *)(st + 0x1C) & (1 << OptKind(opt[0])))) {
            return -1;
        }
        n = opt[1] - 2;
        while (n-- > 0) {
            if ((PP_pullup(&arg2, &PP_tpp_c, 1) != 1 ? -1 : (s16)PP_tpp_c) == -1) {
                return -1;
            }
        }
        *(s16 *)(st + 0x1C) &= ~(1 << OptKind(opt[0]));
    }
    return 0;
}



s32 ipv6cp_nak(u8 *arg0, u8 *arg1, s32 arg2) {
    u8 *st;
    u8 *st2;
    s32 left;
    u8 opt[4];
    s16 r;

    st = FIELD(arg0, u8 **, 0x30);
    st2 = st;
    left = *(s16 *)(arg1 + 2);
    if (arg1[1] != arg0[1]) {
        return -1;
    }
    while (left > 0 && PP_ntohopt(opt, &arg2) != -1) {
        left -= opt[1];
        if (left < 0) {
            return -1;
        }
        if (!(*(s16 *)(st + 0x1C) & (1 << OptKind(opt[0])))) {
            *(s16 *)(st + 0x1C) |= 1 << OptKind(opt[0]);
        }
        r = ipv6cp_check((s32)&arg2, st, st2, opt, 0);
        if (r == -1) {
            return -1;
        }
        if (r == 4) {
            *(s16 *)(st + 0x1C) &= ~(1 << OptKind(opt[0]));
        }
    }
    return 0;
}



/* The original tests buf with `bne .+8; b skip` (98.7%). Tried without effect: if (buf != 0),
   goto, do { break; } while (0); a store in the empty branch is worse. */
/* Whether an option type is in the 0x80..0x8F range. */
static inline s32 Ipv6cpIsExtType(u32 type) {
    return type >= 0x80 && type < 0x90;
}

/* The mask bit number of an option type (0x80..0x8F take bits 8..23). */
static inline u32 Ipv6cpTypeBit(u32 type) {
    if (type < 8) {
        return type;
    }
    if (Ipv6cpIsExtType(type)) {
        return type - 0x78;
    }
    return 0;
}

/* The IPV6CP options in o as a new mbuf chain (0: none). */
static inline u32 Ipv6cpBuildOpts(u8 *o) {
    u32 bp;

    bp = 0;
    bp = PP_alloc_mbuf_work(0);
    if (bp == 0) {
        return 0;
    }
    ipv6cp_makeoptions((u8 *)&bp, (s32)o, *(s16 *)o);
    return bp;
}

s32 ipv6cp_ack(u8 *arg0, u8 *arg1, u32 arg2) {
    u8 *st;
    s16 bad;
    u32 cur;
    s16 c;
    s16 d;

    bad = 0;
    if (arg1[1] != arg0[1]) {
        return -1;
    }
    st = FIELD(arg0, u8 **, 0x30);
    cur = Ipv6cpBuildOpts(st + 0x1C);
    if (*(s16 *)(arg1 + 2) != (u16)PP_len_p(cur)) {
        bad = 1;
    } else {
        while ((c = PP_pullup(&cur, &PP_tpp_c, 1) != 1 ? -1 : (s16)PP_tpp_c) != -1) {
            d = PP_pullup(&arg2, &PP_tpp_c, 1) != 1 ? -1 : (s16)PP_tpp_c;
            if (d == -1 || d != c) {
                bad = 1;
                break;
            }
        }
    }
    if (bad != 0) {
        return -1;
    }
    arg0[0xB] += 1;
    return 0;
}



s16 ipv6cp_request(u8 *arg0, u8 *arg1, s32 arg2) {
    u8 *st;
    s32 left;
    s16 res;
    s16 r;
    u8 *pkt;
    u8 *self;
    u8 *out;
    u8 opt[2];

    self = arg0;
    pkt = arg1;
    res = 2;
    st = *(u8 **)(arg0 + 0x30);
    left = *(s16 *)(arg1 + 2);
    out = 0;
    *(s16 *)(st + 0x50) = 0;
    while (left > 0 && PP_ntohopt(opt, &arg2) != -1) {
        if ((left -= opt[1]) < 0) {
            return -1;
        }
        r = ipv6cp_check((s32)&arg2, st, st + 0x34, opt, 1);
        if (r == -1) {
            return -1;
        }
        if (r < res) {
            continue;
        }
        if (r > res) {
            out = 0;
            res = r;
        }
        if (r != 4) {
            *(s16 *)(st + 0x50) |= 1 << Ipv6cpTypeBit(opt[0]);
        }
        ipv6cp_option(&out, st + 0x50, opt[0], opt[1], (s32)&arg2);
        if (r > 3) {
            PP_fsm_send(self, (u8)res, pkt[1], out);
        }
    }
    if (res == 3) {
        if (self[6] != 0) {
            self[6]--;
        } else {
            res = 4;
            PP_fsm_send(self, 4, pkt[1], out);
        }
    }
    r = res;
    if (r > 3) {
        return (s16)(r != 2);
    }
    PP_fsm_send(self, (u8)res, pkt[1], out);
    return (s16)(r != 2);
}


#define IPCP_GET8(cur) (PP_pullup((cur), &PP_tpp_c, 1) != 1 ? -1 : (s16)PP_tpp_c)
#define IPCP_GET16(cur) (PP_pullup((cur), PP_tpp_buf, 2) != 2 ? -1 : (u16)PP_get16(PP_tpp_buf))
#define IPCP_GET32(cur) (PP_pullup((cur), PP_tpp_buf, 4) != 4 ? 0 : PP_get32(PP_tpp_buf))


/* Checks one received IPCP option (2: ack, 3: nak, 4: reject). */
s16 ipv6cp_check(s32 arg0, u8 *arg1, u8 *arg2, u8 *arg3, s16 arg4) {
    s16 left;
    s16 res;
    s32 a;

    res = 2;
    left = arg3[1] - 2;
    switch (arg3[0]) {
    case 2:
        *(s16 *)(arg2 + 0x30) = IPCP_GET16((u8 **)arg0);
        res = 4;
        left -= 2;
        break;
    case 1:
        *(u32 *)(arg2 + 0x20) = IPCP_GET32((u8 **)arg0);
        *(u32 *)(arg2 + 0x24) = IPCP_GET32((u8 **)arg0);
        left -= 8;
        if (arg4 == 0) {
            *(u32 *)(arg1 + 0x8) = *(u32 *)(arg2 + 0x20);
            *(u32 *)(arg1 + 0xC) = *(u32 *)(arg2 + 0x24);
            *(u32 *)(arg1 + 0x44) = *(u32 *)(arg2 + 0x20);
            *(u32 *)(arg1 + 0x48) = *(u32 *)(arg2 + 0x24);
            break;
        }
        if ((a = *(s32 *)(arg2 + 0x20)) != 0 || *(s32 *)(arg2 + 0x24) != 0) {
            *(u32 *)(arg1 + 0x3C) = a;
            *(u32 *)(arg1 + 0x40) = *(u32 *)(arg2 + 0x24);
            *(u32 *)(arg1 + 0x10) = *(u32 *)(arg2 + 0x20);
            *(u32 *)(arg1 + 0x14) = *(u32 *)(arg2 + 0x24);
        } else {
            res = 3;
            *(u32 *)(arg1 + 0x54) = *(u32 *)(arg1 + 0x3C);
            *(u32 *)(arg1 + 0x58) = *(u32 *)(arg1 + 0x40);
        }
        break;
    default:
        res = 4;
        break;
    }
    if (!(*(s16 *)arg2 & (1 << Ipv6cpTypeBit(arg3[0])))) {
        res = 4;
    }
    if (left < 0) {
        return -1;
    }
    if (arg4 == 0 && left > 0) {
        while (left-- > 0) {
            if (IPCP_GET8((u8 **)arg0) == -1) {
                return -1;
            }
        }
    }
    return res;
}


static inline s32 OptCode(s32 k) {
    if (k < 8) {
        return k;
    }
    if (k < 0x20) {
        return k + 0x78;
    }
    return 0;
}

static inline void OptAddAll(u32 *buf, s32 maskp, s16 mask) {
    s32 m;
    u8 *len;
    s16 i;

    if (*buf == 0) {
        *buf = PP_alloc_mbuf_work(0);
        if (*buf == 0) {
            return;
        }
    }
    m = mask;
    len = ipv6cp_option_length + 1;
    for (i = 1; i < 0x20; len++, i++) {
        if (m & (1 << i)) {
            ipv6cp_option((u8 **)buf, (u8 *)maskp, OptCode(i), *len, 0);
        }
    }
}


u32 ipv6cp_makereq(u8 *arg0) {
    u32 buf;
    u8 *st;

    st = FIELD(arg0, u8 **, 0x30);
    buf = 0;
    buf = PP_alloc_mbuf_work(0);
    if (buf == 0) {
        return 0;
    }
    OptAddAll(&buf, (s32)(st + 0x1C), *(s16 *)(st + 0x1C));
    return buf;
}



void ipv6cp_makeoptions(u8 *arg0, s32 arg1, s16 arg2) {
    u8 *len;
    s32 m;
    s16 i;

    if (*(u32 *)arg0 == 0) {
        *(u32 *)arg0 = PP_alloc_mbuf_work(0);
        if (*(u32 *)arg0 == 0) {
            return;
        }
    }
    m = arg2;
    len = ipv6cp_option_length + 1;
    for (i = 1; i < 0x20; len++, i++) {
        if (m & (1 << i)) {
            ipv6cp_option((u8 **)arg0, (u8 *)arg1, OptCode(i), *len, 0);
        }
    }
}



void ipv6cp_option(u8 **arg0, u8 *arg1, s32 arg2, s32 arg3, s32 arg4) {
    u8 *p;
    u8 *blk;
    s16 n;

    n = arg3 - 2;
    if (*arg0 != 0) {
        blk = *arg0;
    } else {
        blk = (u8 *)PP_alloc_mbuf_work(0);
        if (blk == 0) {
            return;
        }
        *arg0 = blk;
    }
    p = *(u8 **)blk + *(u16 *)(blk + 4);
    p[0] = arg2;
    p[1] = arg3;
    p += 2;
    switch (arg2) {
    case 2:
        break;
    case 1:
        p = (u8 *)PP_put32(p, *(u32 *)(arg1 + 4));
        p = (u8 *)PP_put32(p, *(u32 *)(arg1 + 8));
        n -= 8;
        break;
    }
    while (n-- > 0) {
        *p++ = PP_pullup(arg4, &PP_tpp_c, 1) != 1 ? -1 : (s16)PP_tpp_c;
    }
    *(u16 *)(blk + 4) += arg3;
}
