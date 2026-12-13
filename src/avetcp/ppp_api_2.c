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

s32 ppp_term(void) {
    if (AT_GC_CheckPppCfgFlag() == 0) {
        return 0;
    }
    if (((s16) PPP_Executing != 0) && ((s16) PPP_ComUsing != 0)) {
        PP_ComClose();
        PPP_ComUsing = 0;
    }
    AT_PPP_RTOS_Term();
    AT_PPP_CHAP_Term();
    AT_PPP_PAP_Term();
    AT_PPP_AUTH_Term();
    AT_PPP_DIAL_Term();
    AT_PPP_DL_Term();
    AT_PPP_TASK_Term();
    dolcp_acfc();
    return 0;
}



s16 ppp_init(void) {
    s16 i;
    s16 ret;
    u8 *link;

    AT_PPP_MBUF_Init();
    AT_PPP_TASK_Init();
    ret = AT_PPP_DL_Init();
    if (ret < 0) {
        return -1;
    }
    AT_PPP_DIAL_Init();
    AT_PPP_AUTH_Init();
    AT_PPP_PAP_Init();
    AT_PPP_CHAP_Init();
    AT_PPP_AUTH_MessageInit();
    AT_memset(lbl_804A0748, 0, 0xD8);
    link = lbl_804A0748;
    for (i = 0; i < 1; i++, link += 0xD8) {
        AT_memcpy((void*)(link + 0x1C), (const void*)(FIELD(AT_PppDialParam, s32 *, 0x4C)), (u32)(0x60));
    }
    PPP_ConnectionStatus = 0;
    PPP_OpenRequest = 0;
    PPP_CloseRequest = 0;
    PPP_Executing = 0;
    PPP_LastError = 0;
    PPP_ComUsing = 0;
    if (PP_TimerDriverInitialize() == 0) {
        pp_init(0);
    }
    AT_PPP_RTOS_Init();
    return ret;
}



u8 *ppp_get_modem_property(void) {
    s32 unused0; /* frame filler */
    AT_WaitSemaphore(lbl_804A1FE8[0]);
    AT_SignalSemaphore(lbl_804A1FE8[0]);
    return lbl_804A0748 + 0x1C;
}



/* Sets the session's 0x60-byte settings block (from the defaults when
 * none is given) and returns it. */
u8 *AT_ReadDebugBuffer(u32 src) {
    u8 *g;

    AT_WaitSemaphore(lbl_804A1FE8[0]);
    g = lbl_804A0748;
    if (src == 0) {
        AT_memcpy((void *)(g + 0x1C), (const void *)FIELD(AT_PppDialParam, u32 *, 0x4C), 0x60);
    } else {
        AT_memcpy((void *)(g + 0x1C), (const void *)src, 0x60);
    }
    AT_SignalSemaphore(lbl_804A1FE8[0]);
    return g + 0x1C;
}



void ppp_stat(u8 *stat) {
    AT_PPP_Stat(stat);
}



s32 ppp_stop(u8 *arg0) {
    u8 stat[0x38];
    s32 t;

    if (AT_GC_CheckPppCfgFlag() != 0) {
        AT_WaitSemaphore(lbl_804A1FE8[0]);
        PPPConnectNotifyCall = 0;
        if (PPP_Executing != 0) {
            PPP_CloseRequest = 1;
            PPP_ConnectionStatus = 6;
        } else {
            PPP_OpenRequest = 0;
            PPP_ConnectionStatus = 0;
        }
        AT_SignalSemaphore(lbl_804A1FE8[0]);
    }
    if (arg0 == NULL || *(s16 *)arg0 == 0) {
        return 0;
    }
    for (t = 0; t < 300000; t += 200) {
        AT_WaitTaskWithMiliSec(200);
        AT_PPP_Stat(stat);
        if (*(s16 *)(stat + 4) == 0) {
            return 0;
        }
    }
    return -1;
}



