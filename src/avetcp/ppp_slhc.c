/* AVE-TCP: ppp_slhc (m2c draft; see docs/avetcp.md).
 * NONMATCHING: m2c draft. */
#include "avetcp/avetcp.h"

/* still largely m2c output: fields are reached by offset */
#define FIELD(expr, type_ptr, offset) (((type_ptr)(expr))[(offset) / sizeof(*(type_ptr)0)])
#define FIELD_B(expr, type_ptr, offset) (*(type_ptr)((s8*)(expr) + (offset)))

extern s16 PPP_iptype;
extern s16 PPP_ComUsing;
extern s16 PPP_AuthErr;
extern s16 PPP_LastError;
extern s16 PPP_ConnectionStatus;
extern s32 ppp_open_mode;
extern u8 PP_fsm_no_check[];
extern u8 PP_fsm_no_action[];
extern u8 lbl_800F54B8[];
extern u8 lbl_800F54C8[];
extern u8 lbl_800F54E0[];
extern u8 lbl_800F54EC[];
extern u8 lbl_804A0820[];
extern u8 lbl_804A0CC0[];
extern u8 AT_PppPapParam[];
extern u8 lbl_804A1FE8[];
extern u8 lbl_804D8B90;
extern u8 lbl_804D9F38[4];

s32 AT_PPP_AUTH_GetPassword();
s32 AT_PPP_PAP_UnAssign();
s32 AT_PPP_PAP_Assign();
void AT_PPP_AUTH_SetMessageLen(u16 v);
s32 PP_Com_reflush();
s32 PP_ComReadedLen();
s32 PP_ComRead();
s32 PP_ComWrite();
s32 PP_ComOpen();
s32 AT_SignalSemaphore();
s32 AT_WaitSemaphore();
s32 AT_WaitTaskWithMiliSec();
s32 AT_strcmp();
u32 AT_strlen();
s16 PP_doipv6cp_compress();
s16 PP_doipv6cp_address();
s32 ppp_is_abort();
s16 PP_chap_monitor();
s32 PP_dochap_user(u8 *arg0, u8 *arg1, u8 *arg2);
s32 PP_doppp_active();
s32 PP_fsm_close();
s32 PP_fsm_down();
s32 PP_fsm_sendreq();
s32 PP_fsm_send();
s16 PP_ntohcnf();
s32 PP_ntohip();
s32 PP_htonip();
s16 PP_ipcp_monitor();
s16 PP_doipcp_compress();
s16 PP_doipcp_remote_dns2_address();
s16 PP_doipcp_remote_dns1_address();
s16 PP_doipcp_dns2_address();
s16 PP_doipcp_dns1_address();
s16 PP_doipcp_remote_address();
s16 PP_doipcp_address();
s16 PP_doipcp_open();
s16 PP_lcp_monitor();
s16 PP_dolcp_open();
s32 ppp_ready();
s16 PP_dqdata();
s8 ** PP_qdata();
s16 PP_pullup();
s32 PP_trim_mbuf();
s16 PP_len_p();
void * PP_alloc_mbuf_work();
s16 PP_TimerDriverInitialize();
s32 PP_timerproc();
s32 PP_set_timer();
s32 PP_stop_timer();
s32 PP_ntohtcp();
s32 PP_htontcp();
s32 pp_init();
s32 ppp_iostatus();

void AT_PPP_PAP_Term(void);
s32 AT_PPP_PAP_Init(void);
s16 PP_pap_monitor(struct PppFsmHead *fsm);
void PP_pap_init(u8 *arg0);
s32 PP_pap_remote(u8 *arg0);
void PP_pap_local(u8 *arg0);
void PP_pap_proc(u8 *arg0, s32 arg1);
s32 PP_dopap_user(u8 *arg0, u8 *arg1, u8 *arg2);
void PP_pap_down(u8 *arg0);
void pap_timeout(u8 *arg0);
s16 pap_request(u8 *arg0, u8 *arg1, u8 *arg2);
s16 pap_check(u8 *arg0, u8 *arg1, s32 arg2);
u8 *pap_makereq(u8 *arg0);
s32 PP_direct_pk_stat(void);
s32 PP_direct_pk_recv(u8 *arg0, u16 arg1);
s32 PP_direct_pk_send(s32 arg0, s32 arg1);
s32 PP_pkd_ppp_close(void);
s32 PP_pkd_ipcp_open(void);
s32 PP_pkd_ipv6cp_standby(s32 arg0, s32 arg1, s32 arg2);
s32 PP_pkd_ipcp_standby(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6);
s16 PP_pkd_chap_open(void);
s16 PP_pkd_pap_open(void);
s32 PP_pkd_lcp_open(u8 *arg0);
s16 set_com_port(s16 unused, s16 arg1, u8 *arg2);
s16 PP_slhc_remember();

/* The start of a PPP FSM (an LCP, PAP or IPCP state). */
typedef struct PppFsmHead {
    u8 mState;
    u8 unk1[7];
    s16 mFailed;   /* 0x8 */
    u8 unkA[2];
    u8 *mPeer;     /* 0xC */
} PppFsmHead;

typedef struct PppLinkCfg {
    s32 mMode;
    s32 mAuth;
    s32 mCompress;
    s32 m1C;
    s32 mAccm;
    s32 m24;
    s16 m28;
    s16 mFlag;
    s32 m2C;
    s32 m30;
    s32 m34;
    } PppLinkCfg;

/* A PPP option record (0x40 bytes, PP_ntohip fills it) and its state
 * (0x44 bytes, PP_ntohtcp), copied into the context's 0x8C-byte table entry. */
typedef struct { u8 d[0x16]; u8 mIdx; u8 e[0x40 - 0x17]; s32 align[0]; } PppOptRec;
typedef struct { s32 w[0x11]; } PppOptState;
typedef struct { u8 pad[8]; PppOptRec rec; PppOptState state; } PppOptEnt;
typedef struct {
    u8 pad0[4];
    PppOptEnt *mTable; /* 0x04 */
    u8 pad8;
    u8 mMax;           /* 0x09 */
    u8 padA[2];
    u8 mCur;           /* 0x0C */
    u8 mFlags;         /* 0x0D */
    u8 padE[0x28 - 0xE];
    s32 mCount;        /* 0x28 */
    u8 pad2C[4];
    s32 mRejects;      /* 0x30 */
} PppOptCtx2;

s16 PP_slhc_remember(PppOptCtx2 *ctx, s32 *arg1) {
    PppOptRec rec;
    PppOptState state;
    PppOptEnt *e;
    u8 idx;

    PP_ntohip(&rec);
    PP_ntohtcp(&state, arg1);
    idx = rec.mIdx;
    if (idx > ctx->mMax) {
        ctx->mRejects++;
        if (ctx == NULL) {
            return 0;
        }
        ctx->mFlags |= 1;
        return 0;
    }
    e = &ctx->mTable[idx];
    ctx->mCur = idx;
    ctx->mFlags &= ~1;
    rec.mIdx = 6;
    e->rec = rec;
    e->state = state;
    *arg1 = PP_htontcp(&state, *arg1, 0);
    *arg1 = PP_htonip(&rec, *arg1, 1);
    ctx->mCount++;
    return PP_len_p(*arg1);
}
