/* AVE-TCP: ppp_pap (m2c draft; see docs/avetcp.md).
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

void AT_PPP_PAP_Term(void) {
    AT_PPP_PAP_UnAssign(AT_PppPapParam);
}



s32 AT_PPP_PAP_Init(void) {
    AT_PPP_PAP_Assign(AT_PppPapParam);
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


/* Waits for an FSM to open, polling the link with the lock let go; gives
 * up when the line drops, the FSM fails or its peer closes. */
s16 PP_pap_monitor(PppFsmHead *fsm) {
    u8 *g = lbl_804A0820;
    u8 *peer = fsm->mPeer;

    fsm->mFailed = 0;
    while (fsm->mState != 5) {
        if (ppp_is_abort() != 0 || fsm->mFailed != 0 || *peer == 4) {
            PP_fsm_close((u8 *)fsm);
            PP_fsm_close(fsm->mPeer + 4);
            fsm->mFailed = 0;
            if (PPP_AuthErr != 0) {
                PPP_LastError = 6;
            } else {
                PPP_LastError = 5;
            }
            PPP_ConnectionStatus = 8;
            return -0x11;
        }
        if (g[4] != 5) {
            return -0x12;
        }
        AT_SignalSemaphore(*(u32 *)lbl_804A1FE8);
        AT_WaitTaskWithMiliSec(0x64);
        PP_timerproc();
        AT_WaitSemaphore(*(u32 *)lbl_804A1FE8);
    }
    fsm->mFailed = 0;
    return 0;
}



void PP_pap_init(u8 *arg0) {
    u8 *d = lbl_804A0CC0;
    u8 *f = arg0 + 0x38;
    u8 *list;
    u8 n;

    if (*(u32 *)(arg0 + 0x68) == 0U) {
        *(void **)(d + 0) = (void *)lbl_804D9F38;
        *(u16 *)(d + 4) = 0xC023;
        *(s16 *)(d + 6) = 0xE;
        *(s8 *)(d + 8) = 1;
        *(s8 *)(d + 0xB) = 0;
        *(u8 *)(d + 9) = *(u8 *)(d + 0x15A);
        list = f + 0x10;
        n = *(u8 *)(d + 0x15B);
        *(u8 *)(d + 0xA) = n;
        *(s32 *)(d + 0xC) = *(u16 *)(d + 0x15C) * 1000;
        *(void **)(d + 0x10) = (void *)PP_fsm_no_action;
        *(void **)(d + 0x14) = (void *)PP_fsm_no_action;
        *(void **)(d + 0x18) = (void *)PP_fsm_no_action;
        *(void **)(d + 0x1C) = (void *)PP_fsm_no_action;
        *(void **)(d + 0x20) = (void *)PP_fsm_no_action;
        *(void **)(d + 0x24) = (void *)PP_fsm_no_action;
        *(void **)(d + 0x28) = (void *)pap_makereq;
        *(void **)(d + 0x2C) = (void *)PP_fsm_no_check;
        *(void **)(d + 0x30) = (void *)PP_fsm_no_check;
        *(void **)(d + 0x34) = (void *)PP_fsm_no_check;
        *(void **)(d + 0x38) = (void *)PP_fsm_no_check;
        *(u8 **)(f + 0xC) = arg0;
        *(u8 **)(f + 0x2C) = d;
        *(u8 **)(f + 0x30) = d + 0x3C;
        *(u8 *)(f + 4) = *(*(u8 **)(f + 0x2C) + 9);
        *(u8 *)(f + 7) = *(*(u8 **)(f + 0x2C) + 0xA);
        *(u8 *)(f + 5) = *(*(u8 **)(f + 0x2C) + 0xB);
        *(s8 *)(f + 0) = 0;
        *(u8 *)(f + 3) = *(u8 *)(f + 4);
        *(u8 *)(f + 6) = *(u8 *)(f + 7);
        *(void **)(f + 0x20) = (void *)pap_timeout;
        *(u8 **)(f + 0x24) = f;
        PP_set_timer(list, *(s32 *)(*(u8 **)(f + 0x2C) + 0xC));
    }
}