s32 ppp_start(u8 *arg0) {
    u8 stat[0x38];
    s32 t;

    if (arg0 == NULL) {
        return -1;
    }
    if (AT_PPP_Start(arg0) < 0) {
        return -1;
    }
    if (*(s16 *)(arg0 + 4) == 0) {
        return 0;
    }
    for (t = 0; t < 300000; t += 200) {
        AT_WaitTaskWithMiliSec(200);
        AT_PPP_Stat(stat);
        switch (*(s16 *)(stat + 4)) {
        case 4:
            return 0;
        case 8:
            return -2;
        case 5:
            return -3;
        }
    }
    return -1;
}



s32 AT_PPP_Stat(u8 *arg0) {
    s32 sp10;
    s32 spC;
    u8 *temp_r31;

    if (AT_GC_CheckPppCfgFlag() == 0) {
        return 0;
    }
    if (arg0 == NULL) {
        return 0;
    }
    AT_WaitSemaphore(lbl_804A1FE8[0]);
    temp_r31 = FIELD(lbl_804A0820, u8 **, 0x104);
    if ((u8) FIELD(lbl_804A0820, u8 *, 0x6C) == 5) {
        FIELD(arg0, s16 *, 0) = 1;
    } else {
        FIELD(arg0, s16 *, 0) = 0;
    }
    FIELD(arg0, s32 *, 0x10) = (s32) FIELD(FIELD(lbl_804A0820, u8 **, 0x9C), s32 *, 8);
    FIELD(arg0, s32 *, 0x14) = (s32) FIELD(FIELD(lbl_804A0820, u8 **, 0x9C), s32 *, 0xC);
    FIELD(arg0, s32 *, 0x18) = (s32) FIELD(FIELD(lbl_804A0820, u8 **, 0x9C), s32 *, 0x18);
    FIELD(arg0, s32 *, 0x1C) = (s32) FIELD(FIELD(lbl_804A0820, u8 **, 0x9C), s32 *, 0x1C);
    FIELD(arg0, s32 *, 0x20) = (s32) FIELD(FIELD(lbl_804A0820, u8 **, 0x9C), s32 *, 0x64);
    FIELD(arg0, s32 *, 0x24) = (s32) FIELD(FIELD(lbl_804A0820, u8 **, 0x9C), s32 *, 0x68);
    if ((u8) FIELD(lbl_804A0820, u8 *, 0xD4) == 5) {
        FIELD(arg0, s16 *, 2) = 1;
    } else {
        FIELD(arg0, s16 *, 2) = 0;
    }
    sp10 = FIELD(temp_r31, s32 *, 8);
    spC = FIELD(temp_r31, s32 *, 0xC);
    AT_memcpy(arg0 + 0x28, &sp10, 4);
    AT_memcpy(arg0 + 0x2C, &spC, 4);
    sp10 = FIELD(temp_r31, s32 *, 0x10);
    spC = FIELD(temp_r31, s32 *, 0x14);
    AT_memcpy(arg0 + 0x30, &sp10, 4);
    AT_memcpy(arg0 + 0x34, &spC, 4);
    FIELD(arg0, s16 *, 4) = (s16) PPP_ConnectionStatus;
    FIELD(arg0, s32 *, 8) = (s32) PP_ConnectRate;
    FIELD(arg0, s16 *, 6) = (s16) PPP_LastError;
    FIELD(arg0, s16 *, 0xC) = (s16) PPP_Executing;
    AT_SignalSemaphore(lbl_804A1FE8[0]);
    return 0;
}



