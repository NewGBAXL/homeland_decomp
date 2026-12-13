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

void AT_PPP_DL_Term(void) {
    u8 *st = AT_PppDlParam;

    dl_del(FIELD(st, s16 *, 0));
    FIELD(st, s16 *, 0) = -1;
    FIELD(st, s16 *, 0x16) = 0;
    AT_PPP_DL_UnAssign(st);
}



s16 AT_PPP_DL_Init(void) {
    u8 *p;
    s16 id;
    s16 i;
    s16 *used;
    void *ops[11];

    p = AT_PppDlParam;
    if (AT_GC_CheckPppCfgFlag() != 0) {
        return -9;
    }
    AT_PPP_DL_Assign(AT_PppDlParam);
    ops[0] = (void *)AT_PPP_GetEUI64;
    ops[1] = (void *)AT_PPP_Open;
    ops[2] = (void *)AT_PPP_Close;
    ops[3] = (void *)AT_PPP_Get_MTU;
    ops[4] = (void *)AT_PPP_Get_MacAddressLen;
    ops[5] = (void *)AT_PPP_Get_MacAddress;
    ops[6] = (void *)AT_PPP_Ctl_UniCast;
    ops[7] = (void *)AT_PPP_Ctl_MultiCast;
    ops[8] = (void *)AT_PPP_FreeBuff;
    ops[9] = (void *)AT_PPP_Send;
    ops[10] = (void *)AT_PPP_RawSend;
    id = dl_add(ops, 2);
    if (id < 0) {
        AT_GC_SetPppCfgFlag(0);
        return id;
    }
    *(s16 *)(p + 0) = id;
    *(s16 *)(p + 2) = 0;
    *(s16 *)(p + 4) = 0;
    *(s16 *)(p + 6) = 0;
    *(s16 *)(p + 8) = 0;
    used = *(s16 **)(p + 0xC);
    for (i = 0; i < *(s16 *)(p + 0x16); i++, used++) {
        *used = 0;
    }
    return id;
}



s32 AT_PPP_RawSend(s16 arg0, s32 arg1, s32 arg2, s32 arg3) {
    s16 temp_r3;
    u8 *temp_r31;

    if ((arg0 != 0) && (arg0 != 1)) {
        return -0x112;
    }
    temp_r31 = FIELD(lbl_804A0C90, u8 **, 0x14);
    temp_r3 = getrevbufflen(arg3);
    if ((s16) FIELD(AT_PppDlParam, s16 *, 0x14) < temp_r3) {
        return -0x112;
    }
    AT_WaitSemaphore(lbl_804A1FE8[0]);
    if ((s16) PPP_ConnectionStatus == 4) {
        u8 *buf = FIELD(lbl_804A0C90, u8 **, 0x14);
        FIELD(temp_r31, s32 *, 0) = (s32) (buf + ((FIELD(lbl_804A0C90, s32 *, 0) + 0x83) & 0xFFFFFFFC));
        FIELD(temp_r31, s16 *, 4) = temp_r3;
        copyrevbufftoflat(FIELD(temp_r31, s32 *, 0), arg3, buf);
        ppp_send(temp_r31, FIELD((AT_PppDlParam + (arg0 * 4)), s16 *, 4));
    }
    AT_SignalSemaphore(lbl_804A1FE8[0]);
    return 0;
}



s32 AT_PPP_Send(s16 arg0, s32 arg1, s32 arg2) {
    s32 unused0; /* frame filler */
    s16 temp_r3;
    u8 *temp_r31;

    if ((arg0 != 0) && (arg0 != 1)) {
        return -0x112;
    }
    temp_r31 = FIELD(lbl_804A0C90, u8 **, 0x14);
    temp_r3 = getrevbufflen(arg2);
    if ((s16) FIELD(AT_PppDlParam, s16 *, 0x14) < temp_r3) {
        return -0x112;
    }
    AT_WaitSemaphore(lbl_804A1FE8[0]);
    if ((s16) PPP_ConnectionStatus == 4) {
        u8 *buf = FIELD(lbl_804A0C90, u8 **, 0x14);
        FIELD(temp_r31, s32 *, 0) = (s32) (buf + ((FIELD(lbl_804A0C90, s32 *, 0) + 0x83) & 0xFFFFFFFC));
        FIELD(temp_r31, s16 *, 4) = temp_r3;
        copyrevbufftoflat(FIELD(temp_r31, s32 *, 0), arg2, buf);
        ppp_send(temp_r31, FIELD((AT_PppDlParam + (arg0 * 4)), s16 *, 4));
    }
    AT_SignalSemaphore(lbl_804A1FE8[0]);
    return 0;
}



