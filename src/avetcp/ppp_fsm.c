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

/* The start of a PPP FSM (an LCP, PAP or IPCP state). */
typedef struct PppFsmHead {
    u8 mState;
    u8 unk1[7];
    s16 mFailed;   /* 0x8 */
    u8 unkA[2];
    u8 *mPeer;     /* 0xC */
} PppFsmHead;

static inline u16 PppStrSize(void* s) {
    return (u16)AT_strlen(s) + 1;
}

#define PPP_MIN(a, b) ((a) < (b) ? (a) : (b))
#define PPP_MAX(a, b) ((a) > (b) ? (a) : (b))

void PP_fsm_init(u8 *arg0) {
    s8 var_r0;
    u8 *temp_r31;
    u8 *temp_r4;

    temp_r31 = arg0 + 0x10;
    FIELD(arg0, u8 *, 4) = (u8) FIELD(FIELD(arg0, u8 **, 0x2C), u8 *, 9);
    FIELD(arg0, u8 *, 7) = (u8) FIELD(FIELD(arg0, u8 **, 0x2C), u8 *, 0xA);
    FIELD(arg0, u8 *, 5) = (u8) FIELD(FIELD(arg0, u8 **, 0x2C), u8 *, 0xB);
    if (FIELD(arg0, u8 *, 2) & 0xC0) {
        var_r0 = 1;
    } else {
        var_r0 = 0;
    }
    FIELD(arg0, s8 *, 0) = var_r0;
    FIELD(arg0, u8 *, 3) = (u8) FIELD(arg0, u8 *, 4);
    FIELD(arg0, u8 *, 6) = (u8) FIELD(arg0, u8 *, 7);
    temp_r4 = FIELD(arg0, u8 **, 0x2C);
    FIELD(temp_r4, s32 (**)(void *, void *), 0x14)(arg0, temp_r4);
    FIELD(temp_r31, void **, 0x10) = (void *)PP_fsm_timeout;
    FIELD(temp_r31, u8 **, 0x14) = arg0;
    PP_set_timer(temp_r31, FIELD(FIELD(arg0, u8 **, 0x2C), s32 *, 0xC));
}



void PP_fsm_close(u8 *arg0, s32 unused1) {
    u8 temp_r0;
    u8 temp_r3;
    u8 temp_r3_2;
    u8 *temp_r4;

    if ((u32) FIELD(arg0, u32 *, 0x30) != 0U) {
        temp_r0 = FIELD(arg0, u8 *, 0);
        switch ((s32) temp_r0) {                    /* irregular */
        case 5:
            temp_r4 = FIELD(arg0, u8 **, 0x2C);
            FIELD(temp_r4, s32 (**)(void *, void *), 0x20)(arg0, temp_r4);
            /* fallthrough */
        case 4:
            FIELD(arg0, u8 *, 3) = (u8) FIELD(arg0, u8 *, 5);
            temp_r3 = FIELD(arg0, u8 *, 3);
            if (temp_r3 != 0) {
                FIELD(arg0, u8 *, 3) = (u8) (temp_r3 - 1);
                PP_start_timer(arg0 + 0x10);
                PP_fsm_send(arg0, 5, 0, 0);
            }
            FIELD(arg0, u8 *, 0) = 6U;
            return;
        default:
            FIELD(arg0, u8 *, 3) = 0U;
            FIELD(arg0, u8 *, 0) = 6U;
            return;
        case 1:
            if (ppp_open_mode & 2) {
                temp_r3_2 = FIELD(arg0, u8 *, 3);
                if (temp_r3_2 != 0) {
                    FIELD(arg0, u8 *, 3) = (u8) (temp_r3_2 - 1);
                    PP_start_timer(arg0 + 0x10);
                    PP_fsm_send(arg0, 5, 0, 0);
                }
            }
            FIELD(arg0, u8 *, 0) = 0U;
            break;
        }
    } else {
    }
}