s32 PP_pap_remote(u8 *arg0) {
    FIELD(arg0, s8 *, 0x38) = 2;
    FIELD(arg0, u8 *, 0x3A) |= 0x20;
    FIELD(arg0, u8 *, 2) |= 0x20;
    return 0;
}



void PP_pap_local(u8 *arg0) {
    FIELD(arg0, s8 *, 0x38) = 1;
    FIELD(arg0, u8 *, 0x3A) |= 0x10;
    FIELD(arg0, u8 *, 2) |= 0x10;
    FIELD(arg0, u8 *, 0x3B) = (u8) FIELD(arg0, u8 *, 0x3C);
}



void PP_pap_proc(u8 *arg0, s32 arg1) {
    u8 *temp_r30;
    s32 spC;
    u8 sp10;
    u8 *temp_r30_2;
    u8 *temp_r30_3;
    s16 sp12;

    spC = arg1;
    temp_r30 = FIELD(arg0, u8 **, 0x30);
    if (PP_ntohcnf(&sp10, &spC) == 0) {
        sp12 -= 4;
        PP_trim_mbuf(&spC, (u16) sp12);
        switch ((s32) sp10) {                       /* irregular */
        case 1:
            if (pap_request((u8 *)(arg0), (u8 *)((u8*)&sp10), (u8 *)(spC)) == 0) {
                temp_r30_2 = FIELD(arg0, u8 **, 0xC);
                FIELD(arg0, u8 *, 2) &= 0xFFFFFFEF;
                if (!(FIELD(arg0, u8 *, 2) & 0x30)) {
                    FIELD(arg0, s8 *, 0) = 5;
                }
                PP_stop_timer(arg0 + 0x10);
                FIELD(temp_r30_2, u8 *, 2) &= 0xFFFFFFEF;
                ppp_ready(temp_r30_2);
                return;
            }
            break;
        case 2:
            if (pap_check(arg0, &sp10, spC) == 0) {
                temp_r30_3 = FIELD(arg0, u8 **, 0xC);
                FIELD(arg0, u8 *, 2) &= 0xFFFFFFDF;
                if (!(FIELD(arg0, u8 *, 2) & 0x30)) {
                    FIELD(arg0, s8 *, 0) = 5;
                }
                PP_stop_timer(arg0 + 0x10);
                FIELD(temp_r30_3, u8 *, 2) &= 0xFFFFFFDF;
                ppp_ready(temp_r30_3);
                return;
            }
            break;
        case 3:
            if (pap_check(arg0, &sp10, spC) == 0) {
                PP_stop_timer(arg0 + 0x10);
                FIELD(temp_r30, s32 *, 0) = 0;
                FIELD(temp_r30, s32 *, 4) = 0;
                FIELD(arg0, s16 *, 8) = 1;
                FIELD(arg0, s8 *, 0) = 0;
                PPP_AuthErr = 1;
            }
            break;
        }
    }
}



s32 PP_dopap_user(u8 *arg0, u8 *arg1, u8 *arg2) {
    u8 *buf;
    u32 n;
    u8 **out;

    buf = lbl_804A0CC0;
    out = FIELD(arg2, u8 ***, 0x30);
    n = AT_strlen(arg0);
    if (n >= 0x80U) {
        n = 0x7FU;
    }
    AT_memcpy(buf + 0x48, arg0, n);
    buf[0x48 + n] = 0;
    n = AT_strlen(arg1);
    if (n >= 0x80U) {
        n = 0x7FU;
    }
    AT_memcpy(buf + 0xC8, arg1, n);
    buf[0xC8 + n] = 0;
    out[0] = buf + 0x48;
    out[1] = buf + 0xC8;
    return 0;
}




/* Closes an FSM that is starting or open: stops its timer when it was
 * waiting on one. */
void PP_pap_down(u8 *fsm) {
    if (FIELD(fsm, u32 *, 0x30) != 0) {
        fsm[2] = 0;
        switch (fsm[0]) {
        case 0:
            break;
        case 2:
            PP_stop_timer(fsm + 0x10);
            /* fallthrough */
        case 1:
        case 5:
        case 6:
            fsm[0] = 0;
            break;
        }
    }
}



