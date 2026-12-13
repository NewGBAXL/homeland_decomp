/* AVE-TCP: ppp (m2c draft; see docs/avetcp.md).
 * NONMATCHING: m2c draft. */
#include "avetcp/avetcp.h"

/* still largely m2c output: fields are reached by offset */
#define FIELD(expr, type_ptr, offset) (((type_ptr)(expr))[(offset) / sizeof(*(type_ptr)0)])
#define FIELD_B(expr, type_ptr, offset) (*(type_ptr)((s8*)(expr) + (offset)))

extern s16 PPP_pppoeFlag;
extern s16 PPP_iptype;
extern s16 PPP_ComUsing;
extern s16 PPP_AuthErr;
extern s16 PPP_LastError;
extern s16 PPP_Executing;
extern s16 PPP_CloseRequest;
extern s16 PPP_OpenRequest;
extern s16 PPP_ConnectionStatus;
extern s32 PPPConnectNotifyCall;
extern s32 ppp_open_mode;
extern s32 ppp_interval_time;
extern s32 lbl_804D8B78;
extern s32 PP_ConnectCarrier;
extern s32 PP_ConnectRate;
extern s32 lbl_804D9F10;
extern u16 lbl_804D8B72;
extern u16 lbl_804D9F14;
extern u8 ipcp_reject[];
extern u8 ipcp_nak[];
extern u8 ipcp_ack[];
extern u8 ipcp_request[];
extern u8 ipcp_makereq[];
extern u8 lbl_800F53E0[];
extern u8 lbl_800F53F0[];
extern u8 lbl_800F5408[];
extern u8 ipcp_default[];
extern u8 lbl_804A0748[];
extern u8 lbl_804A0820[];
extern u8 lbl_804A0968[];
extern u8 AT_PppChapParam[];
extern u8 AT_PppDlParam[];
extern u8 lbl_804A0B10[];
extern u8 lbl_804A0C90[];
extern void *lbl_804A1FE8[]; /* the PPP lock */
extern u8 AT_PppDialParam[];
extern u8 lbl_804D8B70;
extern u8 lbl_804D9F16;
extern u8 lbl_804D9F18[5];
extern u8 lbl_804D9F20[7];
extern u8 lbl_804D9F28[]; // "IPcp" (.sdata2)

s32 AT_PPP_AUTH_Term();
s32 AT_PPP_AUTH_Init();
s32 * AT_PPP_AUTH_GetPassword();
s32 AT_PPP_CHAP_UnAssign();
s32 AT_PPP_CHAP_Assign();
s32 AT_PPP_AUTH_SetMessageLen();
s32 AT_PPP_AUTH_MessageInit();
s32 AT_PPP_DL_UnAssign();
s32 AT_PPP_DL_Assign();
s32 AT_GC_SetPppCfgFlag();
s16 AT_GC_CheckPppCfgFlag();
s32 AT_PPP_RTOS_Term();
s32 AT_PPP_RTOS_Init();
s16 PP_ComPppoeStatus();
s16 PP_ComDialStatus();
s16 PP_ComMdmSetup();
s32 PP_ComMdmWaitToneMode(s32 arg0);
u16 PP_ComLineSence();
s32 PP_ComClose();
s32 AT_GetCurrentMiliSec();
s32 AT_GetCounter();
s32 AT_SignalSemaphore();
s32 AT_WaitSemaphore();
s32 AT_WaitTaskWithMiliSec();
s32 AT_strcpy();
u32 AT_strlen();
s32 AT_memcmp();
s32 AT_memset();
s16 PP_ipv6cp_monitor();
s16 AT_GC_PPP_Dial();
s16 PP_lcp_monitor();
s32 ppp_ready();
s32 dolcp_acfc();
s32 AT_PPP_MBUF_Init();
s32 PP_dqdata();
s32 PP_qdata();
u8 ** PP_pushdown();
s16 PP_pullup();
s32 PP_trim_mbuf();
s32 PP_len_p(u8 *arg0);
void * PP_alloc_mbuf_work();
s32 MD5Final();
s32 MD5Update();
s32 MD5Init();
s16 PP_get16();
s32 PP_put16();
s32 PP_put32();
s32 AT_PPP_PAP_Term();
s32 AT_PPP_PAP_Init();
s32 PP_pkd_ppp_close();
s16 PP_pkd_ipcp_open();
s32 PP_pkd_ipv6cp_standby();
s32 PP_pkd_ipcp_standby();
s16 PP_pkd_chap_open();
s16 PP_pkd_pap_open();
s16 PP_pkd_lcp_open();
s16 set_com_port();
s32 PP_slhc_free();
s32 PP_slhc_init(s16 mine, s16 his);
s32 AT_PPP_TASK_Term();
s32 AT_PPP_TASK_Init();
s16 PP_TimerDriverInitialize();
s32 PP_timerproc();
s32 PP_set_timer();
s32 PP_stop_timer();
s32 PP_start_timer();
s32 pp_init();
s32 ppp_send();
s32 ppp_output();
s16 getrevbufflen();
s32 copyrevbufftoflat();
s32 dl_del();
s16 dl_add();
s32 dixif_get_macaddress();
s32 AT_PPP_DIAL_Term();
s32 AT_PPP_DIAL_Init();
s32 PP_GoScript();

