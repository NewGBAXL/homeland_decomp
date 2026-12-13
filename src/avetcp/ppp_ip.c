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

typedef struct PppFsmStat {
    u8 unk0[0x118];
    s16 mSent; /* 0x118: packets sent with one code (indexed by code * 2) */
} PppFsmStat;

u16 PP_cksum(u8 *p, u8 *pkt, u16 len) {
    u32 sum = 0;
    s32 i;
    u32 x;

    if (p != NULL) {
        for (i = 0; i < 12; i += 2) {
            sum += p[i] << 8;
            sum += p[i + 1];
        }
    }
    x = PP_ChksumMbuf(sum, pkt, len);
    x = (x >> 16) + (x & 0xFFFF);
    x += x >> 16;
    return ~x;
}



/* Adds a buffer's first len bytes (at most its length) to a ones'
 * complement sum, as 16-bit big-endian words; an odd last byte is
 * padded with a zero. */
s32 PP_ChksumMbuf(s32 sum, u8 *buf, u16 len) {
    u16 n = FIELD(buf, u16 *, 4);
    u8 *d = FIELD(buf, u8 **, 0);
    u16 last;
    s32 odd;
    s16 m;

    if (n < len) {
    } else {
        n = len;
    }
    m = n;
    if ((s16)n & 1) {
        last = d[(s16)n - 1];
        odd = 1;
        m--;
    } else {
        odd = 0;
        last = 0;
    }
    for (m = (s16)m >> 1; (s16)m > 0; m--) {
        sum += d[0] << 8;
        sum += d[1];
        d += 2;
    }
    if (odd) {
        sum += last << 8;
    }
    return sum;
}



u32 PP_ntohip(u8 *arg0, u8 **arg1) {
    u8 sp14[0x14];
    s32 temp_r3;
    u32 temp_r31;
    u8 *temp_r31_2;

    temp_r31_2 = *arg1;
    if (PP_pullup(arg1, sp14, 0x14) != 0x14) {
        return 0xFFFFU;
    }
    FIELD(arg0, s8 *, 0x13) = (s8) ((sp14[0] >> 4U) & 0xF);
    FIELD(arg0, u8 *, 0x14) = (*(u8 *)(sp14 + 0x1));
    FIELD(arg0, u16 *, 8) = (*(u16 *)(sp14 + 0x2));
    FIELD(arg0, u16 *, 0xA) = (*(u16 *)(sp14 + 0x4));
    FIELD(arg0, s16 *, 0xC) = (s16) (((*(u16 *)(sp14 + 0x6)) * 8) & 0xFFF8);
    if ((*(u16 *)(sp14 + 0x6)) & 0x2000) {
        FIELD(arg0, s8 *, 0x12) = 1;
    } else {
        FIELD(arg0, s8 *, 0x12) = 0;
    }
    if ((*(u16 *)(sp14 + 0x6)) & 0x4000) {
        FIELD(arg0, s8 *, 0x11) = 1;
    } else {
        FIELD(arg0, s8 *, 0x11) = 0;
    }
    FIELD(arg0, u8 *, 0x15) = (*(u8 *)(sp14 + 0x8));
    FIELD(arg0, u8 *, 0x16) = (*(u8 *)(sp14 + 0x9));
    FIELD(arg0, u16 *, 0xE) = (*(u16 *)(sp14 + 0xA));
    FIELD(arg0, s32 *, 0) = (*(s32 *)(sp14 + 0xC));
    FIELD(arg0, s32 *, 4) = (*(s32 *)(sp14 + 0x10));
    temp_r3 = FIELD(arg0, u16 *, 8) - 0x14;
    if (temp_r3 < (s32) FIELD(temp_r31_2, u16 *, 4)) {
        FIELD(temp_r31_2, u16 *, 4) = (u16) temp_r3;
    }
    temp_r31 = (sp14[0] * 4) & 0x3C;
    if (temp_r31 < 0x14U) {
        FIELD(arg0, u8 *, 0x17) = 0U;
        return 0xFFFFU;
    }
    FIELD(arg0, u8 *, 0x17) = (u8) (temp_r31 - 0x14);
    if (((u8) FIELD(arg0, u8 *, 0x17) != 0) && (PP_pullup(arg1, arg0 + 0x18) < (s32) FIELD(arg0, u8 *, 0x17))) {
        return 0xFFFFU;
    }
    return temp_r31;
}



u8 **PP_htonip(u8 *arg0, s32 arg1, u16 arg2) {
    struct {
        u8 mVhl;
        u8 mTos;
        u16 mLen;
        u16 mId;
        u16 mOff;
        u8 mTtl;
        u8 mProto;
        u16 mSum;
        u32 mSrc;
        u32 mDst;
        u8 mOpt[0x2C];
    } h;
    u8 fill[0xC];
    u16 hlen;
    u8 *hp;
    u8 *data;
    u16 off;
    u32 n;
    u32 sum;

    hp = (u8 *)&h;
    hlen = arg0[0x17] + 0x14;
    if (hlen > 0x40) {
        hlen = 0x40;
    }
    {
        extern u8 **PP_pushdown(s32, u16);
        arg1 = (s32)PP_pushdown(arg1, hlen);
    }
    data = *(u8 **)arg1;
    h.mVhl = (arg0[0x13] << 4) | ((hlen >> 2) & 0x3FFF);
    h.mTos = arg0[0x14];
    h.mLen = *(u16 *)(arg0 + 8);
    h.mId = *(u16 *)(arg0 + 0xA);
    off = *(u16 *)(arg0 + 0xC) >> 3;
    if (arg0[0x11] != 0) {
        off |= 0x4000;
    }
    if (arg0[0x12] != 0) {
        off |= 0x2000;
    }
    h.mOff = off;
    h.mTtl = arg0[0x15];
    h.mProto = arg0[0x16];
    if (arg2 != 0) {
        h.mSum = *(u16 *)(arg0 + 0xE);
    } else {
        h.mSum = 0;
    }
    h.mSrc = *(u32 *)arg0;
    h.mDst = *(u32 *)(arg0 + 4);
    n = arg0[0x17];
    if (n != 0) {
        n = (n < 0x2C) ? n : 0x2C;
        AT_memcpy(hp + 0x14, arg0 + 0x18, n);
    }
    AT_memcpy(data, hp, hlen);
    if (arg2 == 0) {
        sum = PP_ChksumMbuf(0, (u8 *)arg1, hlen);
        sum = (sum >> 16) + (sum & 0xFFFF);
        sum += sum >> 16;
        h.mSum = ~sum;
    }
    AT_memcpy(data, hp, hlen);
    return (u8 **)arg1;
}