void pap_timeout(u8 *arg0) {
    u8 *temp_r4;

    temp_r4 = FIELD(arg0, u8 **, 0x30);
    if ((u8) FIELD(arg0, u8 *, 3) != 0) {
        FIELD(temp_r4, void **, 8) = (void *)lbl_800F54B8;
        PP_fsm_sendreq(arg0);
        return;
    }
    FIELD(temp_r4, void **, 8) = (void *)lbl_800F54C8;
    PP_fsm_close(FIELD(arg0, s32 *, 0xC) + 4);
    FIELD(arg0, s16 *, 8) = 1;
}



s16 pap_request(u8 *arg0, u8 *arg1, u8 *arg2) {
    u8 *sp10;
    u8 * var_r29_3;
    s16 temp_r3_3;
    s16 var_r0;
    s16 var_r0_3;
    s16 var_r0_5;
    s16 var_r28_3;
    s16 var_r29;
    s32 temp_cr0_gt;
    s32 temp_cr0_gt_2;
    s32 var_r3;
    s32 var_r3_2;
    s32 var_r4;
    s32 var_r4_2;
    s8 **temp_r3_4;
    u8 *temp_r3;
    u8 *temp_r3_2;
    u8 *var_r28_2;
    u8 *var_r29_2;
    u8 *var_r30;
    u8 *var_r31;
    u8 temp_r3_5;
    u8 var_r0_2;
    u8 var_r0_4;
    u8 var_r28;

    var_r31 = NULL;
    var_r30 = NULL;
    sp10 = arg2;
    if (PP_pullup(&sp10, &lbl_804D8B90, 1) != 1) {
        var_r0 = -1;
    } else {
        var_r0 = (s16) lbl_804D8B90;
    }
    if (var_r0 != -1) {
        var_r31 = FIELD(AT_PppPapParam, u8 **, 0);
        var_r29 = var_r0;
        var_r28_2 = var_r31;
loop_17:
        temp_cr0_gt = var_r29 > 0;
        var_r29 -= 1;
        if (temp_cr0_gt != 0) {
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
            } else if (PP_pullup(&sp10, &lbl_804D8B90, 1) != 1) {
                var_r0_2 = -1U;
            } else {
                var_r0_2 = (u8) (s16) lbl_804D8B90;
            }
            *var_r28_2 = var_r0_2;
            var_r28_2 += 1;
            goto loop_17;
        }
        *var_r28_2 = 0;
    }
    if (PP_pullup(&sp10, &lbl_804D8B90, 1) != 1) {
        var_r0_3 = -1;
    } else {
        var_r0_3 = (s16) lbl_804D8B90;
    }
    if (var_r0_3 != -1) {
        var_r30 = FIELD(AT_PppPapParam, u8 **, 4);
        var_r28_3 = var_r0_3;
        var_r29_2 = var_r30;
loop_36:
        temp_cr0_gt_2 = var_r28_3 > 0;
        var_r28_3 -= 1;
        if (temp_cr0_gt_2 != 0) {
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
            } else if (PP_pullup(&sp10, &lbl_804D8B90, 1) != 1) {
                var_r0_4 = -1U;
            } else {
                var_r0_4 = (u8) (s16) lbl_804D8B90;
            }
            *var_r29_2 = var_r0_4;
            var_r29_2 += 1;
            goto loop_36;
        }
        *var_r29_2 = 0;
    }
    if (ppp_open_mode & 2) {
        if (AT_PPP_AUTH_GetPassword(var_r31) == 0) {
            var_r0_5 = -1;
        } else if (AT_strcmp(var_r30) != 0) {
            var_r0_5 = -1;
        } else {
            goto block_43;
        }
    } else {
block_43:
        var_r0_5 = 0;
    }
    if (var_r0_5 == 0) {
        FIELD(FIELD(arg0, u8 **, 0xC), u8 **, 0x10C) = var_r31;
        var_r29_3 = lbl_800F54E0;
        var_r28 = 2;
    } else {
        var_r29_3 = lbl_800F54EC;
        var_r28 = 3;
    }
    temp_r3_3 = AT_strlen(var_r29_3);
    temp_r3_4 = PP_qdata(var_r29_3, temp_r3_3);
    **temp_r3_4 = temp_r3_3 - 1;
    PP_fsm_send(arg0, var_r28, FIELD(arg1, u8 *, 1), temp_r3_4);
    if ((s16) var_r28 == 3) {
        temp_r3_5 = FIELD(arg0, u8 *, 6);
        if (temp_r3_5 != 0) {
            FIELD(arg0, u8 *, 6) = (u8) (temp_r3_5 - 1);
        } else {
            PP_fsm_close(FIELD(arg0, u8 **, 0xC) + 4);
        }
    }
    return (s16) ((s16) var_r28 != 2);
}