s32 ppp_term(void);
s16 ppp_init(void);
u8 *ppp_get_modem_property(void);
u8 *AT_ReadDebugBuffer(u32 arg0);
void ppp_stat(u8 *stat);
s32 ppp_stop(u8 *arg0);
s32 ppp_start(u8 *arg0);
s32 AT_PPP_Stat(u8 *arg0);
s16 AT_PPP_Start(u8 *arg0);
s32 ppp_is_abort(void);
s32 ppp_close_sub(void);
s32 ppp_open_sub(void);
void AT_PPP_CHAP_Term(void);
s32 AT_PPP_CHAP_Init(void);
s32 PP_chap_monitor(struct PppFsmHead *fsm);
void PP_chap_init(u8 *arg0);
s32 PP_chap_remote(u8 *arg0);
s32 PP_chap_local(u8 *arg0);
void PP_chap_proc(u8 *arg0, s32 arg1);
s32 PP_dochap_user(u8 *arg0, u8 *arg1, u8 *arg2);
void PP_chap_down(u8 *arg0);
void chap_timeout(u8 *arg0);
s32 chap_check(u8 *arg0, u8 *arg1, u8 *arg2);
void chap_req_challenge(u8 *arg0, u8 *arg1, u8 *arg2);
u8 *chap_makereq(u8 *arg0);
s32 PP_doppp_active(u8 *arg0);
void AT_PPP_DL_Term(void);
s16 AT_PPP_DL_Init(void);
s32 AT_PPP_RawSend(s16 arg0, s32 arg1, s32 arg2, s32 arg3);
s32 AT_PPP_Send(s16 arg0, s32 arg1, s32 arg2);
typedef struct PppBufPool {
    u8 pad[0xC];
    s16 *mUsed;
    u32 mBase;
    s16 mSize;
    s16 mCount;
} PppBufPool;

s32 AT_PPP_FreeBuff(s16 arg0, u32 arg1);
s32 AT_PPP_Ctl_MultiCast(s16 arg0);
s32 AT_PPP_Ctl_UniCast(s16 arg0);
s32 AT_PPP_Get_MacAddress(s16 arg0);
s32 AT_PPP_Get_MacAddressLen(s16 arg0);
s16 AT_PPP_Get_MTU(s16 arg0);
s32 AT_PPP_Close(s16 arg0);
s16 AT_PPP_Open(s16 arg0, s16 arg1);
s32 AT_PPP_GetEUI64(s16 arg0, u8 *arg1);
void PP_fsm_init(u8 *arg0);
void PP_fsm_close(u8 *arg0, s32 unused1);
void PP_fsm_down(u8 *arg0);
void PP_fsm_start(u8 *arg0);
void PP_fsm_timeout(u8 *arg0);
void PP_fsm_proc(u8 *arg0, u8 **arg1);
void PP_fsm_reset(u8 *arg0);
s32 PP_fsm_sendreq(u8 *arg0);
s32 PP_fsm_send(u8 *fsm, u8 code, u8 id, u8 *buf);
void PP_fsm_timer(s32 arg0);
s32 PP_fsm_no_check(void);
void PP_fsm_no_action(void);
s32 PP_ntohopt(u8 *arg0, s32 arg1);
s16 PP_ntohcnf(u8 *arg0, s32 arg1);
u16 PP_cksum(u8 *p, u8 *pkt, u16 len);
s32 PP_ChksumMbuf(s32 arg0, u8 *arg1, u16 arg2);
u32 PP_ntohip(u8 *arg0, u8 **arg1);
u8 **PP_htonip(u8 *arg0, s32 arg1, u16 arg2);
s32 PP_ipcp_monitor(u8 *arg0);
void PP_ipcp_init(u8 *arg0);

typedef struct PppOptTmpl {
    u32 w[9];
} PppOptTmpl;

typedef struct PppOptSet {
    s16 mCount;
    PppOptTmpl mWant;
    PppOptTmpl mAllow;
} PppOptSet;

// IPCP's FSM definition (lbl_804A0B10): name, protocol, timers, callbacks, option sets.
typedef struct PppFsmDef {
    void *mName;
    s16 mProto;
    s16 mMaxCode;
    s8 m8;
    s8 m9;
    s8 mA;
    s8 mB;
    s32 mTimeout;
    void *mFuncs[11];
    PppOptSet mLocal;
    PppOptSet mPeer;
} PppFsmDef;
s32 PP_doipcp_compress(s16 arg0, u8 *arg1);
s32 PP_doipcp_remote_dns2_address(u8 *arg0, s32 arg1);
s32 PP_doipcp_remote_dns1_address(u8 *arg0, s32 arg1);
s32 PP_doipcp_dns2_address(u8 *arg0, s32 arg1);
s32 PP_doipcp_dns1_address(u8 *arg0, s32 arg1);
s32 PP_doipcp_remote_address(u8 *arg0, s32 arg1);
s32 PP_doipcp_address(u8 *arg0, s32 arg1);
s32 PP_doipcp_open(u8 *arg0);
void ipcp_free(u8 *arg0);
void ipcp_starting(u8 *arg0);
/* LCP's options on a link (at the FSM's 0x30): what each side wants and
 * what was agreed (0x24 bytes each), and then the link's ACCM state. */
