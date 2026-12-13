/* AVE-TCP: ppp_pkd (m2c draft; see docs/avetcp.md).
 * NONMATCHING: m2c draft. */
#include "avetcp/avetcp.h"

/* still largely m2c output: fields are reached by offset */
#define FIELD(expr, type_ptr, offset) (((type_ptr)(expr))[(offset) / sizeof(*(type_ptr)0)])
#define FIELD_B(expr, type_ptr, offset) (*(type_ptr)((s8*)(expr) + (offset)))

extern s16 lbl_804D8B52;
extern s16 lbl_804D8B54;
extern s16 lbl_804D8B56;
extern s16 lbl_804D8B58;
extern s16 lbl_804D8B60;
extern s32 lbl_804D8B68;
extern u8 PP_fsm_no_check[];
extern u8 PP_fsm_no_action[];
extern u8 lbl_800F54B8[];
extern u8 lbl_800F54C8[];
extern u8 lbl_800F54E0[];
extern u8 lbl_800F54EC[];
extern u8 lbl_804A0820[];
extern u8 lbl_804A0CC0[];
extern u8 lbl_804A0E08[];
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

s32 PP_direct_pk_stat(void) {
    if (PP_ComReadedLen() != 0) {
        return -1;
    }
    return 0;
}



s32 PP_direct_pk_recv(u8 *arg0, u16 arg1) {
    u8 sp10;
    u16 spE;
    u16 var_r31;
    u8 *var_r30;

    var_r31 = arg1;
    var_r30 = arg0;
    while (var_r31 != 0) {
        if ((PP_ComRead(1, &sp10, &spE) != 0) && (spE != 1)) {
            return -1;
        }
        var_r31 -= 1;
        *var_r30 = sp10;
        var_r30 += 1;
    }
    return 0;
}



s32 PP_direct_pk_send(s32 arg0, s32 arg1) {
    if (PP_ComWrite(arg1, arg0) != 0) {
        return -1;
    }
    return 0;
}



s32 PP_pkd_ppp_close(void) {
    PP_fsm_down(lbl_804A0820 + 0xD4);
    PP_fsm_down(lbl_804A0820 + 0x6C);
    PP_fsm_down(lbl_804A0820 + 0x38);
    PP_fsm_down(lbl_804A0820 + 0xA0);
    PP_fsm_down(lbl_804A0820 + 4);
    FIELD(lbl_804A0820, u8 *, 0) = 0;
    if (PP_TimerDriverInitialize() == 0) {
        pp_init(0);
    }
    return 0;
}



s32 PP_pkd_ipcp_open(void) {
    u8 *g = lbl_804A0820;
    u8 *ip = g + 0xD4;
    u8 *temp_r31;

    if ((((s16) lbl_804D8B52 == 6) || ((s16) lbl_804D8B52 == 0)) && (PP_doipcp_open(ip) != 0)) {
        return -0x11;
    }
    temp_r31 = g + 0x6C;
    if (PP_doipcp_open(temp_r31) != 0) {
        return -0x11;
    }
    if (PP_ipcp_monitor(temp_r31) != 0) {
        return -0x11;
    }
    return 0;
}



s32 PP_pkd_ipv6cp_standby(s32 arg0, s32 arg1, s32 arg2) {
    s32 temp_r31;
    u8 *temp_r6;

    temp_r6 = lbl_804A0820 + 0xD4;
    temp_r31 = FIELD(temp_r6, s32 *, 0x30);
    PP_doppp_active(temp_r6);
    if (PP_doipv6cp_compress(arg0, temp_r31) != 0) {
        return -0x11;
    }
    if (PP_doipv6cp_compress(arg0, temp_r31 + 0x34) != 0) {
        return -0x11;
    }
    if (PP_doipv6cp_address(temp_r31, arg1) != 0) {
        return -0x11;
    }
    if (PP_doipv6cp_address(temp_r31 + 0x34, arg2) != 0) {
        return -0x11;
    }
    return 0;
}



s32 PP_pkd_ipcp_standby(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6) {
    s32 temp_r31;
    u8 *temp_r10;

    temp_r10 = lbl_804A0820 + 0x6C;
    temp_r31 = FIELD(temp_r10, s32 *, 0x30);
    PP_doppp_active(temp_r10);
    if (PP_doipcp_compress(arg0, temp_r31) != 0) {
        return -0x11;
    }
    if (PP_doipcp_compress(arg0, temp_r31 + 0x4C) != 0) {
        return -0x11;
    }
    if (PP_doipcp_address(temp_r31, arg1) != 0) {
        return -0x11;
    }
    if (PP_doipcp_dns1_address(temp_r31, arg3) != 0) {
        return -0x11;
    }
    if (PP_doipcp_dns2_address(temp_r31, arg4) != 0) {
        return -0x11;
    }
    if (PP_doipcp_remote_address(temp_r31 + 0x4C, arg2) != 0) {
        return -0x11;
    }
    if (PP_doipcp_remote_dns1_address(temp_r31 + 0x4C, arg5) != 0) {
        return -0x11;
    }
    if (PP_doipcp_remote_dns2_address(temp_r31 + 0x4C, arg6) != 0) {
        return -0x11;
    }
    return 0;
}