s16 pap_check(u8 *arg0, u8 *arg1, s32 arg2) {
    s32 sp10;
    s16 temp_r27;
    s16 temp_r31;
    s16 var_r0;
    s16 var_r3;
    u8 *temp_r29;

    sp10 = arg2;
    temp_r29 = FIELD(arg0, u8 **, 0x30);
    if ((u8) FIELD(arg1, u8 *, 1) != (u8) FIELD(arg0, u8 *, 1)) {
        return -1;
    }
    if (PP_pullup(&sp10, &lbl_804D8B90, 1) != 1) {
        var_r0 = -1;
    } else {
        var_r0 = (s16) lbl_804D8B90;
    }
    if (var_r0 != -1) {
        if (var_r0 != 0) {
            temp_r31 = PP_len_p(sp10);
            temp_r27 = PP_dqdata(sp10, FIELD(AT_PppPapParam, s32 *, 8), var_r0);
            AT_PPP_AUTH_SetMessageLen(temp_r27);
            *(s32 *)((u8 *)FIELD(AT_PppPapParam, s32 *, 8) + temp_r27) = 0;
            var_r3 = 1;
            FIELD(temp_r29, s32 *, 8) = (s32) FIELD(AT_PppPapParam, s32 *, 8);
            if ((temp_r27 >= var_r0) && (var_r0 >= temp_r31)) {
                var_r3 = 0;
            }
            return var_r3;
        }
        AT_PPP_AUTH_SetMessageLen(0);
        return 0;
    }
    return -1;
}



u8 *pap_makereq(u8 *arg0) {
    s8 *temp_r29;
    u8 * temp_r29_3;
    s8 temp_r3_2;
    s8 temp_r3_3;
    u8 *temp_r29_2;
    u8 *temp_r31;
    u8 *temp_r3;

    temp_r31 = FIELD(arg0, u8 **, 0x30);
    if (((u32) FIELD(temp_r31, u32 *, 0) == 0U) || ((u32) FIELD(temp_r31, u32 *, 4) == 0U)) {
        return NULL;
    }
    temp_r3 = PP_alloc_mbuf_work(0);
    if (temp_r3 == NULL) {
        return NULL;
    }
    temp_r29 = FIELD(temp_r3, s8 **, 0);
    temp_r3_2 = AT_strlen(FIELD(temp_r31, u32 *, 0));
    *temp_r29 = temp_r3_2;
    temp_r29_2 = (u8 *) temp_r29 + 1;
    AT_memcpy((void*)(temp_r29_2), (const void*)(FIELD(temp_r31, u32 *, 0)), (u32)(temp_r3_2));
    temp_r29_3 = temp_r29_2 + temp_r3_2;
    temp_r3_3 = AT_strlen(FIELD(temp_r31, u32 *, 4));
    *temp_r29_3 = temp_r3_3;
    AT_memcpy((void*)(temp_r29_3 + 1), (const void*)(FIELD(temp_r31, u32 *, 4)), (u32)(temp_r3_3));
    FIELD(temp_r3, u16 *, 4) = (u16) (temp_r3_2 + temp_r3_3 + FIELD(temp_r3, u16 *, 4) + 2);
    return temp_r3;
}