typedef struct PppLcpOpts {
    s16 mFlags;
    u8 unk2[2];
    u32 m4;
    u32 m8;
    u8 unkC[2];
    s16 mE;
    u8 unk10[0x14];
} PppLcpOpts;

typedef struct PppLcpSide {
    s16 mFlags;
    u8 unk2[2];
    PppLcpOpts mWant;
    PppLcpOpts mGot;
} PppLcpSide;

typedef struct PppLcpLink {
    PppLcpSide mLocal;
    PppLcpSide mPeer;
    s32 m98;
} PppLcpLink;

void ipcp_opening(u8 *arg0);
void ipcp_closing(u8 *arg0);
void ipcp_stopping(s32 arg0);
void ipcp_reset(u8 *arg0);

/* The PPP configuration block: its status callback. */
typedef struct PppCb {
    /* 0x00 */ u16 mFlags; /* 2, 4: see the callers */
    /* 0x02 */ s16 m02;
    /* 0x04 */ u8 unk04[0x8];
    /* 0x0C */ s32 m0C;
    /* 0x10 */ s32 m10;
    /* 0x14 */ u8 unk14[0x4];
    /* 0x18 */ s32 (*mReport)(s16 status, s32 arg);
    /* 0x1C */ s16 m1C;
    /* 0x1E */ s16 m1E;
    /* 0x20 */ s16 m20;
    /* 0x22 */ u8 unk22[0x46];
    /* 0x68 */ s32 m68;
    /* 0x6C */ s32 m6C;
    /* 0x70 */ s32 m70;
    /* 0x74 */ s32 m74;
    /* 0x78 */ s32 m78;
    /* 0x7C */ u8 unk7C[0xE];
    /* 0x8A */ s16 m8A;
    /* 0x8C */ s16 m8C;
    /* 0x8E */ u8 unk8E[0xA];
    /* 0x98 */ u16 m98;
    /* 0x9A */ u16 m9A;
    /* 0x9C */ s32 m9C;
    /* 0xA0 */ u16 mA0;
    /* 0xA2 */ u16 mA2;
    /* 0xA4 */ s16 mA4;
    /* 0xA6 */ u8 unkA6[0x2];
    /* 0xA8 */ s32 mA8;
    /* 0xAC */ s32 mAC;
    /* 0xB0 */ s32 mB0;
    /* 0xB4 */ s32 mB4;
    /* 0xB8 */ s32 mB8;
    /* 0xBC */ s32 mBC;
    /* 0xC0 */ u8 unkC0[0x4C];
    /* 0x10C */ u8 *m10C;
} PppCb;

void AT_PPP_CHAP_Term(void) {
    AT_PPP_CHAP_UnAssign(AT_PppChapParam);
}



s32 AT_PPP_CHAP_Init(void) {
    AT_PPP_CHAP_Assign(AT_PppChapParam);
    return 0;
}


/* The start of a PPP FSM (an LCP, PAP or IPCP state). */
typedef struct PppFsmHead {
    u8 mState;
    u8 unk1[7];
    s16 mFailed;   /* 0x8 */
    u8 unkA[2];
    u8 *mPeer;     /* 0xC */
} PppFsmHead;


/* Brings up CHAP when the flags ask for it (sending the challenge) and
 * waits for it to open, polling the link with the lock let go. */
s32 PP_chap_monitor(PppFsmHead *fsm) {
    u8 *peer = fsm->mPeer;

    if (ppp_open_mode & 2) {
        PP_fsm_timer((s32)fsm);
        PP_fsm_send((u8 *)fsm, 1, 0, chap_makereq((u8 *)fsm));
    }
    fsm->mFailed = 0;
    while (fsm->mState != 5) {
        if (ppp_is_abort() != 0 || fsm->mFailed != 0 || *peer == 4) {
            fsm->mFailed = 0;
            if (PPP_AuthErr != 0) {
                PPP_LastError = 6;
            } else {
                PPP_LastError = 5;
            }
            PPP_ConnectionStatus = 8;
            return -0x11;
        }
        if (lbl_804A0820[4] != 5) {
            return -0x12;
        }
        AT_SignalSemaphore(lbl_804A1FE8[0]);
        AT_WaitTaskWithMiliSec(0x64);
        PP_timerproc();
        AT_WaitSemaphore(lbl_804A1FE8[0]);
    }
    fsm->mFailed = 0;
    return 0;
}



