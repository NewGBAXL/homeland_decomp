/* AVE-TCP: ppp_sci (m2c draft; see docs/avetcp.md).
 * NONMATCHING: m2c draft. */
#include "avetcp/avetcp.h"

/* still largely m2c output: fields are reached by offset */
#define FIELD(expr, type_ptr, offset) (((type_ptr)(expr))[(offset) / sizeof(*(type_ptr)0)])
#define FIELD_B(expr, type_ptr, offset) (*(type_ptr)((s8*)(expr) + (offset)))

extern s16 lbl_804D6AB0;
extern s16 gPppoe;
extern s32 PP_sendThreadId;
extern s32 PP_fifoSemaId;
extern s32 lbl_804D8AF0;
extern s32 lbl_804D8AF4;
extern s32 sendbuf_wp;
extern s32 sendbuf_rp;
extern s32 gSendDataPendingSize;
extern s32 lbl_804D8B04;
extern s32 PP_ComDialResult;
extern u8 lbl_8048E4F8[];
extern void *lbl_804A1FE8[]; /* the PPP lock */
extern s32 lbl_804D8B08[2];
extern const char lbl_804D9F00[3];

s32 OSInitMessageQueue();
s32 OSIsThreadSuspended();
s32 OSReceiveMessage();
s32 OSSendMessage();
s32 AT_SignalSemaphore();
s32 AT_WaitSemaphore();
s32 AT_DeleteSemaphore();
s16 AT_CreateSemaphore();
s32 AT_WaitTaskWithMiliSec();
s32 AT_YieldExecution();
s32 AT_WakeUpTask();
s32 AT_SleepTask();
s32 AT_TerminateTask();
s32 AT_StartTask();
s32 AT_DeleteTask();
s16 AT_CreateTask();
u32 AT_strlen();
s32 AT_memset();
s16 pppoe_get_error(s16 n);
s16 pppoe_state();
s16 pppoe_proc();
s16 pppoe_send(s16 n, u8 *frame, s16 len);
s32 pppoe_close(s16 n);
s16 pppoe_open();
s32 MDMInit();
s32 MDMATCommand();
s32 MDMHangUp();
s32 MDMRecvSync();
s32 MDMSend();
s32 MDMSendBusy();
s32 MDMDial();
s32 MDMSetFWT();
s32 MDMConnectMode();
s32 MDMErrorCorrectMode();
s32 MDMCompressMode();
s32 MDMGetStatus();
s32 MDMWaitToneMode();

s32 PP_ComPppoeStatus(void);
void PP_sendThread(void);
s32 *popfromfifo(void);
u16 pushtofifo(s32 arg0, s32 arg1);
void dial_callback(s32 arg0);
void sendCallBack(s32 arg0);
s32 PP_ComDialStatus(void);
s32 PP_ComDial(u8 *arg0, s16 arg1);
s32 PP_ComMdmSetup(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4);
s32 PP_ComMdmWaitToneMode(s32 arg0);
void PP_Com_reflush(void);
s32 PP_ComLineSence(void);
s32 PP_ComReadedLen(u8 *arg0);
s32 PP_ComRead(s32 arg0, s32 arg1, u16 *arg2);
s32 PP_ComWrite(u16 arg0, s32 arg1);
void PP_ComClose(void);
s32 PP_ComOpen(u8 *arg0);
u32 PP_ComSetBuff(u8 *arg0, s32 arg1, u32 arg2);

s32 PP_ComPppoeStatus(void) {
    s16 temp_r3;

    if ((s16) gPppoe == 0) {
        return -1;
    }
    if (lbl_804D6AB0 < 0) {
        return -1;
    }
    temp_r3 = pppoe_get_error(lbl_804D6AB0);
    switch (temp_r3) {
    case 1:
        return 0xE;
    case 2:
        return 0xF;
    case 3:
        return 0x10;
    case 4:
        return 0x11;
    case 5:
        return 0x12;
    default:
        return 0;
    }
}


typedef struct AveSend {
    s32 mDev;
    s32 mLeft;
} AveSend;