s16 AT_PPP_Start(u8 *arg0) {
    s32 var_r30;

    if (AT_GC_CheckPppCfgFlag() == 0) {
        return -1;
    }
    AT_GetCounter(arg0 + 0x38);
    AT_WaitSemaphore(lbl_804A1FE8[0]);
    if ((s16) PPP_Executing == 0) {
        FIELD(lbl_804A0748, u16 *, 0) = (u16) FIELD(arg0, u16 *, 0);
        FIELD(lbl_804A0748, s16 *, 2) = (s16) FIELD(arg0, s16 *, 2);
        PPP_iptype = FIELD(arg0, s16 *, 2);
        FIELD(lbl_804A0748, s16 *, 4) = (s16) FIELD(arg0, s16 *, 4);
        FIELD(lbl_804A0748, s32 *, 0xC) = (s32) FIELD(arg0, s32 *, 8);
        FIELD(lbl_804A0748, s32 *, 0x10) = (s32) FIELD(arg0, s32 *, 0xC);
        FIELD(lbl_804A0748, s32 *, 0x14) = (s32) FIELD(arg0, s32 *, 0x10);
        FIELD(lbl_804A0748, s32 *, 0x18) = (s32) FIELD(arg0, s32 *, 0x14);
        AT_memcpy(lbl_804A0748 + 0x7C, arg0 + 0x18, 0xA);
        AT_memcpy(lbl_804A0748 + 0x88, arg0 + 0x24, 0x10);
        AT_memcpy(lbl_804A0748 + 0x98, arg0 + 0x34, 0x10);
        if ((s16) FIELD(lbl_804A0748, s16 *, 0x9A) == 0) {
            FIELD(lbl_804A0748, s16 *, 0x9A) = (s16) FIELD(AT_PppDlParam, s16 *, 0x14);
        }
        FIELD(lbl_804A0748, s32 *, 0xA8) = (s32) FIELD(arg0, s32 *, 0x44);
        FIELD(lbl_804A0748, s32 *, 0xAC) = (s32) FIELD(arg0, s32 *, 0x48);
        FIELD(lbl_804A0748, s32 *, 0xB0) = (s32) FIELD(arg0, s32 *, 0x4C);
        FIELD(lbl_804A0748, s32 *, 0xB4) = (s32) FIELD(arg0, s32 *, 0x50);
        FIELD(lbl_804A0748, s32 *, 0xB8) = (s32) FIELD(arg0, s32 *, 0x54);
        FIELD(lbl_804A0748, s32 *, 0xBC) = (s32) FIELD(arg0, s32 *, 0x58);
        AT_memcpy(lbl_804A0748 + 0xC0, arg0 + 0x5C, 8);
        AT_memcpy(lbl_804A0748 + 0xC8, arg0 + 0x64, 8);
        PPP_ConnectionStatus = 1;
        PPP_LastError = 0;
        PPP_OpenRequest = 1;
        ppp_open_mode = (s32) FIELD(lbl_804A0748, u16 *, 0);
        PPPConnectNotifyCall = FIELD(lbl_804A0748, s32 *, 0x18);
        if (FIELD(lbl_804A0748, u16 *, 0) & 4) {
            PPP_pppoeFlag = 1;
        } else {
            PPP_pppoeFlag = 0;
        }
        AT_PPP_AUTH_MessageInit();
        var_r30 = 0;
    } else {
        var_r30 = -1;
    }
    AT_SignalSemaphore(lbl_804A1FE8[0]);
    return var_r30;
}



/* Whether the link is down: dropped, closing, or silent for over a
 * minute. */
s32 ppp_is_abort(void) {
    u8 *g = lbl_804A0748;
    s32 now;

    AT_GetCurrentMiliSec(&now);
    if (PPP_ConnectionStatus == 5 || PPP_CloseRequest != 0 || (u32)(now - FIELD(g, s32 *, 8)) > 60000) {
        return 1;
    }
    return 0;
}



/* Close the link: wait out a running negotiation, then drop the
   connection state. */