void PP_chap_init(u8 *arg0) {
    u8 *g;
    u8 *fsm;
    u8 *timer;

    g = lbl_804A0968;
    fsm = arg0 + 0xA0;
    if (FIELD(arg0, u32 *, 0xD0) != 0) {
        return;
    }
    ((PppFsmDef *)(g + 0x114))->mName = (void *)lbl_804D9F18;
    *(u16 *)&((PppFsmDef *)(g + 0x114))->mProto = 0xC223;
    ((PppFsmDef *)(g + 0x114))->mMaxCode = 0x70;
    ((PppFsmDef *)(g + 0x114))->m8 = 3;
    ((PppFsmDef *)(g + 0x114))->mB = 0;
    ((PppFsmDef *)(g + 0x114))->m9 = g[0x18C];
    ((PppFsmDef *)(g + 0x114))->mA = g[0x18D];
    ((PppFsmDef *)(g + 0x114))->mTimeout = *(u16 *)(g + 0x18E) * 1000;
    ((PppFsmDef *)(g + 0x114))->mFuncs[0] = (void *)PP_fsm_no_action;
    ((PppFsmDef *)(g + 0x114))->mFuncs[1] = (void *)PP_fsm_no_action;
    ((PppFsmDef *)(g + 0x114))->mFuncs[2] = (void *)PP_fsm_no_action;
    ((PppFsmDef *)(g + 0x114))->mFuncs[3] = (void *)PP_fsm_no_action;
    ((PppFsmDef *)(g + 0x114))->mFuncs[4] = (void *)PP_fsm_no_action;
    ((PppFsmDef *)(g + 0x114))->mFuncs[5] = (void *)PP_fsm_no_action;
    ((PppFsmDef *)(g + 0x114))->mFuncs[6] = (void *)chap_makereq;
    ((PppFsmDef *)(g + 0x114))->mFuncs[7] = (void *)PP_fsm_no_check;
    ((PppFsmDef *)(g + 0x114))->mFuncs[8] = (void *)PP_fsm_no_check;
    ((PppFsmDef *)(g + 0x114))->mFuncs[9] = (void *)PP_fsm_no_check;
    ((PppFsmDef *)(g + 0x114))->mFuncs[10] = (void *)PP_fsm_no_check;
    timer = fsm + 0x10;
    FIELD(fsm, u8 **, 0xC) = arg0;
    FIELD(fsm, PppFsmDef **, 0x2C) = (PppFsmDef *)(g + 0x114);
    FIELD(fsm, u8 **, 0x30) = g + 0x100;
    fsm[4] = FIELD(fsm, PppFsmDef **, 0x2C)->m9;
    fsm[7] = FIELD(fsm, PppFsmDef **, 0x2C)->mA;
    fsm[5] = FIELD(fsm, PppFsmDef **, 0x2C)->mB;
    fsm[0] = 0;
    fsm[3] = fsm[4];
    fsm[6] = fsm[7];
    FIELD(fsm, void **, 0x20) = (void *)chap_timeout;
    FIELD(fsm, u8 **, 0x24) = fsm;
    PP_set_timer(timer, FIELD(fsm, PppFsmDef **, 0x2C)->mTimeout);
}



s32 PP_chap_remote(u8 *arg0) {
    FIELD(arg0, s8 *, 0xA0) = 2;
    FIELD(arg0, u8 *, 0xA2) |= 0x20;
    FIELD(arg0, u8 *, 2) |= 0x20;
    return 0;
}



s32 PP_chap_local(u8 *arg0) {
    u8 *p = arg0 + 0xA0;

    p[0] = 1;
    arg0[0xA2] |= 0x10;
    arg0[2] |= 0x10;
    p[3] = p[4];
    return 0;
}