void PP_fsm_down(u8 *arg0) {
    u8 temp_r0;
    u8 var_r0;
    u8 var_r0_2;
    u8 *temp_r4;
    u8 *temp_r4_2;
    u8 *temp_r4_3;

    if ((u32) FIELD(arg0, u32 *, 0x30) != 0U) {
        temp_r0 = FIELD(arg0, u8 *, 0);
        switch ((s32) temp_r0) {                    /* irregular */
        default:
            PP_stop_timer(arg0 + 0x10);
            if (FIELD(arg0, u8 *, 2) & 0xC0) {
                var_r0 = 1;
            } else {
                var_r0 = 0;
            }
            FIELD(arg0, u8 *, 0) = var_r0;
            FIELD(arg0, u8 *, 3) = (u8) FIELD(arg0, u8 *, 4);
            FIELD(arg0, u8 *, 6) = (u8) FIELD(arg0, u8 *, 7);
            temp_r4 = FIELD(arg0, u8 **, 0x2C);
            FIELD(temp_r4, s32 (**)(void *, void *), 0x14)(arg0, temp_r4);
            return;
        case 5:
            temp_r4_2 = FIELD(arg0, u8 **, 0x2C);
            FIELD(temp_r4_2, s32 (**)(void *, void *), 0x20)(arg0, temp_r4_2);
            /* fallthrough */
        case 6:
            if (FIELD(arg0, u8 *, 2) & 0xC0) {
                var_r0_2 = 1;
            } else {
                var_r0_2 = 0;
            }
            FIELD(arg0, u8 *, 0) = var_r0_2;
            FIELD(arg0, u8 *, 3) = (u8) FIELD(arg0, u8 *, 4);
            FIELD(arg0, u8 *, 6) = (u8) FIELD(arg0, u8 *, 7);
            temp_r4_3 = FIELD(arg0, u8 **, 0x2C);
            FIELD(temp_r4_3, s32 (**)(void *, void *), 0x14)(arg0, temp_r4_3);
            break;
        }
    }
}



void PP_fsm_start(u8 *arg0) {
    u8 temp_r0;
    u8 temp_r3;
    u8 var_r0;
    u8 *temp_r4;
    u8 *temp_r4_2;
    u8 *temp_r4_3;

    if (((u32) FIELD(arg0, u32 *, 0x30) != 0U) && (FIELD(arg0, u8 *, 2) & 0xC0)) {
        temp_r0 = FIELD(arg0, u8 *, 0);
        if ((s32) temp_r0 != 6) {
            if (((s32) temp_r0 < 6) && ((s32) temp_r0 < 2)) {
                if ((s32) temp_r0 < 0) {
                    return;
                }
                goto block_7;
            }
        } else {
block_7:
            temp_r4 = FIELD(arg0, u8 **, 0x2C);
            FIELD(temp_r4, s32 (**)(void *, void *), 0x18)(arg0, temp_r4);
            if (FIELD(arg0, u8 *, 2) & 0xC0) {
                var_r0 = 1;
            } else {
                var_r0 = 0;
            }
            FIELD(arg0, u8 *, 0) = var_r0;
            FIELD(arg0, u8 *, 3) = (u8) FIELD(arg0, u8 *, 4);
            FIELD(arg0, u8 *, 6) = (u8) FIELD(arg0, u8 *, 7);
            temp_r4_2 = FIELD(arg0, u8 **, 0x2C);
            FIELD(temp_r4_2, s32 (**)(void *, void *), 0x14)(arg0, temp_r4_2);
            if (FIELD(arg0, u8 *, 2) & 0x80) {
                temp_r3 = FIELD(arg0, u8 *, 3);
                if (temp_r3 != 0) {
                    FIELD(arg0, u8 *, 3) = (u8) (temp_r3 - 1);
                    PP_start_timer(arg0 + 0x10);
                    temp_r4_3 = FIELD(arg0, u8 **, 0x2C);
                    PP_fsm_send((u8 *)(arg0), (u8)(1), (u8)(0), (u8 *)(FIELD(temp_r4_3, s32 (**)(void *, void *), 0x28)(arg0, temp_r4_3)));
                }
                FIELD(arg0, u8 *, 0) = 2U;
            }
        }
    }
}



