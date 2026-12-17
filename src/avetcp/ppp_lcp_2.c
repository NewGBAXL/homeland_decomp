/* AVE-TCP: ppp_lcp_2 (m2c draft; see docs/avetcp.md).
 * NONMATCHING: m2c draft. */
#include "avetcp/avetcp.h"
#include "ppp_api.h"
#include "ppp_lcp.h"
#include "ppp_mbuf.h"

/* still largely m2c output: fields are reached by offset */
#define FIELD(expr, type_ptr, offset) (((type_ptr)(expr))[(offset) / sizeof(*(type_ptr)0)])
#define FIELD_B(expr, type_ptr, offset) (*(type_ptr)((s8*)(expr) + (offset)))

s32 AT_PPP_MBUF_UnAssign();
s32 AT_PPP_MBUF_Assign();
s32 AT_GetCurrentMiliSec();
s32 AT_memset();
s32 PP_fsm_send(u8 *arg0, u8 arg1, u8 arg2, u8 *arg3);
s16 PP_ntohopt();

s32 lcp_reject(u8 *arg0, u8 *arg1, s32 arg2);
s32 lcp_nak(u8 *arg0, u8 *arg1, s32 arg2);
s32 lcp_ack(u8 *arg0, u8 *arg1, u32 arg2);
s16 lcp_request(u8 *arg0, u8 *arg1, s32 arg2);
s16 lcp_check(s32 arg0, u8 *arg1, u8 *arg2, u8 *arg3, s16 arg4);
u32 lcp_makereq(u8 *arg0);
void lcp_option(u8 **pkt, u8 *cfg, u8 type, u8 len, s32 src);
s32 dolcp_auth(u8 *arg0, s16 arg1);
void dolcp_acfc(void);
s32 AT_PPP_MBUF_Init(void);
s16 PP_dqdata(u8 *arg0, s32 arg1, u16 arg2);
s32 *PP_qdata(s32 arg0, u16 arg1);
u8 *PP_pushdown(u8 *arg0, s16 arg1);
s16 PP_pullup(u8 **arg0, u8 *arg1, u16 arg2);
void PP_trim_mbuf(u8 **arg0, u16 arg1);
u16 PP_len_p(u8 *arg0);
u8 *PP_alloc_mbuf_work(u16 arg0);
void MD5Final(u8 *arg0, u8 *arg1);
void MD5Update(u8 *ctx, u8 *input, u32 len);
void MD5Init(u8 *arg0);
void MD5Transform(u8 *arg0, s32 arg1);
s32 PP_get16(u8 *p);
s32 PP_get32(u8 *p);
u8 *PP_put16(u8 *p, u16 v);
u8 *PP_put32(u8 *p, u32 v);

#pragma push
#pragma opt_lifetimes off
static u8 PP_tpp_buf[4];
static u8 PP_tpp_c;
const u8 lcp_option_length[9] = {4, 4, 6, 4, 4, 6, 6, 2, 2};

s32 lcp_reject(u8 *arg0, u8 *arg1, s32 arg2) {
    u8 *st;
    s32 left;
    s16 k;
    s32 sfill1;
    u8 opt[2];

    k = 0;
    st = *(u8 **)(arg0 + 0x30);
    left = *(s16 *)(arg1 + 2);
    if (arg1[1] != arg0[1]) {
        return -1;
    }
    while (left > 0 && PP_ntohopt(opt, &arg2) != -1) {
        if ((left -= opt[1]) < 0) {
            return -1;
        }
        if (opt[0] <= 8 && (opt[0] < k || !(*(s16 *)(st + 0x1C) & (1 << opt[0])))) {
            return -1;
        }
        k = opt[1] - 2;
        while (k-- > 0) {
            if ((PP_pullup((u8 **)&arg2, &PP_tpp_c, 1) != 1 ? -1 : (s16)PP_tpp_c) == -1) {
                return -1;
            }
        }
        k = opt[0];
        if (opt[0] <= 8 && (opt[0] != 3 || !(*(s16 *)(st + 0x1C) & (1 << opt[0])))) {
            *(s16 *)(st + 0x1C) &= ~(1 << opt[0]);
        }
    }
    return 0;
}
#pragma pop