void PP_chap_proc(u8 *arg0, s32 arg1) {
    s16 sp12;
    u8 sp10;
    s32 spC;
    s16 var_r5;
    s16 var_r5_2;
    u8 temp_r0;
    u8 temp_r0_2;
    u8 temp_r0_3;
    u8 *temp_r30;
    u8 *temp_r30_2;
    u8 *temp_r30_3;
    u8 *temp_r30_4;

    spC = arg1;
    if (PP_ntohcnf((u8 *)((u8*)&sp10), (s32)((u8*)&spC)) != -1) {
        sp12 -= 4;
        PP_trim_mbuf(&spC, (u16) sp12);
        switch ((s32) sp10) {                       /* irregular */
        case 1:
            chap_req_challenge((u8 *)(arg0), (u8 *)((u8*)&sp10), (u8 *)(spC));
            return;
        case 2:
            if (chap_check((u8 *)(arg0), (u8 *)((u8*)&sp10), (u8 *)(spC)) == 0) {
                if (ppp_open_mode & 2) {
                    temp_r30 = FIELD(arg0, u8 **, 0xC);
                    PP_stop_timer(arg0 + 0x10);
                    temp_r0 = FIELD(arg0, u8 *, 2) & 0xFFFFFFEF;
                    FIELD(arg0, u8 *, 2) = temp_r0;
                    if (!(temp_r0 & 0x10)) {
                        FIELD(arg0, s8 *, 0) = 5;
                    }
                    FIELD(temp_r30, u8 *, 2) &= 0xFFFFFFEF;
                    FIELD(temp_r30, u8 *, 2) &= 0xFFFFFFDF;
                    ppp_ready(temp_r30);
                    return;
                }
                temp_r30_2 = FIELD(arg0, u8 **, 0xC);
                PP_stop_timer(arg0 + 0x10);
                temp_r0_2 = FIELD(arg0, u8 *, 2) & 0xFFFFFFDF;
                FIELD(arg0, u8 *, 2) = temp_r0_2;
                if (!(temp_r0_2 & 0x10)) {
                    FIELD(arg0, s8 *, 0) = 5;
                }
                FIELD(temp_r30_2, u8 *, 2) &= 0xFFFFFFDF;
                ppp_ready(temp_r30_2);
                return;
            }
            break;
        case 3:
            if ((var_r5 = FIELD(lbl_804A0968, s16 *, 0x18A)) < sp12) {

            } else {
                var_r5 = sp12;
            }
            PP_dqdata(spC, FIELD(lbl_804A0968, s32 *, 0x174), var_r5);
            AT_PPP_AUTH_SetMessageLen();
            PP_stop_timer(arg0 + 0x10);
            temp_r30_3 = FIELD(arg0, u8 **, 0xC);
            PP_stop_timer(arg0 + 0x10);
            temp_r0_3 = FIELD(arg0, u8 *, 2) & 0xFFFFFFEF;
            FIELD(arg0, u8 *, 2) = temp_r0_3;
            if (!(temp_r0_3 & 0x10)) {
                FIELD(arg0, s8 *, 0) = 5;
            }
            FIELD(temp_r30_3, u8 *, 2) &= 0xFFFFFFEF;
            FIELD(temp_r30_3, u8 *, 2) &= 0xFFFFFFDF;
            ppp_ready(temp_r30_3);
            return;
        case 4:
            var_r5_2 = FIELD(lbl_804A0968, s16 *, 0x18A);
            if (var_r5_2 < sp12) {

            } else {
                var_r5_2 = sp12;
            }
            PP_dqdata(spC, FIELD(lbl_804A0968, s32 *, 0x174), var_r5_2);
            AT_PPP_AUTH_SetMessageLen();
            PP_stop_timer(arg0 + 0x10);
            temp_r30_4 = FIELD(arg0, u8 **, 0xC);
            PP_fsm_close(temp_r30_4 + 0xA0, arg1 /* arity */);
            PP_fsm_close(temp_r30_4 + 4, arg1 /* arity */);
            FIELD(arg0, s16 *, 8) = 1;
            PPP_AuthErr = 1;
            break;
        }
    }
}



s32 PP_dochap_user(u8 *arg0, u8 *arg1, u8 *arg2) {
    u8 *buf = lbl_804A0968;
    u8 *temp_r30;

    temp_r30 = FIELD(arg2, u8 **, 0x30);
    if (AT_strlen(arg0) >= 0x80U) {
        FIELD(arg0, s8 *, 0x7F) = 0;
    }
    if (AT_strlen(arg1) >= 0x80U) {
        FIELD(arg1, s8 *, 0x7F) = 0;
    }
    AT_strcpy(buf, arg0);
    AT_strcpy(buf + 0x80, arg1);
    FIELD(temp_r30, u8 **, 0) = buf;
    FIELD(temp_r30, u8 **, 4) = buf + 0x80;
    return 0;
}



void PP_chap_down(u8 *arg0) {
    if ((u32) FIELD(arg0, u32 *, 0x30) != 0U) {
        FIELD(arg0, s8 *, 2) = 0;
        PP_stop_timer(arg0 + 0x10);
        FIELD(arg0, s8 *, 0) = 0;
    }
}



void chap_timeout(u8 *arg0) {
    s32 temp_r30_2;
    s32 temp_r30_3;
    u8 *temp_r30;

    temp_r30 = FIELD(arg0, u8 **, 0x30);
    if ((s16) FIELD(temp_r30, s16 *, 0xC) != 0) {
        if ((u8) FIELD(arg0, u8 *, 3) != 0) {
            FIELD(temp_r30, void **, 8) = (void *)lbl_800F53E0;
            PP_fsm_sendreq(arg0);
            return;
        }
        FIELD(temp_r30, void **, 8) = (void *)lbl_800F53F0;
        temp_r30_2 = FIELD(arg0, s32 *, 0xC);
        PP_fsm_close((u8 *)(temp_r30_2 + 0xA0), 0);
        PP_fsm_close((u8 *)(temp_r30_2 + 4), 0);
        FIELD(arg0, s16 *, 8) = 1;
        return;
    }
    if ((u8) FIELD(arg0, u8 *, 3) != 0) {
        PP_fsm_send((u8 *)(arg0), (u8)(2), (u8)(FIELD(temp_r30, u8 *, 0xE)), (u8 *)(PP_qdata(FIELD(AT_PppChapParam, s32 *, 0x1C), FIELD(temp_r30, u16 *, 0x10))));
        PP_start_timer(arg0 + 0x10);
        FIELD(arg0, u8 *, 3) -= 1;
        return;
    }
    temp_r30_3 = FIELD(arg0, s32 *, 0xC);
    PP_fsm_close((u8 *)(temp_r30_3 + 0xA0), 0);
    PP_fsm_close((u8 *)(temp_r30_3 + 4), 0);
    FIELD(arg0, s16 *, 8) = 1;
}