void PP_sendThread(void) {
    s32 spC;
    s32 fill; /* stack filler: spC sits at 0xC in the original */
    AveSend *t;

loop_1:
    t = (AveSend *) popfromfifo();
    if (t == NULL) {
        AT_SleepTask();
        goto loop_1;
    }
loop_3:
    if (MDMSendBusy() != 0) {
        goto retry;
    }
    if (MDMSend(t->mDev, t->mLeft, sendCallBack) == 1) {
        goto receive;
    }
retry:
    AT_YieldExecution();
    goto loop_3;
receive:
    do {
        OSReceiveMessage(lbl_8048E4F8, &spC, 1);
        t->mLeft -= spC;
    } while (t->mLeft > 0);
    AT_YieldExecution();
    goto loop_1;
}



s32 *popfromfifo(void) {
    s32 temp_r4;

    AT_WaitSemaphore(PP_fifoSemaId);
    gSendDataPendingSize -= lbl_804D8B04;
    if ((s32) gSendDataPendingSize <= 0) {
        gSendDataPendingSize = 0;
        lbl_804D8B04 = 0;
        AT_SignalSemaphore(PP_fifoSemaId);
        return NULL;
    }
    temp_r4 = sendbuf_rp;
    if ((s32) (temp_r4 + gSendDataPendingSize) >= (s32) lbl_804D8AF4) {
        lbl_804D8B04 = lbl_804D8AF4 - temp_r4;
    } else {
        lbl_804D8B04 = gSendDataPendingSize;
    }
    if ((s32) lbl_804D8B04 > 0x200) {
        lbl_804D8B04 = 0x200;
    }
    sendbuf_rp += lbl_804D8B04;
    if ((s32) sendbuf_rp >= (s32) lbl_804D8AF4) {
        sendbuf_rp = 0;
    }
    lbl_804D8B08[0] = (s32) (lbl_804D8AF0 + temp_r4);
    lbl_804D8B08[1] = (s32) lbl_804D8B04;
    AT_SignalSemaphore(PP_fifoSemaId);
    return lbl_804D8B08;
}



u16 pushtofifo(s32 arg0, s32 arg1) {
    s32 unused0; /* frame filler */
    s32 temp_r0;
    s32 temp_r31;
    s32 temp_r30;
    s32 temp_r29;

    temp_r29 = PP_sendThreadId;
    AT_WaitSemaphore(PP_fifoSemaId);
    if ((s32) (lbl_804D8AF4 - gSendDataPendingSize) < arg1) {
        AT_SignalSemaphore(PP_fifoSemaId);
        if (OSIsThreadSuspended(temp_r29) == 1) {
            AT_WakeUpTask(PP_sendThreadId);
        }
        return 0;
    }
    temp_r0 = sendbuf_wp + arg1;
    if (temp_r0 >= (s32) lbl_804D8AF4) {
        temp_r30 = temp_r0 - lbl_804D8AF4;
        temp_r31 = arg1 - temp_r30;
        AT_memcpy((void*)(lbl_804D8AF0 + sendbuf_wp), (const void*)(arg0), (u32)(temp_r31));
        AT_memcpy((void*)(lbl_804D8AF0), (const void*)(arg0 + temp_r31), (u32)(temp_r30));
        sendbuf_wp = temp_r30;
    } else {
        AT_memcpy((void*)(lbl_804D8AF0 + sendbuf_wp), (const void*)(arg0), (u32)(arg1));
        sendbuf_wp += arg1;
    }
    gSendDataPendingSize += arg1;
    AT_SignalSemaphore(PP_fifoSemaId);
    if (OSIsThreadSuspended(temp_r29) == 1) {
        AT_WakeUpTask(PP_sendThreadId);
    }
    return 1;
}



void dial_callback(s32 arg0) {
    PP_ComDialResult = arg0;
}



void sendCallBack(s32 arg0) {
    OSSendMessage(lbl_8048E4F8, arg0, 0);
}



s32 PP_ComDialStatus(void) {
    switch (PP_ComDialResult) {
    case 3:
        return 0;
    case 2:
        return 2;
    case 0:
        return 3;
    case 4:
        return -1;
    case 1:
        return 8;
    case 5:
        return 9;
    case 6:
        return 0xA;
    case 7:
        return 0xB;
    default:
        return 1;
    }
}