s32 AT_PPP_FreeBuff(s16 kind, u32 addr) {
    s16 i;
    s16 *used;
    PppBufPool *pool = (PppBufPool *)AT_PppDlParam;
    u32 a;

    if (kind != 0 && kind != 1) {
        return -0x112;
    }
    used = pool->mUsed;
    i = 0;
    a = pool->mBase;
    for (; i < pool->mCount; a += pool->mSize, i++, used++) {
        if (*used != 0 && a <= addr && addr < a + pool->mSize) {
            *used = 0;
            return 0;
        }
    }
    return -0x112;
}



s32 AT_PPP_Ctl_MultiCast(s16 arg0) {
    if ((arg0 != 0) && (arg0 != 1)) {
        return -0x112;
    }
    return 0;
}



s32 AT_PPP_Ctl_UniCast(s16 arg0) {
    if ((arg0 != 0) && (arg0 != 1)) {
        return -0x112;
    }
    return 0;
}



s32 AT_PPP_Get_MacAddress(s16 arg0) {
    if ((arg0 != 0) && (arg0 != 1)) {
        return -0x112;
    }
    if ((s16) PPP_pppoeFlag != 0) {
        dixif_get_macaddress(0);
    }
    return 0;
}



s32 AT_PPP_Get_MacAddressLen(s16 arg0) {
    if ((arg0 != 0) && (arg0 != 1)) {
        return -0x112;
    }
    if ((s16) PPP_pppoeFlag != 0) {
        return 6;
    }
    return 0;
}


#define PPP_MIN(a, b) ((a) < (b) ? (a) : (b))
#define PPP_MAX(a, b) ((a) > (b) ? (a) : (b))


/* The MRU to offer: the interface's, capped at 1454 (PPPoE) or 1500,
   and never under 576. */
s16 AT_PPP_Get_MTU(s16 arg0) {
    s16 mru;

    if ((arg0 != 0) && (arg0 != 1)) {
        return -0x112;
    }
    mru = FIELD(FIELD(lbl_804A0820, u8 **, 0x34), s16 *, 0x52);
    mru = (s16)PPP_pppoeFlag != 0 ? (s16)PPP_MIN(mru, 0x5AE) : (s16)PPP_MIN(mru, 0x5DC);
    return PPP_MAX(mru, 0x240);
}



s32 AT_PPP_Close(s16 arg0) {
    u8 *temp_r4;

    if ((arg0 != 0) && (arg0 != 1)) {
        return -0x112;
    }
    temp_r4 = AT_PppDlParam;
    temp_r4 += arg0 * 4;
    FIELD(temp_r4, s16 *, 2) = 0;
    FIELD(temp_r4, s16 *, 4) = 0;
    return 0;
}



s16 AT_PPP_Open(s16 id, s16 val) {
    u8 *p = AT_PppDlParam;
    s16 slot;

    if (id != *(s16 *)p) {
        return -0x112;
    }
    if (*(s16 *)(p + 2) == 0) {
        slot = 0;
    } else if (*(s16 *)(p + 6) == 0) {
        slot = 1;
    } else {
        return -0x112;
    }
    *(s16 *)(p + slot * 4 + 2) = 1;
    *(s16 *)(p + slot * 4 + 4) = val;
    return slot;
}



/* Gives the addresses IPCP agreed on (ours, then the peer's), as bytes in
 * network order; only while IPCP is open on the session. */
s32 AT_PPP_GetEUI64(s16 id, u8 *out) {
    u8 *fsm;
    u8 *o;
    u32 mine;
    u32 his;

    if (id != *(s16 *)AT_PppDlParam) {
        return -0x112;
    }
    fsm = lbl_804A0820 + 0xD4;
    o = FIELD(fsm, u8 **, 0x30);
    if (fsm[0] != 5) {
        return -0x112;
    }
    mine = FIELD(o, u32 *, 8);
    his = FIELD(o, u32 *, 0xC);
    *out++ = mine >> 24;
    out[0] = mine >> 16;
    out[1] = mine >> 8;
    out[2] = mine;
    out[3] = his >> 24;
    out[4] = his >> 16;
    out[5] = his >> 8;
    out[6] = his;
    return 0;
}