void PP_fsm_timeout(u8 *arg0) {
    s32 temp_cr0_eq;
    s32 temp_cr0_eq_2;
    u8 temp_r0;
    u8 temp_r3;
    u8 temp_r3_2;
    u8 var_r0;
    u8 var_r0_2;
    u8 *temp_r4;
    u8 *temp_r4_2;
    u8 *temp_r4_3;
    u8 *temp_r4_4;

    temp_r0 = FIELD(arg0, u8 *, 0);
    switch ((s32) temp_r0) {                        /* irregular */
    default:
        temp_r3 = FIELD(arg0, u8 *, 3);
        temp_cr0_eq = temp_r3 == 0;
        if (temp_cr0_eq == 0) {
            if (temp_cr0_eq == 0) {
                FIELD(arg0, u8 *, 3) = (u8) (temp_r3 - 1);
                PP_start_timer(arg0 + 0x10);
                temp_r4 = FIELD(arg0, u8 **, 0x2C);
                PP_fsm_send((u8 *)(arg0), (u8)(1), (u8)(0), (u8 *)(FIELD(temp_r4, s32 (**)(void *, void *), 0x28)(arg0, temp_r4)));
            }
            if ((u8) FIELD(arg0, u8 *, 0) == 3) {
                FIELD(arg0, u8 *, 0) = 2U;
                return;
            }
        case 5:
            return;
        }
        if (FIELD(arg0, u8 *, 2) & 0xC0) {
            var_r0 = 1;
        } else {
            var_r0 = 0;
        }
        FIELD(arg0, u8 *, 0) = var_r0;
        FIELD(arg0, u8 *, 3) = (u8) FIELD(arg0, u8 *, 4);
        FIELD(arg0, u8 *, 6) = (u8) FIELD(arg0, u8 *, 7);
        temp_r4_2 = FIELD(arg0, u8 **, 0x2C);
        FIELD(temp_r4_2, s32 (**)(void *, void *), 0x14)(arg0, temp_r4_2);
        FIELD(arg0, s16 *, 8) = 1;
        return;
    case 6:
        temp_r3_2 = FIELD(arg0, u8 *, 3);
        temp_cr0_eq_2 = temp_r3_2 == 0;
        if (temp_cr0_eq_2 == 0) {
            if (temp_cr0_eq_2 == 0) {
                FIELD(arg0, u8 *, 3) = (u8) (temp_r3_2 - 1);
                PP_start_timer(arg0 + 0x10);
                PP_fsm_send(arg0, 5, 0, 0);
                return;
            }
        } else {
            temp_r4_3 = FIELD(arg0, u8 **, 0x2C);
            FIELD(temp_r4_3, s32 (**)(void *, void *), 0x24)(arg0, temp_r4_3);
            if (FIELD(arg0, u8 *, 2) & 0xC0) {
                var_r0_2 = 1;
            } else {
                var_r0_2 = 0;
            }
            FIELD(arg0, u8 *, 0) = var_r0_2;
            FIELD(arg0, u8 *, 3) = (u8) FIELD(arg0, u8 *, 4);
            FIELD(arg0, u8 *, 6) = (u8) FIELD(arg0, u8 *, 7);
            temp_r4_4 = FIELD(arg0, u8 **, 0x2C);
            FIELD(temp_r4_4, s32 (**)(void *, void *), 0x14)(arg0, temp_r4_4);
            FIELD(arg0, s16 *, 8) = 1;
        }
        break;
    }
}