s32 lcp_nak(u8 *arg0, u8 *arg1, s32 arg2) {
    u8 *st;
    u8 *st2;
    s32 left;
    s16 last;
    s32 cursor;
    u8 opt[2];
    s32 bit;
    s16 r;

    last = 0;
    cursor = arg2;
    st = st2 = *(u8 **)(arg0 + 0x30);
    left = *(s16 *)(arg1 + 2);
    if (arg1[1] != arg0[1]) {
        return -1;
    }
    while (left > 0 && PP_ntohopt(opt, &cursor) != -1) {
        if ((left -= opt[1]) < 0) {
            return -1;
        }
        if (opt[0] <= 8) {
            if (opt[0] < last || !(*(s16 *)(st + 0x1C) & (1 << opt[0]))) {
                bit = 1 << opt[0];
                if (*(s16 *)(st + 0x1C) & bit) {
                    return -1;
                }
                *(s16 *)(st + 0x1C) |= bit;
                last = 9;
            } else {
                last = opt[0];
            }
        }
        r = lcp_check((s32)&cursor, st, st2, opt, 0);
        if (r == -1) {
            return -1;
        }
        if (r == 4 && opt[0] <= 8 && (opt[0] != 3 || !(*(s16 *)(st + 0x1C) & (1 << opt[0])))) {
            *(s16 *)(st + 0x1C) &= ~(1 << opt[0]);
        }
    }
    return 0;
}



/* Does the peer's option list (arg2) match the one we would send? */
/* The options in st's LCP block as a new mbuf chain (0: none). */
static inline u8 *LcpBuildOpts(u8 *o) {
    u8 *bp;
    s16 mask;
    s16 i;
    u8 *ids;

    bp = 0;
    bp = PP_alloc_mbuf_work(0);
    if (bp == 0) {
        return 0;
    }
    mask = *(s16 *)o;
    for (i = 1, ids = lcp_option_length + 1; i <= 8; ids++, i++) {
        if (mask & (1 << i)) {
            lcp_option(&bp, o, i, *ids, 0);
        }
    }
    return bp;
}

s32 lcp_ack(u8 *arg0, u8 *arg1, u32 arg2) {
    u8 *mine;
    s16 diff;
    s16 a;
    s16 b;
    u8 *st;

    diff = 0;
    if (arg1[1] != arg0[1]) {
        return -1;
    }
    st = *(u8 **)(arg0 + 0x30);
    mine = LcpBuildOpts(st + 0x1C);
    if (*(s16 *)(arg1 + 2) != PP_len_p(mine)) {
        diff = 1;
    } else {
        while ((a = (PP_pullup(&mine, &PP_tpp_c, 1) != 1 ? -1 : (s16)PP_tpp_c)) != -1) {
            b = (PP_pullup((u8 **)&arg2, &PP_tpp_c, 1) != 1 ? -1 : (s16)PP_tpp_c);
            if (b == -1 || b != a) {
                diff = 1;
                break;
            }
        }
    }
    if (diff != 0) {
        return -1;
    }
    return 0;
}



s16 lcp_request(u8 *arg0, u8 *arg1, s32 arg2) {
    u8 *st;
    s32 left;
    s16 res;
    u8 *p;
    u8 *pkt;
    s16 i;
    u8 *self;
    s16 mask;
    s32 cursor;
    u8 *out;
    u8 opt[2];
    s16 r;

    i = 0;
    self = arg0;
    pkt = arg1;
    res = 2;
    cursor = arg2;
    st = *(u8 **)(arg0 + 0x30);
    left = *(s16 *)(arg1 + 2);
    out = 0;
    *(s16 *)(st + 0x50) = i;
    out = PP_alloc_mbuf_work(1);
    if (st[0x4D] != 0) {
        *(s16 *)(st + 0x58) = i;
        *(s16 *)(st + 0x50) |= 8;
    }
    while (left > 0 && PP_ntohopt(opt, &cursor) != -1) {
        if ((left -= opt[1]) < 0) {
            return -1;
        }
        r = lcp_check((s32)&cursor, st, st + 0x34, opt, 1);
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
        if (r != 4 && opt[0] <= 8) {
            *(s16 *)(st + 0x50) |= 1 << opt[0];
        }
        lcp_option(&out, st + 0x50, opt[0], opt[1], (s32)&cursor);
    }
    mask = *(s16 *)(st + 0x38) & ~*(s16 *)(st + 0x50);
    if (res == 3) {
        if (self[6] != 0) {
            p = lcp_option_length + 1;
            for (i = 1; i <= 8; i++, p++) {
                if (mask & (1 << i)) {
                    lcp_option(&out, st + 0x50, i, *p, 0);
                }
            }
            self[6]--;
        } else {
            res = 4;
        }
    }
    PP_fsm_send(self, (u8)res, pkt[1], out);
    return (s16)(res != 2);
}


