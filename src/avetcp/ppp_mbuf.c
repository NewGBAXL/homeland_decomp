/* AVE-TCP: ppp_mbuf (m2c draft; see docs/avetcp.md).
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

s32 AT_PPP_MBUF_Init(void) {
    AT_PPP_MBUF_Assign(lbl_804A0C90);
    return 0;
}



s16 PP_dqdata(u8 *arg0, s32 arg1, u16 arg2) {
    s16 n;

    if (arg1 == 0) {
        return 0;
    }
    n = FIELD(arg0, u16 *, 4) < arg2 ? FIELD(arg0, u16 *, 4) : arg2;
    AT_memcpy((void*)(arg1), (const void*)(FIELD(arg0, s32 *, 0)), (u32) n);
    return n;
}



s32 *PP_qdata(s32 arg0, u16 arg1) {
    s32 *temp_r31;
    s32 *head;

    head = FIELD(lbl_804A0C90, s32 **, 0xC);
    *head = (s32) ((u8 *) head + ((FIELD(lbl_804A0C90, s32 *, 0) + 0x83) & 0xFFFFFFFC));
    temp_r31 = head;
    AT_memcpy((void *) FIELD(temp_r31, s32 *, 0), (const void *) arg0, arg1);
    FIELD(temp_r31, u16 *, 4) = arg1;
    return temp_r31;
}



u8 *PP_pushdown(u8 *arg0, s16 arg1) {
    if (arg0 != NULL) {
        if (*(s32 *)arg0 - (s32)(arg0 + 8) >= arg1) {
            *(s32 *)arg0 -= arg1;
            *(u16 *)(arg0 + 4) += arg1;
            return arg0;
        }
    }
    return NULL;
}


typedef struct BufPiece {
    u8 *mData;
    u16 mLen;
} BufPiece;


/* Reads len bytes from a list of pieces into dst (NULL: skip them); returns the count. */
s16 PP_pullup(u8 **arg0, u8 *arg1, u16 arg2) {
    BufPiece **list = (BufPiece **)arg0;
    u16 n;
    BufPiece *p;
    s16 total = 0;

    if (list == NULL) {
        return 0;
    }
    while (arg2 != 0 && (p = *list) != NULL) {
        n = (arg2 < p->mLen) ? arg2 : p->mLen;
        if (arg1 != NULL) {
            if ((s16)n == 1) {
                *arg1 = *p->mData;
            } else if ((s16)n > 1) {
                AT_memcpy(arg1, p->mData, (s16)n);
            }
            arg1 += (s16)n;
        }
        total += n;
        p->mData += (s16)n;
        arg2 -= n;
        p->mLen -= n;
        if (p->mLen == 0) {
            arg2 = 0;
        }
    }
    return total;
}


typedef struct C760Buf { u8 *mData; u16 mLen; } C760Buf;


void PP_trim_mbuf(u8 **arg0, u16 arg1) {
    C760Buf *temp_r5;

    if (arg0 != NULL) {
        temp_r5 = (C760Buf *) *arg0;
        if (temp_r5 != NULL) {
            if ((arg1 != 0) && (temp_r5->mLen >= arg1)) {
                temp_r5->mLen = arg1;
            }
        }
    }
}



u16 PP_len_p(u8 *arg0) {
    return FIELD(arg0, u16 *, 4);
}



u8 *PP_alloc_mbuf_work(u16 arg0) {
    u8 *temp_r5;

    temp_r5 = (u8 *) (FIELD(lbl_804A0C90, s32 *, 4) + (arg0 * FIELD(lbl_804A0C90, s16 *, 0xA) * 4));
    FIELD(temp_r5, s32 *, 0) = (s32) (temp_r5 + ((FIELD(lbl_804A0C90, s32 *, 0) + 0x83) & 0xFFFFFFFC));
    FIELD(temp_r5, s16 *, 4) = 0;
    return temp_r5;
}