void PP_fsm_proc(u8 *arg0, u8 **arg1) {
    s16 sp1E;
    u8 sp1D;
    u8 sp1C;
    s32 sp1A;
    u8 sp18[0x4];
    u8 **spC;
    s16 var_r0;
    s16 var_r3;
    u8 temp_r0;
    u8 temp_r0_2;
    u8 temp_r0_3;
    u8 temp_r0_4;
    u8 temp_r0_5;
    u8 temp_r0_6;
    u8 temp_r0_7;
    u8 temp_r0_8;
    u8 temp_r3;
    u8 temp_r3_2;
    u8 temp_r3_3;
    u8 temp_r3_4;
    u8 temp_r3_5;
    u8 temp_r3_6;
    u8 temp_r3_7;
    u8 var_r0_2;
    u8 var_r0_3;
    u8 var_r0_4;
    u8 var_r0_5;
    u8 var_r0_6;
    u8 var_r0_7;
    u8 var_r0_8;
    u8 var_r0_9;
    u8 **temp_r3_8;
    u8 *temp_r3_9;
    u8 *temp_r4;
    u8 *temp_r4_10;
    u8 *temp_r4_11;
    u8 *temp_r4_12;
    u8 *temp_r4_13;
    u8 *temp_r4_14;
    u8 *temp_r4_15;
    u8 *temp_r4_16;
    u8 *temp_r4_17;
    u8 *temp_r4_18;
    u8 *temp_r4_19;
    u8 *temp_r4_20;
    u8 *temp_r4_21;
    u8 *temp_r4_22;
    u8 *temp_r4_23;
    u8 *temp_r4_24;
    u8 *temp_r4_25;
    u8 *temp_r4_26;
    u8 *temp_r4_27;
    u8 *temp_r4_28;
    u8 *temp_r4_29;
    u8 *temp_r4_2;
    u8 *temp_r4_30;
    u8 *temp_r4_3;
    u8 *temp_r4_4;
    u8 *temp_r4_5;
    u8 *temp_r4_6;
    u8 *temp_r4_7;
    u8 *temp_r4_8;
    u8 *temp_r4_9;
    u8 *temp_r6;
    u8 *temp_r6_2;
    u8 *temp_r6_3;
    u8 *temp_r6_4;
    u8 *temp_r6_5;
    u8 *temp_r6_6;

    spC = arg1;
    if (&sp1C == NULL) {
        var_r0 = -1;
    } else if (PP_pullup(&spC, sp18, 4) < 4) {
        var_r0 = -1;
    } else {
        sp1C = (*(u8 *)sp18);
        sp1D = (*(u8 *)(sp18 + 0x1));
        sp1E = PP_get16(&sp1A, (*(u8 *)sp18));
        var_r0 = 0;
    }
    if (var_r0 == 0) {
        sp1E -= 4;
        PP_trim_mbuf(&spC, (u16) sp1E);
        switch (sp1C) {                             /* switch 1 */
        case 1:                                     /* switch 1 */
            temp_r0 = FIELD(arg0, u8 *, 0);
            switch (temp_r0) {                      /* switch 2 */
            case 5:                                 /* switch 2 */
                temp_r4 = FIELD(arg0, u8 **, 0x2C);
                FIELD(temp_r4, s32 (**)(void *, void *), 0x20)(arg0, temp_r4);
                if (FIELD(arg0, u8 *, 2) & 0xC0) {
                    var_r0_2 = 1;
                } else {
                    var_r0_2 = 0;
                }
                FIELD(arg0, u8 *, 0) = var_r0_2;
                FIELD(arg0, u8 *, 3) = (u8) FIELD(arg0, u8 *, 4);
                FIELD(arg0, u8 *, 6) = (u8) FIELD(arg0, u8 *, 7);
                temp_r4_2 = FIELD(arg0, u8 **, 0x2C);
                FIELD(temp_r4_2, s32 (**)(void *, void *), 0x14)(arg0, temp_r4_2);
                /* fallthrough */
            case 1:                                 /* switch 2 */
                temp_r4_3 = FIELD(arg0, u8 **, 0x2C);
                FIELD(temp_r4_3, s32 (**)(void *, void *), 0x18)(arg0, temp_r4_3);
                temp_r3 = FIELD(arg0, u8 *, 3);
                if (temp_r3 != 0) {
                    FIELD(arg0, u8 *, 3) = (u8) (temp_r3 - 1);
                    PP_start_timer(arg0 + 0x10);
                    temp_r4_4 = FIELD(arg0, u8 **, 0x2C);
                    PP_fsm_send((u8 *)(arg0), (u8)(1), (u8)(0U), (u8 *)(FIELD(temp_r4_4, u8 **(**)(void *, void *), 0x28)(arg0, temp_r4_4)));
                }
                /* fallthrough */
            case 2:                                 /* switch 2 */
            case 4:                                 /* switch 2 */
                temp_r6 = FIELD(arg0, u8 **, 0x2C);
                if (FIELD(temp_r6, s16 (**)(void *, u8 *, u8 **, void *), 0x2C)(arg0, &sp1C, spC, temp_r6) == 0) {
                    FIELD(arg0, u8 *, 0) = 4U;
                    return;
                }
                FIELD(arg0, u8 *, 0) = 2U;
                return;
            case 3:                                 /* switch 2 */
                temp_r6_2 = FIELD(arg0, u8 **, 0x2C);
                if (FIELD(temp_r6_2, s16 (**)(void *, u8 *, u8 **, void *), 0x2C)(arg0, &sp1C, spC, temp_r6_2) == 0) {
                    PP_stop_timer(arg0 + 0x10);
                    temp_r4_5 = FIELD(arg0, u8 **, 0x2C);
                    FIELD(temp_r4_5, s32 (**)(void *, void *), 0x1C)(arg0, temp_r4_5);
                    FIELD(arg0, u8 *, 0) = 5U;
                    lbl_804D8B78 += 1;
                    return;
                }
                PP_start_timer(arg0 + 0x10);
                return;
            case 0:                                 /* switch 2 */
                PP_fsm_send(arg0, 6, sp1D, NULL);
                return;
            }
            break;
        case 2:                                     /* switch 1 */
            temp_r0_2 = FIELD(arg0, u8 *, 0);
            switch ((s32) temp_r0_2) {              /* switch 3; irregular */
            case 2:                                 /* switch 3 */
                temp_r6_3 = FIELD(arg0, u8 **, 0x2C);
                if (FIELD(temp_r6_3, s16 (**)(void *, u8 *, u8 **, void *), 0x30)(arg0, &sp1C, spC, temp_r6_3) == 0) {
                    FIELD(arg0, u8 *, 0) = 3U;
                    return;
                }
                break;
            case 4:                                 /* switch 3 */
                temp_r6_4 = FIELD(arg0, u8 **, 0x2C);
                if (FIELD(temp_r6_4, s16 (**)(void *, u8 *, u8 **, void *), 0x30)(arg0, &sp1C, spC, temp_r6_4) == 0) {
                    PP_stop_timer(arg0 + 0x10);
                    temp_r4_6 = FIELD(arg0, u8 **, 0x2C);
                    FIELD(temp_r4_6, s32 (**)(void *, void *), 0x1C)(arg0, temp_r4_6);
                    FIELD(arg0, u8 *, 0) = 5U;
                    lbl_804D8B78 += 1;
                    return;
                }
                break;
            case 5:                                 /* switch 3 */
                temp_r4_7 = FIELD(arg0, u8 **, 0x2C);
                FIELD(temp_r4_7, s32 (**)(void *, void *), 0x20)(arg0, temp_r4_7);
                temp_r4_8 = FIELD(arg0, u8 **, 0x2C);
                FIELD(temp_r4_8, s32 (**)(void *, void *), 0x18)(arg0, temp_r4_8);
                if (FIELD(arg0, u8 *, 2) & 0xC0) {
                    var_r0_3 = 1;
                } else {
                    var_r0_3 = 0;
                }
                FIELD(arg0, u8 *, 0) = var_r0_3;
                FIELD(arg0, u8 *, 3) = (u8) FIELD(arg0, u8 *, 4);
                FIELD(arg0, u8 *, 6) = (u8) FIELD(arg0, u8 *, 7);
                temp_r4_9 = FIELD(arg0, u8 **, 0x2C);
                FIELD(temp_r4_9, s32 (**)(void *, void *), 0x14)(arg0, temp_r4_9);
                /* fallthrough */
            case 3:                                 /* switch 3 */
                temp_r3_2 = FIELD(arg0, u8 *, 3);
                if (temp_r3_2 != 0) {
                    FIELD(arg0, u8 *, 3) = (u8) (temp_r3_2 - 1);
                    PP_start_timer(arg0 + 0x10);
                    temp_r4_10 = FIELD(arg0, u8 **, 0x2C);
                    PP_fsm_send((u8 *)(arg0), (u8)(1), (u8)(0U), (u8 *)(FIELD(temp_r4_10, u8 **(**)(void *, void *), 0x28)(arg0, temp_r4_10)));
                }
                FIELD(arg0, u8 *, 0) = 2U;
                return;
            default:                                /* switch 3 */
                PP_fsm_send(arg0, 6, sp1D, NULL);
                return;
            }
            break;
        case 3:                                     /* switch 1 */
            temp_r0_3 = FIELD(arg0, u8 *, 0);
            switch ((s32) temp_r0_3) {              /* switch 4; irregular */
            case 4:                                 /* switch 4 */
            case 2:                                 /* switch 4 */
                temp_r6_5 = FIELD(arg0, u8 **, 0x2C);
                if (FIELD(temp_r6_5, s16 (**)(void *, u8 *, u8 **, void *), 0x34)(arg0, &sp1C, spC, temp_r6_5) == 0) {
                    temp_r3_3 = FIELD(arg0, u8 *, 3);
                    if (temp_r3_3 != 0) {
                        FIELD(arg0, u8 *, 3) = (u8) (temp_r3_3 - 1);
                        PP_start_timer(arg0 + 0x10);
                        temp_r4_11 = FIELD(arg0, u8 **, 0x2C);
                        PP_fsm_send((u8 *)(arg0), (u8)(1), (u8)(0U), (u8 *)(FIELD(temp_r4_11, u8 **(**)(void *, void *), 0x28)(arg0, temp_r4_11)));
                        return;
                    }
                }
                break;
            case 5:                                 /* switch 4 */
                temp_r4_12 = FIELD(arg0, u8 **, 0x2C);
                FIELD(temp_r4_12, s32 (**)(void *, void *), 0x20)(arg0, temp_r4_12);
                temp_r4_13 = FIELD(arg0, u8 **, 0x2C);
                FIELD(temp_r4_13, s32 (**)(void *, void *), 0x18)(arg0, temp_r4_13);
                if (FIELD(arg0, u8 *, 2) & 0xC0) {
                    var_r0_4 = 1;
                } else {
                    var_r0_4 = 0;
                }
                FIELD(arg0, u8 *, 0) = var_r0_4;
                FIELD(arg0, u8 *, 3) = (u8) FIELD(arg0, u8 *, 4);
                FIELD(arg0, u8 *, 6) = (u8) FIELD(arg0, u8 *, 7);
                temp_r4_14 = FIELD(arg0, u8 **, 0x2C);
                FIELD(temp_r4_14, s32 (**)(void *, void *), 0x14)(arg0, temp_r4_14);
                /* fallthrough */
            case 3:                                 /* switch 4 */
                temp_r3_4 = FIELD(arg0, u8 *, 3);
                if (temp_r3_4 != 0) {
                    FIELD(arg0, u8 *, 3) = (u8) (temp_r3_4 - 1);
                    PP_start_timer(arg0 + 0x10);
                    temp_r4_15 = FIELD(arg0, u8 **, 0x2C);
                    PP_fsm_send((u8 *)(arg0), (u8)(1), (u8)(0U), (u8 *)(FIELD(temp_r4_15, u8 **(**)(void *, void *), 0x28)(arg0, temp_r4_15)));
                }
                FIELD(arg0, u8 *, 0) = 2U;
                return;
            default:                                /* switch 4 */
                PP_fsm_send(arg0, 6, sp1D, NULL);
                return;
            }
            break;
        case 4:                                     /* switch 1 */
            temp_r0_4 = FIELD(arg0, u8 *, 0);
            switch ((s32) temp_r0_4) {              /* switch 5; irregular */
            case 4:                                 /* switch 5 */
            case 2:                                 /* switch 5 */
                temp_r6_6 = FIELD(arg0, u8 **, 0x2C);
                if (FIELD(temp_r6_6, s16 (**)(void *, u8 *, u8 **, void *), 0x38)(arg0, &sp1C, spC, temp_r6_6) == 0) {
                    temp_r3_5 = FIELD(arg0, u8 *, 3);
                    if (temp_r3_5 != 0) {
                        FIELD(arg0, u8 *, 3) = (u8) (temp_r3_5 - 1);
                        PP_start_timer(arg0 + 0x10);
                        temp_r4_16 = FIELD(arg0, u8 **, 0x2C);
                        PP_fsm_send((u8 *)(arg0), (u8)(1), (u8)(0U), (u8 *)(FIELD(temp_r4_16, u8 **(**)(void *, void *), 0x28)(arg0, temp_r4_16)));
                        return;
                    }
                }
                break;
            case 5:                                 /* switch 5 */
                temp_r4_17 = FIELD(arg0, u8 **, 0x2C);
                FIELD(temp_r4_17, s32 (**)(void *, void *), 0x20)(arg0, temp_r4_17);
                temp_r4_18 = FIELD(arg0, u8 **, 0x2C);
                FIELD(temp_r4_18, s32 (**)(void *, void *), 0x18)(arg0, temp_r4_18);
                if (FIELD(arg0, u8 *, 2) & 0xC0) {
                    var_r0_5 = 1;
                } else {
                    var_r0_5 = 0;
                }
                FIELD(arg0, u8 *, 0) = var_r0_5;
                FIELD(arg0, u8 *, 3) = (u8) FIELD(arg0, u8 *, 4);
                FIELD(arg0, u8 *, 6) = (u8) FIELD(arg0, u8 *, 7);
                temp_r4_19 = FIELD(arg0, u8 **, 0x2C);
                FIELD(temp_r4_19, s32 (**)(void *, void *), 0x14)(arg0, temp_r4_19);
                /* fallthrough */
            case 3:                                 /* switch 5 */
                temp_r3_6 = FIELD(arg0, u8 *, 3);
                if (temp_r3_6 != 0) {
                    FIELD(arg0, u8 *, 3) = (u8) (temp_r3_6 - 1);
                    PP_start_timer(arg0 + 0x10);
                    temp_r4_20 = FIELD(arg0, u8 **, 0x2C);
                    PP_fsm_send((u8 *)(arg0), (u8)(1), (u8)(0U), (u8 *)(FIELD(temp_r4_20, u8 **(**)(void *, void *), 0x28)(arg0, temp_r4_20)));
                }
                FIELD(arg0, u8 *, 0) = 2U;
                return;
            default:                                /* switch 5 */
                PP_fsm_send(arg0, 6, sp1D, NULL);
                return;
            }
            break;
        case 5:                                     /* switch 1 */
            temp_r0_5 = FIELD(arg0, u8 *, 0);
            switch ((s32) temp_r0_5) {              /* switch 6; irregular */
            case 5:                                 /* switch 6 */
                PP_fsm_send(arg0, 6, sp1D, NULL);
                temp_r4_21 = FIELD(arg0, u8 **, 0x2C);
                FIELD(temp_r4_21, s32 (**)(void *, void *), 0x20)(arg0, temp_r4_21);
                temp_r4_22 = FIELD(arg0, u8 **, 0x2C);
                FIELD(temp_r4_22, s32 (**)(void *, void *), 0x24)(arg0, temp_r4_22);
                if (FIELD(arg0, u8 *, 2) & 0xC0) {
                    var_r0_6 = 1;
                } else {
                    var_r0_6 = 0;
                }
                FIELD(arg0, u8 *, 0) = var_r0_6;
                FIELD(arg0, u8 *, 3) = (u8) FIELD(arg0, u8 *, 4);
                FIELD(arg0, u8 *, 6) = (u8) FIELD(arg0, u8 *, 7);
                temp_r4_23 = FIELD(arg0, u8 **, 0x2C);
                FIELD(temp_r4_23, s32 (**)(void *, void *), 0x14)(arg0, temp_r4_23);
                return;
            default:                                /* switch 6 */
                FIELD(arg0, u8 *, 0) = 2U;
                /* fallthrough */
            case 6:                                 /* switch 6 */
                PP_fsm_send(arg0, 6, sp1D, NULL);
                return;
            }
            break;
        case 6:                                     /* switch 1 */
            temp_r0_6 = FIELD(arg0, u8 *, 0);
            switch ((s32) temp_r0_6) {              /* switch 7; irregular */
            case 6:                                 /* switch 7 */
                PP_stop_timer(arg0 + 0x10);
                temp_r4_24 = FIELD(arg0, u8 **, 0x2C);
                FIELD(temp_r4_24, s32 (**)(void *, void *), 0x24)(arg0, temp_r4_24);
                if (FIELD(arg0, u8 *, 2) & 0xC0) {
                    var_r0_7 = 1;
                } else {
                    var_r0_7 = 0;
                }
                FIELD(arg0, u8 *, 0) = var_r0_7;
                FIELD(arg0, u8 *, 3) = (u8) FIELD(arg0, u8 *, 4);
                FIELD(arg0, u8 *, 6) = (u8) FIELD(arg0, u8 *, 7);
                temp_r4_25 = FIELD(arg0, u8 **, 0x2C);
                FIELD(temp_r4_25, s32 (**)(void *, void *), 0x14)(arg0, temp_r4_25);
                return;
            case 5:                                 /* switch 7 */
                temp_r4_26 = FIELD(arg0, u8 **, 0x2C);
                FIELD(temp_r4_26, s32 (**)(void *, void *), 0x20)(arg0, temp_r4_26);
                if (FIELD(arg0, u8 *, 2) & 0xC0) {
                    var_r0_8 = 1;
                } else {
                    var_r0_8 = 0;
                }
                FIELD(arg0, u8 *, 0) = var_r0_8;
                FIELD(arg0, u8 *, 3) = (u8) FIELD(arg0, u8 *, 4);
                FIELD(arg0, u8 *, 6) = (u8) FIELD(arg0, u8 *, 7);
                temp_r4_27 = FIELD(arg0, u8 **, 0x2C);
                FIELD(temp_r4_27, s32 (**)(void *, void *), 0x14)(arg0, temp_r4_27);
                temp_r3_7 = FIELD(arg0, u8 *, 3);
                if (temp_r3_7 == 0) {
                    var_r3 = -1;
                } else {
                    FIELD(arg0, u8 *, 3) = (u8) (temp_r3_7 - 1);
                    PP_start_timer(arg0 + 0x10);
                    temp_r4_28 = FIELD(arg0, u8 **, 0x2C);
                    var_r3 = PP_fsm_send((u8 *)(arg0), (u8)(1), (u8)(0U), (u8 *)(FIELD(temp_r4_28, u8 **(**)(void *, void *), 0x28)(arg0, temp_r4_28)));
                }
                if (var_r3 == 0) {
                    FIELD(arg0, u8 *, 0) = 2U;
                    return;
                }
                break;
            default:                                /* switch 7 */
                FIELD(arg0, u8 *, 0) = 2U;
                return;
            }
            break;
        case 7:                                     /* switch 1 */
            temp_r4_29 = FIELD(arg0, u8 **, 0x2C);
            FIELD(temp_r4_29, s32 (**)(void *, void *), 0x24)(arg0, temp_r4_29);
            if (FIELD(arg0, u8 *, 2) & 0xC0) {
                var_r0_9 = 1;
            } else {
                var_r0_9 = 0;
            }
            FIELD(arg0, u8 *, 0) = var_r0_9;
            FIELD(arg0, u8 *, 3) = (u8) FIELD(arg0, u8 *, 4);
            FIELD(arg0, u8 *, 6) = (u8) FIELD(arg0, u8 *, 7);
            temp_r4_30 = FIELD(arg0, u8 **, 0x2C);
            FIELD(temp_r4_30, s32 (**)(void *, void *), 0x14)(arg0, temp_r4_30);
            return;
        case 9:                                     /* switch 1 */
            temp_r0_7 = FIELD(arg0, u8 *, 0);
            if ((s32) temp_r0_7 != 5) {
                if (((s32) temp_r0_7 < 5) && ((s32) temp_r0_7 < 2)) {
                    if ((s32) temp_r0_7 < 0) {
                        return;
                    }
                    PP_fsm_send(arg0, 6, sp1D, NULL);
                    return;
                }
            } else {
                PP_fsm_send((u8 *)(arg0), (u8)(0xA), (u8)(sp1D), (u8 *)(spC));
                return;
            }
            break;
        default:                                    /* switch 1 */
            sp1E += 4;
            temp_r3_8 = PP_pushdown(spC, 4);
            temp_r3_9 = *temp_r3_8;
            FIELD(temp_r3_9, u8 *, 0) = sp1C;
            FIELD(temp_r3_9, u8 *, 1) = sp1D;
            PP_put16(temp_r3_9 + 2, (u16) sp1E);
            spC = temp_r3_8;
            PP_fsm_send((u8 *)(arg0), (u8)(7), (u8)(sp1D), (u8 *)(spC));
            temp_r0_8 = FIELD(arg0, u8 *, 0);
            if (((s32) temp_r0_8 != 6) && ((s32) temp_r0_8 < 6)) {
                if ((s32) temp_r0_8 < 2) {
                    return;
                }
                FIELD(arg0, u8 *, 0) = 1U;
            }
            break;
        }
    } else {
    }
}