s32 ppp_close_sub(void) {
    u8 *g = lbl_804A0748;
    u8 *state = g + 0xDC;
    u8 *busy = g + 0xD8;
    void **lock;

    PP_fsm_close(state, (s32)g);
    if (*state == 6) {
        lock = lbl_804A1FE8;
        while (*busy != 0) {
            AT_SignalSemaphore(lock[0]);
            PP_timerproc();
            AT_WaitTaskWithMiliSec(FIELD(lock, s16 *, 8));
            AT_WaitSemaphore(lock[0]);
        }
    }
    PPP_CloseRequest = 0;
    PPP_ConnectionStatus = 7;
    PP_pkd_ppp_close(0);
    if (FIELD(g, s16 *, 0x22) != 0 && FIELD(g, u8 **, 0x60) != 0 && AT_strlen(FIELD(g, u8 **, 0x60)) != 0) {
        PP_GoScript(FIELD(g, u8 **, 0x60), g);
    }
    if ((s16) PPP_ComUsing != 0) {
        PP_ComClose();
        PPP_ComUsing = 0;
    }
    PPP_Executing = 0;
    PPP_OpenRequest = 0;
    PPP_CloseRequest = 0;
    PPP_ConnectionStatus = 0;
    return 0;
}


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


s32 ppp_open_sub(void) {
    struct {
        s32 m00;
        u16 m04;
        u16 mType; /* 4: Ethernet (PPPoE) */
        s32 m08;
        u16 mMtu;
        u16 m0E;
        s32 m10;
        s32 m14;
    } dev;
    s32 sp10;
    s32 spC;
    s16 temp_r3;
    s16 temp_r3_2;
    s16 temp_r3_3;
    s32 var_r0;
    s32 var_r30;
    u32 temp_r29;
    s16 ret;
    u8 *p;
    u8 *q;
    PppCb *cfg = (PppCb *)lbl_804A0748;
    s32 unused; /* the original left one */

    PPP_ConnectionStatus = 2;
    PPP_OpenRequest = 0;
    AT_GetCurrentMiliSec(&ppp_interval_time);
    PPP_Executing = 1;
    if ((set_com_port(0, 0, cfg) != 0) || ((s16) PPP_CloseRequest != 0)) {
        if ((s16) PPP_CloseRequest != 0) {
            PPP_LastError = 0xD;
        } else {
            PPP_LastError = 1;
        }
        PPP_ConnectionStatus = 8;
        if (cfg->mReport != NULL) {
            AT_SignalSemaphore(lbl_804A1FE8[0]);
            cfg->mReport(PPP_LastError, 0);
            AT_WaitSemaphore(lbl_804A1FE8[0]);
        }
        return 0;
    }
    if (!(cfg->mFlags & 4)) {
        if ((cfg->m8A == 1) && ((s16)PP_ComMdmWaitToneMode(0) != 0)) {
            PPP_LastError = 1;
            PPP_ConnectionStatus = 8;
            if (cfg->mReport != NULL) {
                AT_SignalSemaphore(lbl_804A1FE8[0]);
                cfg->mReport(PPP_LastError, 0);
                AT_WaitSemaphore(lbl_804A1FE8[0]);
            }
            return 0;
        }
        if (cfg->m1C != 0) {
            var_r0 = PP_ComMdmSetup(cfg->m68, cfg->m6C, cfg->m70, cfg->m74, cfg->m78);
        } else {
            var_r0 = PP_ComMdmSetup(0, 0, 0, 0, 0);
        }
        if ((s16)var_r0 != 0) {
            PPP_LastError = 1;
            PPP_ConnectionStatus = 8;
            if (cfg->mReport != NULL) {
                AT_SignalSemaphore(lbl_804A1FE8[0]);
                cfg->mReport(PPP_LastError, 0);
                AT_WaitSemaphore(lbl_804A1FE8[0]);
            }
            return 0;
        }
        if (cfg->mFlags & 2) {
            PPP_ConnectionStatus = 0xA;
            goto block_50;
        }
        if (cfg->m1E != 0) {
            temp_r3 = AT_GC_PPP_Dial(cfg);
            if (temp_r3 != 0) {
                PPP_LastError = temp_r3;
                PPP_ConnectionStatus = 8;
                if (cfg->mReport != NULL) {
                    AT_SignalSemaphore(lbl_804A1FE8[0]);
                    cfg->mReport(PPP_LastError, 0);
                    AT_WaitSemaphore(lbl_804A1FE8[0]);
                }
                return 0;
            }
        }
        goto block_28;
    }
block_28:
    if (cfg->m20 != 0) {
        temp_r29 = cfg->m8C * 0x3E8;
        AT_GetCurrentMiliSec(&spC);
loop_30:
        if (PP_ComLineSence() == 0) {
            if (!(cfg->mFlags & 4)) {
                temp_r3_2 = PP_ComDialStatus();
                if (temp_r3_2 >= 0) {
                    if (temp_r3_2 != 0) {
                        PPP_LastError = temp_r3_2;
                        PPP_ConnectionStatus = 8;
                        if (cfg->mReport != NULL) {
                            AT_SignalSemaphore(lbl_804A1FE8[0]);
                            cfg->mReport(PPP_LastError, 0);
                            AT_WaitSemaphore(lbl_804A1FE8[0]);
                        }
                        return 0;
                    }
                    goto block_50;
                }
                goto block_41;
            }
            temp_r3_3 = PP_ComPppoeStatus();
            if (temp_r3_3 != 0) {
                PPP_LastError = temp_r3_3;
                PPP_ConnectionStatus = 8;
                if (cfg->mReport != NULL) {
                    AT_SignalSemaphore(lbl_804A1FE8[0]);
                    cfg->mReport(PPP_LastError, 0);
                    AT_WaitSemaphore(lbl_804A1FE8[0]);
                }
                return 0;
            }
block_41:
            AT_GetCurrentMiliSec(&sp10);
            if (((s16) PPP_CloseRequest != 0) || ((u32) (sp10 - spC) > temp_r29)) {
                if ((s16) PPP_CloseRequest != 0) {
                    PPP_LastError = 0xD;
                } else {
                    PPP_LastError = 0xC;
                }
                PPP_ConnectionStatus = 8;
                if (cfg->mReport != NULL) {
                    AT_SignalSemaphore(lbl_804A1FE8[0]);
                    cfg->mReport(PPP_LastError, 0);
                    AT_WaitSemaphore(lbl_804A1FE8[0]);
                }
                return 0;
            }
            AT_SignalSemaphore(lbl_804A1FE8[0]);
            AT_WaitTaskWithMiliSec(0x64);
            AT_WaitSemaphore(lbl_804A1FE8[0]);
            goto loop_30;
        }
        goto block_50;
    }
block_50:
    if (cfg->mFlags & 2) {
        PPP_ConnectionStatus = 0xA;
        while ((s16) PPP_ConnectionStatus == 0xA) {
            AT_SignalSemaphore(lbl_804A1FE8[0]);
            AT_WaitTaskWithMiliSec(0x64);
            PP_timerproc();
            AT_WaitSemaphore(lbl_804A1FE8[0]);
        }
        if ((s16) PPP_ConnectionStatus != 1) {
            if (cfg->mReport != NULL) {
                AT_SignalSemaphore(lbl_804A1FE8[0]);
                PPP_LastError = 1;
                cfg->mReport(PPP_LastError, 0);
                AT_WaitSemaphore(lbl_804A1FE8[0]);
            }
            return 0;
        }
        goto block_58;
    }
block_58:
    AT_SignalSemaphore(lbl_804A1FE8[0]);
    AT_WaitTaskWithMiliSec(0x1F4);
    AT_WaitSemaphore(lbl_804A1FE8[0]);
    PPP_ConnectionStatus = 3;
    PPP_AuthErr = 0;
    AT_GetCurrentMiliSec((u8 *)cfg + 8);
    if (cfg->mFlags & 4) {
        dev.m00 = -1;
        dev.m04 = 1;
        var_r30 = 1;
        dev.mMtu = 0x5AE;
        dev.m0E = 1;
    } else {
        dev.m00 = 0xA0000;
        dev.m04 = cfg->mA0;
        dev.mMtu = cfg->m9A;
        dev.m0E = cfg->mA2;
        var_r30 = cfg->mA4;
    }
    dev.mType = cfg->m98;
    dev.m08 = cfg->m9C;
    dev.m10 = cfg->m0C;
    dev.m14 = cfg->m10;
    if (PP_pkd_lcp_open(&dev) != 0) {
        PPP_LastError = 5;
        PPP_ConnectionStatus = 8;
        if (cfg->mReport != NULL) {
            AT_SignalSemaphore(lbl_804A1FE8[0]);
            cfg->mReport(PPP_LastError, 0);
            AT_WaitSemaphore(lbl_804A1FE8[0]);
        }
        return 0;
    }
    if ((cfg->m02 == 6) || (cfg->m02 == 0)) {
        PP_pkd_ipv6cp_standby(0, (u8 *)cfg + 0xC0, (u8 *)cfg + 0xC8);
    }
    PP_pkd_ipcp_standby(var_r30, cfg->mA8, cfg->mAC, cfg->mB0, cfg->mB4, cfg->mB8, cfg->mBC);
    lbl_804D8B78 = 0;
    for (;;) {
        if (PP_lcp_monitor((u8 *)cfg + 0xDC) != 0) {
            PPP_LastError = 5;
            PPP_ConnectionStatus = 8;
            if (cfg->mReport != NULL) {
                AT_SignalSemaphore(lbl_804A1FE8[0]);
                cfg->mReport(PPP_LastError, 0);
                AT_WaitSemaphore(lbl_804A1FE8[0]);
            }
            return 0;
        }
        switch ((s16)cfg->m98 & 0x7F) {
        case 0:
            ret = PP_pkd_pap_open(cfg->m0C, cfg->m10);
            if (ret == -0x12) {
                continue;
            }
            if (ret != 0) {
            if (cfg->mReport != NULL) {
                AT_SignalSemaphore(lbl_804A1FE8[0]);
                cfg->mReport(PPP_LastError, 0);
                AT_WaitSemaphore(lbl_804A1FE8[0]);
            }
            return 0;
        }
            break;
        case 2:
            ret = PP_pkd_chap_open(cfg->m0C, cfg->m10);
            if (ret == -0x12) {
                continue;
            }
            if (ret != 0) {
            if (cfg->mReport != NULL) {
                AT_SignalSemaphore(lbl_804A1FE8[0]);
                cfg->mReport(PPP_LastError, 0);
                AT_WaitSemaphore(lbl_804A1FE8[0]);
            }
            return 0;
        }
            break;
        case 4:
            p = cfg->m10C;
            q = p + 0x34;
            if (*(u16 *)(p + 0x58) == 0xC023) {
                ret = PP_pkd_pap_open(cfg->m0C, cfg->m10);
                if (ret == -0x12) {
                    continue;
                }
                if (ret != 0) {
            if (cfg->mReport != NULL) {
                AT_SignalSemaphore(lbl_804A1FE8[0]);
                cfg->mReport(PPP_LastError, 0);
                AT_WaitSemaphore(lbl_804A1FE8[0]);
            }
            return 0;
        }
            } else if (*(u16 *)(q + 0x24) == 0xC223) {
                ret = PP_pkd_chap_open(cfg->m0C, cfg->m10);
                if (ret == -0x12) {
                    continue;
                }
                if (ret != 0) {
            if (cfg->mReport != NULL) {
                AT_SignalSemaphore(lbl_804A1FE8[0]);
                cfg->mReport(PPP_LastError, 0);
                AT_WaitSemaphore(lbl_804A1FE8[0]);
            }
            return 0;
        }
            }
            break;
        }
        break;
    }
    if (PP_pkd_ipcp_open() != 0) {
        PPP_LastError = 7;
        PPP_ConnectionStatus = 8;
        if (cfg->mReport != NULL) {
            AT_SignalSemaphore(lbl_804A1FE8[0]);
            cfg->mReport(PPP_LastError, 0);
            AT_WaitSemaphore(lbl_804A1FE8[0]);
        }
        return 0;
    }
    PPP_ConnectionStatus = 4;
    if (cfg->mReport != NULL) {
        AT_SignalSemaphore(lbl_804A1FE8[0]);
        cfg->mReport(0, PP_ConnectCarrier);
        AT_WaitSemaphore(lbl_804A1FE8[0]);
    }
    return 0;
}