s16 PP_pkd_chap_open(void) {
    u8 *gb = (u8 *)lbl_804A0820;
    s32 unused0; /* frame filler */
    s16 temp_r3;
    u8 *temp_r30;
    u8 *user;   /* (never set: the original passes whatever r3/r4 hold) */
    u8 *passwd;

    temp_r30 = gb + 0xA0;
    PP_dochap_user(user, passwd, temp_r30);
    temp_r3 = PP_chap_monitor(temp_r30);
    if (temp_r3 != 0) {
        return temp_r3;
    }
    PP_doppp_active(gb + 0x6C);
    if (((s16) lbl_804D8B52 == 6) || ((s16) lbl_804D8B52 == 0)) {
        PP_doppp_active(gb + 0xD4);
    }
    return 0;
}



/* Brings up authentication (PAP, when the flags ask for it) and then the
 * network protocols. */
s16 PP_pkd_pap_open(void) {
    u8 *g = lbl_804A0820;
    u8 *fsm = g + 0x38;
    u8 *user;
    u8 *pass;
    s16 r;
    s32 unused; /* the original left one: it sizes the frame */

    if (lbl_804D8B68 & 1) {
        PP_dopap_user(user, pass, fsm); /* (sic): never set */
        PP_fsm_sendreq(fsm);
    }
    r = PP_pap_monitor((PppFsmHead *)fsm);
    if (r != 0) {
        return r;
    }
    PP_doppp_active(g + 0x6C);
    if (lbl_804D8B52 == 6 || lbl_804D8B52 == 0) {
        PP_doppp_active(g + 0xD4);
    }
    return 0;
}



s32 PP_pkd_lcp_open(u8 *arg0) {
    u8 *temp_r31;
    u8 *temp_r3;
    u8 *var_r3;

    PP_Com_reflush();
    temp_r31 = lbl_804A0820 + 4;
    if (PP_dolcp_open(temp_r31, arg0) != 0) {
        return -0x11;
    }
    if (PP_lcp_monitor(temp_r31) != 0) {
        return -0x11;
    }
    if ((u16) FIELD(arg0, u16 *, 6) == 4) {
        temp_r3 = FIELD(temp_r31, u8 **, 0x30);
        var_r3 = temp_r3 + 0x34;
        if (lbl_804D8B68 & 2) {
            var_r3 = temp_r3;
        }
        if ((u16) FIELD(var_r3, u16 *, 0x24) == -0x3FDDU) {
            FIELD(arg0, u16 *, 6) = 0x80U;
        }
        if ((u16) FIELD(var_r3, u16 *, 0x24) == -0x3DDDU) {
            FIELD(arg0, u16 *, 6) = 0x82U;
        }
    }
    return 0;
}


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


s16 set_com_port(s16 unused, s16 arg1, u8 *arg2){
    struct {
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
    } cfg;
    s16 a = FIELD(arg2, s16 *, 0x80);
    s16 b = FIELD(arg2, s16 *, 0x7E);
    s16 c = FIELD(arg2, s16 *, 0x7C);

    cfg.mMode = arg1 == 0 ? 0 : arg1 == 1 ? 1 : 0;
    cfg.mAuth = a == 0 ? 2 : a == 1 ? 1 : a == 2 ? 0 : 2;
    cfg.mCompress = b == 0 ? 0 : b == 1 ? 2 : 0;
    cfg.m1C = 1;
    cfg.mAccm = c == 0 ? 0 : c == 1 ? 1 : c == 2 ? 2 : c == 3 ? 3 : c == 4 ? 4 : c == 5 ? 5 : c == 6 ? 6 : 2;
    cfg.m24 = 1;
    cfg.m28 = 0;
    cfg.m2C = FIELD(arg2, s32 *, 0x64);
    cfg.mFlag = FIELD(arg2, u16 *, 0) & 4;
    cfg.m30 = FIELD(arg2, s32 *, 0xD0);
    cfg.m34 = FIELD(arg2, s32 *, 0xD4);
    if (PP_ComOpen(&cfg) != 0) {
        return -1;
    }
    lbl_804D8B54 = 1;
    ppp_iostatus(0x82);
    return 0;
}