void PP_fsm_reset(u8 *arg0) {
    s8 var_r0;
    u8 *temp_r4;

    if (FIELD(arg0, u8 *, 2) & 0xC0) {
        var_r0 = 1;
    } else {
        var_r0 = 0;
    }
    FIELD(arg0, s8 *, 0) = var_r0;
    FIELD(arg0, u8 *, 3) = (u8) FIELD(arg0, u8 *, 4);
    FIELD(arg0, u8 *, 6) = (u8) FIELD(arg0, u8 *, 7);
    temp_r4 = FIELD(arg0, u8 **, 0x2C);
    FIELD(temp_r4, s32 (**)(void *), 0x14)(arg0);
}



s32 PP_fsm_sendreq(u8 *arg0) {
    u8 n;
    u8 *ops;

    n = arg0[3];
    if (n == 0) {
        return -1;
    }
    arg0[3] = n - 1;
    PP_start_timer(arg0 + 0x10);
    ops = *(u8 **)(arg0 + 0x2C);
    return PP_fsm_send(arg0, 1, 0, ((u8 *(*)(u8 *, u8 *))*(void **)(ops + 0x28))(arg0, ops));
}


typedef struct PppFsmStat {
    u8 unk0[0x118];
    s16 mSent; /* 0x118: packets sent with one code (indexed by code * 2) */
} PppFsmStat;


