/* AVE-TCP: ppp_md5 (m2c draft; see docs/avetcp.md).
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

/* MD5: pads to 56 bytes mod 64, adds the bit count, and writes the
 * 16-byte digest (little-endian words), then clears the context. */
void MD5Final(u8 *digest, u8 *ctx) {
    u8 bits[8];
    u32 index;
    u32 pad;

    bits[0] = FIELD(ctx, u32 *, 0x10);
    bits[1] = FIELD(ctx, u32 *, 0x10) >> 8;
    bits[2] = FIELD(ctx, u32 *, 0x10) >> 16;
    bits[3] = FIELD(ctx, u32 *, 0x10) >> 24;
    bits[4] = FIELD(ctx, u32 *, 0x14);
    bits[5] = FIELD(ctx, u32 *, 0x14) >> 8;
    bits[6] = FIELD(ctx, u32 *, 0x14) >> 16;
    bits[7] = FIELD(ctx, u32 *, 0x14) >> 24;
    index = (FIELD(ctx, u32 *, 0x10) >> 3) & 0x3F;
    pad = index < 0x38 ? 0x38 - index : 0x78 - index;
    MD5Update(ctx, (u8 *)lbl_800F5478, pad);
    MD5Update(ctx, bits, 8);
    digest[0] = FIELD(ctx, u32 *, 0);
    digest[1] = FIELD(ctx, u32 *, 0) >> 8;
    digest[2] = FIELD(ctx, u32 *, 0) >> 16;
    digest[3] = FIELD(ctx, u32 *, 0) >> 24;
    digest[4] = FIELD(ctx, u32 *, 4);
    digest[5] = FIELD(ctx, u32 *, 4) >> 8;
    digest[6] = FIELD(ctx, u32 *, 4) >> 16;
    digest[7] = FIELD(ctx, u32 *, 4) >> 24;
    digest[8] = FIELD(ctx, u32 *, 8);
    digest[9] = FIELD(ctx, u32 *, 8) >> 8;
    digest[10] = FIELD(ctx, u32 *, 8) >> 16;
    digest[11] = FIELD(ctx, u32 *, 8) >> 24;
    digest[12] = FIELD(ctx, u32 *, 0xC);
    digest[13] = FIELD(ctx, u32 *, 0xC) >> 8;
    digest[14] = FIELD(ctx, u32 *, 0xC) >> 16;
    digest[15] = FIELD(ctx, u32 *, 0xC) >> 24;
    AT_memset(ctx, 0, 0x58);
}



/* MD5: adds len bytes of input (the count at 0x10 in bits, the block
 * buffer at 0x18). */
void MD5Update(u8 *ctx, u8 *input, u32 len) {
    u32 i;
    u32 index;
    u32 part;

    index = (FIELD(ctx, u32 *, 0x10) >> 3) & 0x3F;
    if ((FIELD(ctx, u32 *, 0x10) += len << 3) < len << 3) {
        FIELD(ctx, u32 *, 0x14)++;
    }
    FIELD(ctx, u32 *, 0x14) += len >> 29;
    part = 0x40 - index;
    if (len >= part) {
        AT_memcpy(ctx + 0x18 + index, input, part);
        MD5Transform(ctx, (s32)(ctx + 0x18));
        for (i = part; i + 0x3F < len; i += 0x40) {
            MD5Transform(ctx, (s32)(input + i));
        }
        index = 0;
    } else {
        i = 0;
    }
    AT_memcpy(ctx + 0x18 + index, input + i, len - i);
}



void MD5Init(u8 *arg0) {
    FIELD(arg0, s32 *, 0x14) = 0;
    FIELD(arg0, s32 *, 0x10) = 0;
    FIELD(arg0, s32 *, 0) = 0x67452301;
    FIELD(arg0, s32 *, 4) = 0xEFCDAB89;
    FIELD(arg0, s32 *, 8) = 0x98BADCFE;
    FIELD(arg0, s32 *, 0xC) = 0x10325476;
}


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


