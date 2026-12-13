/* AVE-TCP: ppp_misc (m2c draft; see docs/avetcp.md).
 * NONMATCHING: m2c draft. */
#include "avetcp/avetcp.h"

/* still largely m2c output: fields are reached by offset */
#define FIELD(expr, type_ptr, offset) (((type_ptr)(expr))[(offset) / sizeof(*(type_ptr)0)])
#define FIELD_B(expr, type_ptr, offset) (*(type_ptr)((s8*)(expr) + (offset)))

extern s16 lbl_804D8B50;
extern u8 lbl_800F5468[];
extern u8 lbl_800F5478[];
extern u8 lbl_804A0C90[];
extern u8 lbl_804D8B88;
extern u8 lbl_804D8B8C;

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

#define LCP_GET8(cur) (PP_pullup((cur), &lbl_804D8B8C, 1) != 1 ? -1 : (s16)lbl_804D8B8C)
#define LCP_GET16(cur) (PP_pullup((cur), &lbl_804D8B88, 2) != 2 ? -1 : (u16)PP_get16(&lbl_804D8B88))
#define LCP_GET32(cur) (PP_pullup((cur), &lbl_804D8B88, 4) != 4 ? 0 : PP_get32(&lbl_804D8B88))

typedef struct BufPiece {
    u8 *mData;
    u16 mLen;
} BufPiece;

typedef struct C760Buf { u8 *mData; u16 mLen; } C760Buf;

/* MD5 (RFC 1321), for CHAP: the round functions and steps. */
#define MD5_F(x, y, z) (((x) & (y)) | ((~x) & (z)))
#define MD5_G(x, y, z) (((x) & (z)) | ((y) & (~z)))
#define MD5_H(x, y, z) ((x) ^ (y) ^ (z))
#define MD5_I(x, y, z) ((y) ^ ((x) | (~z)))
#define MD5_ROL(x, n) (((x) << (n)) | ((x) >> (32 - (n))))
#define MD5_FF(a, b, c, d, x, s, ac) { (a) += MD5_F((b), (c), (d)) + (x) + (u32)(ac); (a) = MD5_ROL((a), (s)); (a) += (b); }
#define MD5_GG(a, b, c, d, x, s, ac) { (a) += MD5_G((b), (c), (d)) + (x) + (u32)(ac); (a) = MD5_ROL((a), (s)); (a) += (b); }
#define MD5_HH(a, b, c, d, x, s, ac) { (a) += MD5_H((b), (c), (d)) + (x) + (u32)(ac); (a) = MD5_ROL((a), (s)); (a) += (b); }
#define MD5_II(a, b, c, d, x, s, ac) { (a) += MD5_I((b), (c), (d)) + (x) + (u32)(ac); (a) = MD5_ROL((a), (s)); (a) += (b); }

/* Big-endian 16-bit read (each byte shifted into place one at a time). */
s32 PP_get16(u8 *p) {
    u16 v = *p++;
    v <<= 8;
    return v | *p;
}



/* Big-endian 32-bit read. */
s32 PP_get32(u8 *p) {
    u32 v = *p++;
    v <<= 8;
    v |= *p++;
    v <<= 8;
    v |= *p++;
    v <<= 8;
    return v | *p;
}



u8 *PP_put16(u8 *p, u16 v) {
    *p++ = v >> 8;
    *p++ = v;
    return p;
}



u8 *PP_put32(u8 *p, u32 v) {
    *p++ = v >> 24;
    *p++ = v >> 16;
    *p++ = v >> 8;
    *p++ = v;
    return p;
}