/* Sends an FSM packet: code, id (the next one for requests, else the
 * one answered) and length before the options in buf (a fresh frame from
 * the pool when none is given); counts it per code. */
s32 PP_fsm_send(u8 *fsm, u8 code, u8 id, u8 *buf) {
    u8 *st = FIELD(fsm, u8 **, 0xC);
    u8 *pool;
    u8 n;
    s32 len;
    u8 **h;
    u8 *p;
    u8 *c;

    if (buf == NULL) {
        pool = lbl_804A0C90;
        buf = FIELD(pool, u8 **, 0x1C);
        *(u8 **)buf = buf + ((FIELD(pool, s32 *, 0) + 0x83) & ~3);
        FIELD(buf, s16 *, 4) = 0;
    }
    switch (code) {
    case 1:
    case 5:
    case 9:
        fsm[1] = st[1];
        /* fallthrough */
    case 8:
    case 11:
        n = st[1]++;
        break;
    case 2:
    case 3:
    case 4:
    case 6:
    case 7:
    case 10:
        n = id;
        break;
    default:
        return -1;
    }
    if ((s32)code < 12) {
        if ((s32)code >= 9) {
            PP_put32(*(u8 **)buf, FIELD(FIELD(fsm, u8 **, 0x30), s32 *, 0x28));
        }
    }
    len = PP_len_p(buf) + 4;
    h = PP_pushdown(buf, 4);
    p = *h;
    p[0] = code;
    p[1] = n;
    PP_put16(p + 2, len);
    if (h == NULL) {
        return -1;
    }
    c = st + FIELD(fsm, u8 **, 0x2C)[8] * 2;
    ((PppFsmStat *)c)->mSent++;
    /* c is still in r7 at the call, as a fifth argument would be */
    return ppp_output(0, 0, FIELD(FIELD(fsm, u8 **, 0x2C), u16 *, 4), h, c);
}



void PP_fsm_timer(s32 arg0) {
    PP_start_timer(arg0 + 0x10);
}



s32 PP_fsm_no_check(void) {
    return 0;
}



void PP_fsm_no_action(void) {

}



s32 PP_ntohopt(u8 *arg0, s32 arg1) {
    u8 sp10[0x4];

    if (arg0 == NULL) {
        return -1;
    }
    if (PP_pullup(arg1, sp10, 2) < 2) {
        return -1;
    }
    FIELD(arg0, u8 *, 0) = (*(u8 *)sp10);
    FIELD(arg0, u8 *, 1) = (*(u8 *)(sp10 + 0x1));
    return 0;
}



s16 PP_ntohcnf(u8 *arg0, s32 arg1) {
    u8 sp10[0x4];

    if (arg0 == NULL) {
        return -1;
    }
    if (PP_pullup(arg1, sp10, 4) < 4) {
        return -1;
    }
    FIELD(arg0, u8 *, 0) = (*(u8 *)sp10);
    FIELD(arg0, u8 *, 1) = (*(u8 *)(sp10 + 0x1));
    FIELD(arg0, s16 *, 2) = PP_get16(sp10 + 2);
    return 0;
}