s32 chap_check(u8 *arg0, u8 *arg1, u8 *arg2) {
    s32 sp14;
    u8 *sp10;
    s32 *var_r23_2;
    s16 temp_r28;
    s16 var_r0;
    s16 var_r22_3;
    s16 var_r3_2;
    s32 var_r21_2;
    s32 var_r22;
    s32 var_r23;
    s32 var_r3;
    s32 var_r3_3;
    s32 var_r4;
    s32 var_r4_2;
    u8 *temp_r3;
    u8 *temp_r3_2;
    u8 *var_r21;
    u8 *var_r22_2;
    u8 *var_r25;
    u8 *var_r26;
    u8 var_r0_2;
    u8 var_r0_3;
    u8 var_r22_4;
    u8 *temp_r27;

    var_r26 = NULL;
    var_r25 = NULL;
    var_r23_2 = NULL;
    sp10 = arg2;
    temp_r27 = FIELD(arg0, u8 **, 0x30);
    if ((u8) FIELD(arg1, u8 *, 1) != (u8) FIELD(arg0, u8 *, 1)) {
        return -1;
    }
    temp_r28 = FIELD(arg1, s16 *, 2);
    if (PP_pullup(&sp10, &lbl_804D8B70, 1) != 1) {
        var_r0 = -1;
    } else {
        var_r0 = (s16) lbl_804D8B70;
    }
    if (var_r0 != -1) {
        var_r25 = FIELD(lbl_804A0968, u8 **, 0x160);
        var_r22 = 0;
        var_r21 = var_r25;
loop_19:
        if (var_r22 < var_r0) {
            var_r4 = 0;
            var_r3 = 0;
            if ((&sp10 != NULL) && (sp10 != NULL)) {
                var_r3 = 1;
            }
            if ((var_r3 != 0) && ((u16) FIELD(sp10, u16 *, 4) > 1U)) {
                var_r4 = 1;
            }
            if (var_r4 != 0) {
                FIELD(sp10, u16 *, 4) -= 1;
                temp_r3 = FIELD(sp10, u8 **, 0);
                FIELD(sp10, u8 **, 0) = (u8 *) (temp_r3 + 1);
                var_r0_2 = *temp_r3;
            } else if (PP_pullup(&sp10, &lbl_804D8B70, 1) != 1) {
                var_r0_2 = -1U;
            } else {
                var_r0_2 = (u8) (s16) lbl_804D8B70;
            }
            *var_r21 = var_r0_2;
            var_r21 += 1;
            var_r22 += 1;
            goto loop_19;
        }
    }
    var_r3_2 = (temp_r28 - var_r0) - 1;
    if (var_r3_2 < 0) {
        var_r3_2 = 0;
    }
    if (var_r3_2 >= 0x80) {
        var_r3_2 = 0x7F;
    }
    if (var_r3_2 != 0) {
        var_r26 = FIELD(lbl_804A0968, u8 **, 0x154);
        var_r21_2 = 0;
        var_r22_2 = var_r26;
loop_38:
        if (var_r21_2 < var_r3_2) {
            var_r4_2 = 0;
            var_r3_3 = 0;
            if ((&sp10 != NULL) && (sp10 != NULL)) {
                var_r3_3 = 1;
            }
            if ((var_r3_3 != 0) && ((u16) FIELD(sp10, u16 *, 4) > 1U)) {
                var_r4_2 = 1;
            }
            if (var_r4_2 != 0) {
                FIELD(sp10, u16 *, 4) -= 1;
                temp_r3_2 = FIELD(sp10, u8 **, 0);
                FIELD(sp10, u8 **, 0) = (u8 *) (temp_r3_2 + 1);
                var_r0_3 = *temp_r3_2;
            } else if (PP_pullup(&sp10, &lbl_804D8B70, 1) != 1) {
                var_r0_3 = -1U;
            } else {
                var_r0_3 = (u8) (s16) lbl_804D8B70;
            }
            *var_r22_2 = var_r0_3;
            var_r22_2 += 1;
            var_r21_2 += 1;
            goto loop_38;
        }
        *var_r22_2 = 0;
    }
    if (ppp_open_mode & 2) {
        var_r23_2 = AT_PPP_AUTH_GetPassword(var_r26);
        if (var_r23_2 == NULL) {
            AT_strcpy(FIELD(lbl_804A0968, s32 **, 0x170), lbl_804D9F20);
            PP_fsm_send((u8 *)(arg0), (u8)(4U), (u8)(FIELD(arg1, u8 *, 1)), (u8 *)(PP_qdata(FIELD(lbl_804A0968, s32 **, 0x170), AT_strlen(FIELD(lbl_804A0968, s32 **, 0x170)))));
            return -1;
        }
    }
    *FIELD(lbl_804A0968, u8 **, 0x168) = FIELD(arg1, u8 *, 1);
    if (ppp_open_mode & 2) {
        AT_strcpy(FIELD(lbl_804A0968, u8 **, 0x168) + 1, var_r23_2);
    } else {
        AT_strcpy(FIELD(lbl_804A0968, u8 **, 0x168) + 1, FIELD(temp_r27, s32 **, 4));
    }
    if (ppp_open_mode & 2) {
        var_r22_3 = AT_strlen(var_r23_2);
    } else {
        var_r22_3 = AT_strlen(FIELD(temp_r27, s32 **, 4));
    }
    MD5Init(&sp14);
    MD5Update(&sp14, FIELD(lbl_804A0968, u8 **, 0x168), var_r22_3 + 1);
    MD5Update(&sp14, FIELD(lbl_804A0968, s32 *, 0x158) + 1, lbl_804D8B72);
    MD5Final(FIELD(lbl_804A0968, s32 **, 0x170), &sp14);
    if (AT_memcmp(FIELD(lbl_804A0968, s32 **, 0x170), var_r25, 0x10) == 0) {
        AT_strcpy(FIELD(lbl_804A0968, s32 **, 0x170), lbl_800F5408);
        var_r22_4 = 3;
        var_r23 = 0;
    } else if (ppp_open_mode & 2) {
        AT_strcpy(FIELD(lbl_804A0968, s32 **, 0x170), lbl_804D9F20);
        var_r22_4 = 4;
        var_r23 = -1;
    } else {
        AT_strcpy(FIELD(lbl_804A0968, s32 **, 0x170), lbl_800F5408);
        var_r22_4 = 3;
        var_r23 = 0;
    }
    PP_fsm_send((u8 *)(arg0), (u8)(var_r22_4), (u8)(FIELD(arg1, u8 *, 1)), (u8 *)(PP_qdata(FIELD(lbl_804A0968, s32 **, 0x170), AT_strlen(FIELD(lbl_804A0968, s32 **, 0x170)))));
    return var_r23;
}