#define LCP_GET8(cur) (PP_pullup((cur), &PP_tpp_c, 1) != 1 ? -1 : (s16)PP_tpp_c)
#define LCP_GET16(cur) (PP_pullup((cur), PP_tpp_buf, 2) != 2 ? -1 : (u16)PP_get16(PP_tpp_buf))
#define LCP_GET32(cur) (PP_pullup((cur), PP_tpp_buf, 4) != 4 ? 0 : PP_get32(PP_tpp_buf))


/* Checks one received LCP option against our settings (2: ack, 3: nak, 4: reject). */
s16 lcp_check(s32 arg0, u8 *arg1, u8 *arg2, u8 *arg3, s16 arg4) {
    s32 magic;
    s16 left;
    s16 res;

    res = 2;
    left = arg3[1] - 2;
    switch (arg3[0]) {
    case 1:
        *(s16 *)(arg2 + 0x1E) = LCP_GET16((u8 **)arg0);
        left -= 2;
        if (*(s16 *)(arg2 + 0x1E) < 0x80) {
            *(s16 *)(arg2 + 0x1E) = 0x80;
            res = 3;
        } else if (*(s16 *)(arg2 + 0x1E) > 0x1000) {
            *(s16 *)(arg2 + 0x1E) = 0x1000;
            res = 3;
        }
        if (arg4 != 0 && (*(s16 *)(arg2 + 4) & 2) && *(s16 *)(arg2 + 0x1E) > *(s16 *)(arg2 + 6)) {
            *(s16 *)(arg2 + 0x1E) = *(s16 *)(arg2 + 6);
            res = 3;
        }
        break;
    case 2:
        *(u32 *)(arg2 + 0x20) = LCP_GET32((u8 **)arg0);
        left -= 4;
        if (PPP_pppoeFlag != 0) {
            res = 4;
            break;
        }
        if ((arg4 == 0 || (*(s16 *)(arg2 + 4) & 4)) &&
            *(u32 *)(arg2 + 0x20) != (*(u32 *)(arg2 + 0x20) | *(u32 *)(arg2 + 8))) {
            *(u32 *)(arg2 + 0x20) = *(u32 *)(arg2 + 0x20) | *(u32 *)(arg2 + 8);
            res = 3;
        }
        break;
    case 3:
        *(u16 *)(arg2 + 0x24) = LCP_GET16((u8 **)arg0);
        left -= 2;
        if (*(u16 *)(arg2 + 0x24) == 0xC223) {
            *(s8 *)(arg2 + 0x30) = LCP_GET8((u8 **)arg0);
            left -= 1;
        }
        if (arg2[0x19] != 0) {
            if (*(u16 *)(arg2 + 0x24) == 0xC023 || (*(u16 *)(arg2 + 0x24) == 0xC223 && (s32)arg2[0x30] == 5)) {
                *(u16 *)(arg2 + 0xC) = *(u16 *)(arg2 + 0x24);
                arg2[0x18] = arg2[0x30];
                break;
            }
            *(u16 *)(arg2 + 0x24) = 0xC023;
            arg2[0x30] = 0;
            res = 3;
            arg3[1] = 4;
            while (left > 0) {
                left--;
                if (LCP_GET8((u8 **)arg0) == -1) {
                    return -1;
                }
            }
            break;
        }
        if (*(u16 *)(arg2 + 0x24) != *(u16 *)(arg2 + 0xC) ||
            (*(u16 *)(arg2 + 0x24) == 0xC223 && *(s8 *)(arg2 + 0x30) != *(s8 *)(arg2 + 0x18))) {
            *(u16 *)(arg2 + 0x24) = *(u16 *)(arg2 + 0xC);
            res = 3;
            arg2[0x30] = arg2[0x18];
        }
        break;
    case 5:
        *(u32 *)(arg2 + 0x28) = LCP_GET32((u8 **)arg0);
        left -= 4;
        if (*(u32 *)(arg2 + 0x28) == 0 || *(u32 *)(arg1 + 0x5C) == *(u32 *)(arg1 + 0x28)) {
            AT_GetCurrentMiliSec(&magic);
            res = 3;
            *(u32 *)(arg2 + 0x28) += magic;
        }
        break;
    case 7:
        if (!(*(s16 *)arg2 & 0x80)) {
            res = 4;
        }
        break;
    case 8:
        if (PPP_pppoeFlag != 0) {
            res = 4;
        } else if (!(*(s16 *)arg2 & 0x100)) {
            res = 4;
        }
        break;
    case 0:
        res = 4;
        break;
    default:
        res = 4;
        break;
    }
    if (arg3[0] > 8 || !(*(s16 *)arg2 & (1 << arg3[0]))) {
        res = 4;
    }
    if (left < 0) {
        return -1;
    }
    if (arg4 == 0 && left > 0) {
        while (left-- > 0) {
            if (LCP_GET8((u8 **)arg0) == -1) {
                return -1;
            }
        }
    }
    return res;
}