s32 PP_ComDial(u8 *arg0, s16 arg1) {
    s32 mode;

    switch (arg1) {
    case 0:
        mode = 1;
        break;
    case 1:
        mode = 2;
        break;
    default:
        return -1;
    }
    PP_ComDialResult = 4;
    if (MDMDial(arg0, mode, dial_callback) != 1) {
        return -1;
    }
    return 0;
}



s32 PP_ComMdmSetup(s32 arg0, s32 arg1, s32 arg2, s32 n, s32 p) {
    s32 mode;
    s32 ok;
    u32 len;
    s32 r;

    ok = 1;
    switch (arg0) {
    case 1:
        mode = 1;
        break;
    case 2:
        mode = 2;
        break;
    case 3:
        mode = 3;
        break;
    case 4:
        mode = 4;
        break;
    case 5:
        mode = 5;
        break;
    case 0:
        mode = 2;
        break;
    default:
        ok = 0;
        break;
    }
    if (ok != 0 && MDMConnectMode(mode) != 1) {
        return -1;
    }
    ok = 1;
    switch (arg1) {
    case 1:
        mode = 1;
        break;
    case 2:
        mode = 2;
        break;
    case 3:
        mode = 3;
        break;
    case 0:
    default:
        ok = 0;
        break;
    }
    if (ok != 0 && MDMErrorCorrectMode(mode) != 1) {
        return -1;
    }
    ok = 1;
    switch (arg2) {
    case 1:
        mode = 1;
        break;
    case 2:
        mode = 2;
        break;
    case 3:
        mode = 3;
        break;
    case 4:
        mode = 4;
        break;
    case 0:
    default:
        ok = 0;
        break;
    }
    if (ok != 0 && MDMCompressMode(mode) != 1) {
        return -1;
    }
    for (; n != 0; n--) {
        len = AT_strlen(p);
        if (len > 0x3F) {
            return -1;
        }
        r = MDMATCommand(p);
        if (r != 1 && r != -8) {
            return -1;
        }
        p = len + p;
        p += 1;
    }
    return 0;
}



s32 PP_ComMdmWaitToneMode(s32 arg0) {
    s32 var_r3;

    if (arg0 == 0) {
        var_r3 = 1;
    } else {
        var_r3 = 2;
    }
    if (MDMWaitToneMode(var_r3) == 1) {
        return 0;
    }
    return -1;
}



void PP_Com_reflush(void) {

}



s32 PP_ComLineSence(void) {
    s32 sp8[7]; /* the link status block MDMGetStatus fills */

    if ((s16) gPppoe != 0) {
        if (lbl_804D6AB0 < 0) {
            return 0;
        }
        pppoe_proc(0, 0, 0);
        if (pppoe_state(lbl_804D6AB0) == 4) {
            return 1;
        }
        return 0;
    }
    if (MDMGetStatus(sp8) == 3) {
        return 1;
    }
    return 0;
}



s32 PP_ComReadedLen(u8 *arg0) {
    *(u16 *)arg0 = 0;
    return 0;
}



s32 PP_ComRead(s32 arg0, s32 arg1, u16 *arg2) {
    s32 temp_r3;

    if ((s16) gPppoe != 0) {
        if (lbl_804D6AB0 < 0) {
            return 6;
        }
        temp_r3 = pppoe_proc(arg1, arg0, arg2);
        if (temp_r3 != lbl_804D6AB0) {
            return 6;
        }
        goto block_8;
    }
    temp_r3 = MDMRecvSync(arg1);
    if (temp_r3 < 0) {
        *arg2 = 0;
    } else {
        *arg2 = temp_r3;
    }
block_8:
    return 0;
}



s32 PP_ComWrite(u16 arg0, s32 arg1) {
    if ((s16) gPppoe != 0) {
        if (lbl_804D6AB0 < 0) {
            return 5;
        }
        if (pppoe_send(lbl_804D6AB0, (u8 *) arg1, arg0) < 0) {
            return 5;
        }
        goto block_7;
    }
    if (pushtofifo(arg1, arg0) == 0) {
        return 5;
    }
block_7:
    return 0;
}