void chap_req_challenge(u8 *arg0, u8 *arg1, u8 *arg2) {
    s32 sp14;
    u8 *sp10;
    s16 temp_r30;
    s16 var_r0;
    s32 temp_r23;
    s32 temp_r30_2;
    s32 var_r24_2;
    s32 var_r25;
    s32 var_r3;
    s32 var_r3_2;
    s32 var_r4;
    s32 var_r4_2;
    u16 temp_r22;
    u16 temp_r22_2;
    u16 var_r0_3;
    u8 *temp_r3;
    u8 *temp_r3_2;
    u8 *var_r24;
    u8 *var_r25_2;
    u8 *var_r27;
    u8 temp_r3_3;
    u8 var_r0_2;
    u8 var_r0_4;
    u8 *temp_r28;

    var_r27 = NULL;
    sp10 = arg2;
    temp_r30 = FIELD(arg1, s16 *, 2);
    temp_r28 = FIELD(arg0, u8 **, 0x30);
    if (PP_pullup(&sp10, &lbl_804D8B70, 1) != 1) {
        var_r0 = -1;
    } else {
        var_r0 = (s16) lbl_804D8B70;
    }
    if (var_r0 != -1) {
        var_r27 = FIELD(lbl_804A0968, u8 **, 0x15C);
        var_r25 = 0;
        var_r24 = var_r27;
loop_17:
        if (var_r25 < var_r0) {
            var_r4 = 0;
            var_r3 = 0;
            if ((&sp10 != NULL) && (sp10 != NULL)) {
                var_r3 = 1;
            }
            if ((var_r3 != 0) && ((u16) FIELD(sp10, u16 *, 4) > 1U)) {
                var_r4 = 1;
            }
            if (var_r4 != 0) {
                FIELD(sp10, u16 *, 4) -= 1;
                temp_r3 = FIELD(sp10, u8 **, 0);
                FIELD(sp10, u8 **, 0) = (u8 *) (temp_r3 + 1);
                var_r0_2 = *temp_r3;
            } else if (PP_pullup(&sp10, &lbl_804D8B70, 1) != 1) {
                var_r0_2 = -1U;
            } else {
                var_r0_2 = (u8) (s16) lbl_804D8B70;
            }
            *var_r24 = var_r0_2;
            var_r24 += 1;
            var_r25 += 1;
            goto loop_17;
        }
    }
    var_r0_3 = (temp_r30 - var_r0) - 1;
    if (var_r0_3 >= 0x80U) {
        var_r0_3 = 0x7F;
    }
    if (var_r0_3 != 0) {
        var_r25_2 = FIELD(lbl_804A0968, u8 **, 0x150);
        var_r24_2 = 0;
loop_34:
        if (var_r24_2 < (s32) var_r0_3) {
            var_r4_2 = 0;
            var_r3_2 = 0;
            if ((&sp10 != NULL) && (sp10 != NULL)) {
                var_r3_2 = 1;
            }
            if ((var_r3_2 != 0) && ((u16) FIELD(sp10, u16 *, 4) > 1U)) {
                var_r4_2 = 1;
            }
            if (var_r4_2 != 0) {
                FIELD(sp10, u16 *, 4) -= 1;
                temp_r3_2 = FIELD(sp10, u8 **, 0);
                FIELD(sp10, u8 **, 0) = (u8 *) (temp_r3_2 + 1);
                var_r0_4 = *temp_r3_2;
            } else if (PP_pullup(&sp10, &lbl_804D8B70, 1) != 1) {
                var_r0_4 = -1U;
            } else {
                var_r0_4 = (u8) (s16) lbl_804D8B70;
            }
            *var_r25_2 = var_r0_4;
            var_r25_2 += 1;
            var_r24_2 += 1;
            goto loop_34;
        }
        *var_r25_2 = 0;
    }
    *FIELD(lbl_804A0968, u8 **, 0x164) = FIELD(arg1, u8 *, 1);
    AT_strcpy(FIELD(lbl_804A0968, u8 **, 0x164) + 1, FIELD(temp_r28, u8 **, 4));
    temp_r22 = AT_strlen(FIELD(temp_r28, u8 **, 4));
    temp_r30_2 = temp_r22 + 1;
    temp_r22_2 = AT_strlen(FIELD(temp_r28, u8 **, 0));
    AT_memcpy(FIELD(lbl_804A0968, u8 **, 0x164) + temp_r30_2, var_r27, var_r0);
    AT_memset(FIELD(lbl_804A0968, s8 **, 0x16C), 0, FIELD(lbl_804A0968, s16 *, 0x186));
    *FIELD(lbl_804A0968, s8 **, 0x16C) = 0x10;
    MD5Init(&sp14, FIELD(lbl_804A0968, s8 **, 0x16C));
    MD5Update(&sp14, FIELD(lbl_804A0968, u8 **, 0x164), temp_r30_2 + var_r0);
    MD5Final(FIELD(lbl_804A0968, s8 **, 0x16C) + 1, &sp14);
    AT_memcpy(FIELD(lbl_804A0968, s8 **, 0x16C) + 0x11, FIELD(temp_r28, u8 **, 0), (s16) temp_r22_2);
    FIELD(temp_r28, u8 *, 0xE) = (u8) FIELD(arg1, u8 *, 1);
    FIELD(temp_r28, u16 *, 0x10) = (u16) (temp_r22_2 + 0x11);
    PP_fsm_send((u8 *)(arg0), (u8)(2), (u8)(FIELD(temp_r28, u8 *, 0xE)), (u8 *)(PP_qdata(FIELD(lbl_804A0968, s8 **, 0x16C), FIELD(temp_r28, u16 *, 0x10))));
    PP_start_timer(arg0 + 0x10);
    FIELD(arg0, u8 *, 3) -= 1;
    temp_r3_3 = FIELD(arg0, u8 *, 6);
    if (temp_r3_3 != 0) {
        FIELD(arg0, u8 *, 6) = (u8) (temp_r3_3 - 1);
        return;
    }
    temp_r23 = FIELD(arg0, s32 *, 0xC);
    PP_fsm_close((u8 *)(temp_r23 + 0xA0), 0);
    PP_fsm_close((u8 *)(temp_r23 + 4), 0);
}