/* Build our option list from the enabled option bits. */
u32 lcp_makereq(u8 *arg0) {
    u8 *opts;
    s16 mask;
    s16 i;
    u8 *ids;
    u8 *st;

    st = *(u8 **)(arg0 + 0x30);
    opts = 0;
    opts = PP_alloc_mbuf_work(0);
    if (opts == 0) {
        return 0;
    }
    mask = *(s16 *)(st + 0x1C);
    for (i = 1, ids = lcp_option_length + 1; i <= 8; ids++, i++) {
        if (mask & (1 << i)) {
            lcp_option(&opts, st + 0x1C, i, *ids, 0);
        }
    }
    return (u32)opts;
}



/* Append option type (len bytes) to the packet in *pkt, from the
   settings in cfg; any bytes the value does not fill come from the
   cursor src. */
void lcp_option(u8 **pkt, u8 *cfg, u8 type, u8 len, s32 src) {
    u8 *m;
    u8 *p;
    u8 *lenp;
    s16 left;

    left = len - 2;
    if (*pkt == 0) {
        *pkt = PP_alloc_mbuf_work(1);
        if (*pkt == 0) {
            return;
        }
    }
    m = *pkt;
    p = *(u8 **)m;
    p += *(u16 *)(m + 4);
    *p++ = type;
    lenp = p;
    *p++ = len;
    switch (type) {
    case 4:
    case 6:
    case 7:
    case 8:
        break;
    case 1:
        p = PP_put16(p, *(u16 *)(cfg + 2));
        left -= 2;
        break;
    case 2:
        p = PP_put32(p, *(u32 *)(cfg + 4));
        left -= 4;
        break;
    case 3:
        p = PP_put16(p, *(u16 *)(cfg + 8));
        left -= 2;
        if (*(u16 *)(cfg + 8) == 0xC223) {
            *lenp = 5;
            *p++ = cfg[0x14];
            if (len == 4) {
                len++;
            }
            left = 0;
        }
        if (*(u16 *)(cfg + 8) == 0xC023) {
            *lenp = 4;
            if (len == 5) {
                len--;
            }
            left = 0;
        }
        break;
    case 5:
        p = PP_put32(p, *(u32 *)(cfg + 0xC));
        left -= 4;
        break;
    }
    while (left-- > 0) {
        *p++ = PP_pullup((u8 **)src, &PP_tpp_c, 1) != 1 ? -1 : (s16)PP_tpp_c;
    }
    *(u16 *)(m + 4) += len;
}



s32 dolcp_auth(u8 *o, s16 kind) {
    if (kind == 0) {
        *(s16 *)(o + 4) |= 8;
        *(u16 *)(o + 0xC) = 0xC023;
    } else if (kind == 1) {
        *(s16 *)(o + 4) &= ~8;
        o[0x19] = 0;
    } else if (kind == 2) {
        *(s16 *)(o + 4) |= 8;
        *(u16 *)(o + 0xC) = 0xC223;
        o[0x18] = 5;
        o[0x19] = 0;
    } else if (kind == 4) {
        *(s16 *)(o + 4) |= 8;
        *(u16 *)(o + 0xC) = 0xC223;
        o[0x18] = 5;
        o[0x19] = 1;
    } else {
        return 1;
    }
    return 0;
}



void dolcp_acfc(void) {
    AT_PPP_MBUF_UnAssign(AT_PppMbufParam);
}