/* MD5Transform: one 64-byte block into the state. */
void MD5Transform(u8 *arg0, s32 arg1) {
    u32 *state = (u32 *)arg0;
    u8 *block = (u8 *)arg1;
    u32 a = state[0], b = state[1], c = state[2], d = state[3], x[16];
    u32 i, j;

    for (i = 0, j = 0; j < 64; i++, j += 4) {
        x[i] = ((u32)block[j]) | (((u32)block[j + 1]) << 8) | (((u32)block[j + 2]) << 16) | (((u32)block[j + 3]) << 24);
    }

    MD5_FF(a, b, c, d, x[0], 7, 0xd76aa478);
    MD5_FF(d, a, b, c, x[1], 12, 0xe8c7b756);
    MD5_FF(c, d, a, b, x[2], 17, 0x242070db);
    MD5_FF(b, c, d, a, x[3], 22, 0xc1bdceee);
    MD5_FF(a, b, c, d, x[4], 7, 0xf57c0faf);
    MD5_FF(d, a, b, c, x[5], 12, 0x4787c62a);
    MD5_FF(c, d, a, b, x[6], 17, 0xa8304613);
    MD5_FF(b, c, d, a, x[7], 22, 0xfd469501);
    MD5_FF(a, b, c, d, x[8], 7, 0x698098d8);
    MD5_FF(d, a, b, c, x[9], 12, 0x8b44f7af);
    MD5_FF(c, d, a, b, x[10], 17, 0xffff5bb1);
    MD5_FF(b, c, d, a, x[11], 22, 0x895cd7be);
    MD5_FF(a, b, c, d, x[12], 7, 0x6b901122);
    MD5_FF(d, a, b, c, x[13], 12, 0xfd987193);
    MD5_FF(c, d, a, b, x[14], 17, 0xa679438e);
    MD5_FF(b, c, d, a, x[15], 22, 0x49b40821);

    MD5_GG(a, b, c, d, x[1], 5, 0xf61e2562);
    MD5_GG(d, a, b, c, x[6], 9, 0xc040b340);
    MD5_GG(c, d, a, b, x[11], 14, 0x265e5a51);
    MD5_GG(b, c, d, a, x[0], 20, 0xe9b6c7aa);
    MD5_GG(a, b, c, d, x[5], 5, 0xd62f105d);
    MD5_GG(d, a, b, c, x[10], 9, 0x2441453);
    MD5_GG(c, d, a, b, x[15], 14, 0xd8a1e681);
    MD5_GG(b, c, d, a, x[4], 20, 0xe7d3fbc8);
    MD5_GG(a, b, c, d, x[9], 5, 0x21e1cde6);
    MD5_GG(d, a, b, c, x[14], 9, 0xc33707d6);
    MD5_GG(c, d, a, b, x[3], 14, 0xf4d50d87);
    MD5_GG(b, c, d, a, x[8], 20, 0x455a14ed);
    MD5_GG(a, b, c, d, x[13], 5, 0xa9e3e905);
    MD5_GG(d, a, b, c, x[2], 9, 0xfcefa3f8);
    MD5_GG(c, d, a, b, x[7], 14, 0x676f02d9);
    MD5_GG(b, c, d, a, x[12], 20, 0x8d2a4c8a);

    MD5_HH(a, b, c, d, x[5], 4, 0xfffa3942);
    MD5_HH(d, a, b, c, x[8], 11, 0x8771f681);
    MD5_HH(c, d, a, b, x[11], 16, 0x6d9d6122);
    MD5_HH(b, c, d, a, x[14], 23, 0xfde5380c);
    MD5_HH(a, b, c, d, x[1], 4, 0xa4beea44);
    MD5_HH(d, a, b, c, x[4], 11, 0x4bdecfa9);
    MD5_HH(c, d, a, b, x[7], 16, 0xf6bb4b60);
    MD5_HH(b, c, d, a, x[10], 23, 0xbebfbc70);
    MD5_HH(a, b, c, d, x[13], 4, 0x289b7ec6);
    MD5_HH(d, a, b, c, x[0], 11, 0xeaa127fa);
    MD5_HH(c, d, a, b, x[3], 16, 0xd4ef3085);
    MD5_HH(b, c, d, a, x[6], 23, 0x4881d05);
    MD5_HH(a, b, c, d, x[9], 4, 0xd9d4d039);
    MD5_HH(d, a, b, c, x[12], 11, 0xe6db99e5);
    MD5_HH(c, d, a, b, x[15], 16, 0x1fa27cf8);
    MD5_HH(b, c, d, a, x[2], 23, 0xc4ac5665);

    MD5_II(a, b, c, d, x[0], 6, 0xf4292244);
    MD5_II(d, a, b, c, x[7], 10, 0x432aff97);
    MD5_II(c, d, a, b, x[14], 15, 0xab9423a7);
    MD5_II(b, c, d, a, x[5], 21, 0xfc93a039);
    MD5_II(a, b, c, d, x[12], 6, 0x655b59c3);
    MD5_II(d, a, b, c, x[3], 10, 0x8f0ccc92);
    MD5_II(c, d, a, b, x[10], 15, 0xffeff47d);
    MD5_II(b, c, d, a, x[1], 21, 0x85845dd1);
    MD5_II(a, b, c, d, x[8], 6, 0x6fa87e4f);
    MD5_II(d, a, b, c, x[15], 10, 0xfe2ce6e0);
    MD5_II(c, d, a, b, x[6], 15, 0xa3014314);
    MD5_II(b, c, d, a, x[13], 21, 0x4e0811a1);
    MD5_II(a, b, c, d, x[4], 6, 0xf7537e82);
    MD5_II(d, a, b, c, x[11], 10, 0xbd3af235);
    MD5_II(c, d, a, b, x[2], 15, 0x2ad7d2bb);
    MD5_II(b, c, d, a, x[9], 21, 0xeb86d391);

    state[0] += a;
    state[1] += b;
    state[2] += c;
    state[3] += d;
    AT_memset(x, 0, sizeof(x));
}