static inline u16 PppStrSize(void* s) {
    return (u16)AT_strlen(s) + 1;
}


u8 *chap_makereq(u8 *arg0) {
    s32 sp14;
    struct {
        s32 a;
        u16 b;
        u8 c;
    } name;
    s16 i;
    u8 *p;
    struct {
        u8 *mData;
        u16 mLen;
    } *pkt;
    u8 *cfg;
    s16 n;

    cfg = FIELD(arg0, u8 **, 0x30);
    name.a = lbl_804D9F10;
    name.b = lbl_804D9F14;
    name.c = lbl_804D9F16;
    if (FIELD(cfg, u32 *, 0) == 0 || FIELD(cfg, u32 *, 4) == 0) {
        return NULL;
    }
    pkt = PP_alloc_mbuf_work(0);
    if (pkt == NULL) {
        return NULL;
    }
    p = pkt->mData;
    AT_GetCounter(&sp14);
    lbl_804D8B72 = (sp14 & 0x1F) + 0x10;
    *p++ = lbl_804D8B72;
    AT_GetCounter(&sp14);
    for (i = 0; i < lbl_804D8B72; i++) {
        *p++ = sp14;
    }
    AT_strcpy(p, &name);
    pkt->mLen = lbl_804D8B72 + PppStrSize(&name) + pkt->mLen;
    n = pkt->mLen;
    if (n > FIELD(AT_PppChapParam, s16 *, 0x2C)) {
        n = FIELD(AT_PppChapParam, s16 *, 0x2C);
    }
    AT_memcpy((void*)FIELD(AT_PppChapParam, s32 *, 8), (const void*)pkt->mData, (u32)n);
    return (u8*)pkt;
}