void PP_ComClose(void) {
    s32 var_r31;

    if ((s16) gPppoe != 0) {
        if (lbl_804D6AB0 >= 0) {
            pppoe_close(lbl_804D6AB0);
            var_r31 = 0;
loop_3:
            AT_WaitTaskWithMiliSec(0xA);
            if ((pppoe_proc(0, 0, 0) >= 0) && (pppoe_state(lbl_804D6AB0) != -1)) {
                var_r31 += 1;
                if (var_r31 < 0x12C) {
                    goto loop_3;
                }
            }
            if (pppoe_state(lbl_804D6AB0) != -1) {
                pppoe_close(lbl_804D6AB0);
            }
            lbl_804D6AB0 = -1;
            goto block_10;
        }
    } else {
        AT_TerminateTask(PP_sendThreadId);
        AT_DeleteTask(PP_sendThreadId);
        AT_DeleteSemaphore(PP_fifoSemaId);
block_10:
        if ((u32) (MDMGetStatus(0) - 2) <= 1U) {
            MDMHangUp();
        }
    }
}


/* Empties the receive ring (0: done, -1: no ring). */
static inline s16 RingReset(void) {
    if (((u32) lbl_804D8AF0 == 0U) || ((s32) lbl_804D8AF4 == 0)) {
        return -1;
    }
    sendbuf_wp = 0;
    sendbuf_rp = 0;
    gSendDataPendingSize = 0;
    lbl_804D8B04 = 0;
    return 0;
}

typedef struct PppoeCfgArg { u8 unk0[0x1A]; s16 m1A; s32 *m1C; u32 m20; u32 m24; } PppoeCfgArg;


s32 PP_ComOpen(u8 *arg0) {
    PppoeCfgArg *c = (PppoeCfgArg *) arg0;
    u8 *gb;
    u8 *name;
    s32 r;

    gb = lbl_8048E4F8;
    if ((u32) lbl_804D8AF0 == 0U) {
        return 2;
    }
    if ((s16) c->m1A != 0) {
        gPppoe = 1;
        AT_memset(gb + 0x48, 0, 0x200);
        if ((u32) c->m20 != 0U) {
            AT_memcpy((void*)(gb + 0x48), (const void*)(c->m20), (u32)(AT_strlen(c->m20)));
        }
        if ((u32) c->m24 != 0U) {
            AT_memcpy((void*)(gb + 0x148), (const void*)(c->m24), (u32)(AT_strlen(c->m24)));
        }
        lbl_804D6AB0 = pppoe_open(gb + 0x48);
        if (lbl_804D6AB0 < 0) {
            return 2;
        }
    } else {
        gPppoe = 0;
        if (RingReset() < 0) {
            return 2;
        }
        if (c->m1C != NULL) {
            name = (u8 *)c->m1C;
        } else {
            name = (u8 *) lbl_804D9F00;
        }
        AT_SignalSemaphore(lbl_804A1FE8[0]);
        r = MDMInit(name);
        AT_WaitSemaphore(lbl_804A1FE8[0]);
        if (r == 1) {
            MDMSetFWT(5);
            OSInitMessageQueue(gb, gb + 0x20, 0xA);
            if (AT_CreateSemaphore(&PP_fifoSemaId) < 0) {
                return 2;
            }
            if (AT_CreateTask(PP_sendThread, &PP_sendThreadId) < 0) {
                return 2;
            }
            AT_StartTask(PP_sendThreadId);
        } else {
            return 2;
        }
    }
    return 0;
}



u32 PP_ComSetBuff(u8 *arg0, s32 arg1, u32 arg2) {
    u32 temp_r3;

    lbl_804D8AF0 = arg1;
    lbl_804D8AF4 = FIELD(arg0, s32 *, 0x10);
    temp_r3 = arg1;
    temp_r3 += lbl_804D8AF4;
    if (temp_r3 > arg2) {
        lbl_804D8AF0 = 0;
        lbl_804D8AF4 = 0;
        return 0U;
    }
    return temp_r3;
}
