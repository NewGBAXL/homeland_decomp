/* AVE-TCP: ppp_api (m2c draft; see docs/avetcp.md).
 * NONMATCHING: m2c draft. */
#include "avetcp/avetcp.h"
#include "ppp_api.h"
#include "ppp_dial.h"
#include "ppp_lcp.h"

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

u8 PP_ppp_str[0x148];
u8 pppcb[0xd8];
s32 ppp_interval_time;
s32 ppp_open_mode;
s32 (*PPPConnectNotifyCall)(s32, s32);
s16 PPP_ConnectionStatus;
s16 PPP_OpenRequest;
s16 PPP_CloseRequest;
s16 PPP_Executing;
s16 PPP_LastError;
s16 PPP_AuthErr;
s16 PPP_ComUsing;
s16 PPP_iptype;
s16 PPP_pppoeFlag;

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

#define IPCP_GET8(cur) (PP_pullup((cur), &PP_tpp_c, 1) != 1 ? -1 : (s16)PP_tpp_c)
#define IPCP_GET16(cur) (PP_pullup((cur), PP_tpp_buf, 2) != 2 ? -1 : (u16)PP_get16(PP_tpp_buf))
#define IPCP_GET32(cur) (PP_pullup((cur), PP_tpp_buf, 4) != 4 ? 0 : PP_get32(PP_tpp_buf))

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
    s16 i;
    s32 m;
    u8 *len;

    if (*buf == 0) {
        *buf = PP_alloc_mbuf_work(0);
        if (*buf == 0) {
            return;
        }
    }
    len = lcp_option_length + 1;
    m = mask;
    for (i = 1; i < 0x20; i++, len++) {
        if (m & (1 << i)) {
            ipv6cp_option((u8 **)buf, (u8 *)maskp, OptCode(i), *len, 0);
        }
    }
}

s32 AT_GC_PPP_Dial(u8 *arg0) {
    u32 m;
    u32 n;
    u8 *q;
    u8 *buf;

    buf = *(u8 **)(AT_PppDialParam + 0x28);
    if (*(u8 **)(arg0 + 0x14) == 0) {
        return 1;
    }
    n = AT_strlen(*(u8 **)(arg0 + 0x14));
    if (*(s16 *)(arg0 + 0x8A) == 1 && *(u8 **)(arg0 + 0x94) != 0) {
        m = AT_strlen(*(u8 **)(arg0 + 0x94));
        if (m + n > 0x3B) {
            return 1;
        }
        AT_memcpy(buf, *(u8 **)(arg0 + 0x94), m);
        q = buf + m;
        AT_memcpy(q, *(u8 **)(arg0 + 0x14), n);
        q[n] = 0;
    } else {
        if (n > 0x3B) {
            return 1;
        }
        AT_memcpy(buf, *(u8 **)(arg0 + 0x14), n);
        buf[n] = 0;
    }
    if (PP_ComDial(*(u8 **)(AT_PppDialParam + 0x28), *(s16 *)(arg0 + 0x88)) < 0) {
        return 1;
    }
    return 0;
}
