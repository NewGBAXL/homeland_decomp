/* AVE-TCP: ppp_slhc_3 (m2c draft; see docs/avetcp.md).
 * NONMATCHING: m2c draft. */
#include "avetcp/avetcp.h"

/* The saved TCP/IP headers (0x84 bytes), copied as one struct. */
typedef struct VjSave {
    u32 w[0x21];
} VjSave;

/* still largely m2c output: fields are reached by offset */
#define FIELD(expr, type_ptr, offset) (((type_ptr)(expr))[(offset) / sizeof(*(type_ptr)0)])
#define FIELD_B(expr, type_ptr, offset) (*(type_ptr)((s8*)(expr) + (offset)))

extern s16 PPP_Executing;
extern s16 PPP_CloseRequest;
extern s16 PPP_OpenRequest;
extern s32 Timer_list_top;
extern u8 lbl_804A0E20[];
extern u8 AT_PppTaskParam[];

s32 AT_PPP_TASK_UnAssign();
s32 AT_PPP_TASK_Assign();
s32 AT_GetCurrentMiliSec();
s32 AT_SignalSemaphore();
s32 AT_WaitSemaphore();
s32 AT_WaitTaskWithMiliSec();
s32 AT_memcmp();
s32 ppp_close_sub();
s32 ppp_open_sub();
u16 PP_cksum();
s32 PP_ntohip();
s8 ** PP_htonip();
s8 ** PP_pushdown();
u16 PP_pullup();
u16 PP_len_p();
u8 * PP_put16();
s32 AT_PPP_Recv();

s32 PP_slhc_compress(u8 *arg0, s8 ***arg1, s16 arg2);
void PP_slhc_free(u32 arg0);
s32 *PP_slhc_init(s16 arg0, s16 arg1);
void AT_PPP_TASK_Term(void);
s32 AT_PPP_TASK_Init(void);
s32 PP_TimerDriverInitialize(void);
void AT_PppTimerTaskFunc(void);
void PP_timerproc(void);
void PP_set_timer(u8 *arg0, s32 arg1);
void PP_stop_timer(u8 *arg0);
void PP_start_timer(u8 *arg0);
u32 PP_ntohtcp(u8 *arg0, u8 *arg1);
u16 **PP_htontcp(u8 *arg0, s32 arg1, u8 *arg2);

s32 PP_slhc_compress(u8 *arg0, s8 ***arg1, s16 arg2) {
    u8 sp28[0x84]; /* the received headers (IP and TCP), one object: m2c had split it as sp28/sp40/sp60/sp68/sp84 */
    s16 temp_r22_2;
    s16 temp_r24_2;
    s16 var_r28;
    s32 temp_r24;
    s8 **temp_r3_2;
    s8 **temp_r3_4;
    s8 *temp_r3_3;
    s8 *temp_r3_5;
    u8 * var_r25;
    u8 * var_r3;
    u8 * var_r3_2;
    u8 * var_r3_3;
    u8 * var_r3_4;
    u8 * var_r3_5;
    s8 *var_r3_6;
    u16 temp_r22;
    u16 temp_r26_3;
    u16 temp_r3;
    u16 temp_r4;
    u16 temp_r4_2;
    u8 *temp_r26;
    u8 *temp_r26_2;
    u8 *temp_r5;
    u8 *temp_r6;
    u8 *var_r22;
    u8 *var_r31;

    var_r25 = lbl_804A0E20 + 0x11B8;
    var_r28 = 0;
    temp_r26 = (u8 *) (FIELD(arg0, s32 *, 0) + (FIELD(arg0, u8 *, 0xA) * 0x8C));
    var_r31 = FIELD(temp_r26, u8 **, 4);
    var_r22 = temp_r26;
    temp_r24 = PP_ntohip(sp28, lbl_804A0E20);
    if (((*(u8 *)(sp28 + 0x16)) != 6) || ((*(u16 *)(sp28 + 0xC)) != 0) || ((*(u8 *)(sp28 + 0x12)) != 0)) {
        if ((*(u8 *)(sp28 + 0x16)) != 6) {
            FIELD(arg0, s32 *, 0x10) += 1;
        } else {
            FIELD(arg0, s32 *, 0x14) += 1;
        }
        *arg1 = PP_htonip(sp28, *arg1, 1);
        return 0x40;
    }
    temp_r24_2 = temp_r24 + PP_ntohtcp((u8 *)((u8*)(sp28 + 0x40)), (u8 *)(arg1));
    if (((*(u8 *)((sp28 + 0x40) + 0x19)) != 0) || ((*(u8 *)((sp28 + 0x40) + 0x1A)) != 0) || ((*(u8 *)((sp28 + 0x40) + 0x18)) != 0) || ((*(u8 *)((sp28 + 0x40) + 0x16)) == 0)) {
        FIELD(arg0, s32 *, 0x14) += 1;
        *arg1 = (s8 **)PP_htontcp((u8 *)((u8*)(sp28 + 0x40)), (s32)(*arg1), (u8 *)(0));
        *arg1 = PP_htonip(sp28, *arg1, 1);
        return 0x40;
    }
loop_12:
    if (((*(u32 *)sp28) != (u32) FIELD(var_r31, u32 *, 8)) || ((*(u32 *)(sp28 + 0x4)) != (u32) FIELD(var_r31, u32 *, 0xC)) || ((*(u16 *)(sp28 + 0x40)) != (u16) FIELD(var_r31, u16 *, 0x48)) || ((*(u16 *)((sp28 + 0x40) + 0x2)) != (u16) FIELD(var_r31, u16 *, 0x4A))) {
        if (var_r31 != temp_r26) {
            var_r22 = (u8 *) (var_r31);
            var_r31 = FIELD(var_r31, u8 **, 4);
            FIELD(arg0, s32 *, 0x20) = (s32) (FIELD(arg0, s32 *, 0x20) + 1);
            goto loop_12;
        }
        FIELD(arg0, s32 *, 0x24) += 1;
        FIELD(arg0, u8 *, 0xA) = (u8) FIELD(var_r22, u8 *, 0);
        goto block_83;
    }
    if (var_r22 != temp_r26) {
        if (var_r31 == temp_r26) {
            FIELD(arg0, u8 *, 0xA) = (u8) FIELD(var_r22, u8 *, 0);
        } else {
            FIELD(var_r22, u8 **, 4) = (void *) FIELD(var_r31, u8 **, 4);
            FIELD(var_r31, u8 **, 4) = (void *) FIELD(temp_r26, u8 **, 4);
            FIELD(temp_r26, u8 **, 4) = var_r31;
        }
    }
    temp_r26_2 = (u8 *) (var_r31 + 0x48);
    if (((*(u8 *)(sp28 + 0x13)) == (u8) FIELD(var_r31, u8 *, 0x1B)) && ((*(u8 *)(sp28 + 0x17)) == (u8) FIELD(var_r31, u8 *, 0x1F)) && ((*(u16 *)(sp28 + 0x14)) == (u8) FIELD(var_r31, u8 *, 0x1C)) && ((*(u8 *)(sp28 + 0x11)) == (u8) FIELD(var_r31, u8 *, 0x19)) && ((*(u8 *)(sp28 + 0x15)) == (u8) FIELD(var_r31, u8 *, 0x1D)) && ((*(u8 *)((sp28 + 0x40) + 0x1B)) == (u8) FIELD(var_r31, u8 *, 0x63)) && (((*(u8 *)(sp28 + 0x17)) == 0) || (AT_memcmp((sp28 + 0x18), var_r31 + 0x20) == 0)) && (((*(u8 *)((sp28 + 0x40) + 0x1B)) == 0) || (AT_memcmp((sp28 + 0x5C), var_r31 + 0x64) == 0))) {
        if ((*(u8 *)((sp28 + 0x40) + 0x15)) != 0) {
            if (((*(u16 *)((sp28 + 0x40) + 0x10)) >= 0x100U) || ((*(u16 *)((sp28 + 0x40) + 0x10)) == 0)) {
                FIELD(lbl_804A0E20, s8 *, 0x11B8) = 0;
                var_r3 = PP_put16(var_r25 + 1);
            } else {
                FIELD(lbl_804A0E20, s8 *, 0x11B8) = (s8) (*(u16 *)((sp28 + 0x40) + 0x10));
                var_r3 = var_r25 + 1;
            }
            var_r25 = var_r3;
            var_r28 = 1;
            goto block_40;
        }
        if ((*(u16 *)((sp28 + 0x40) + 0x10)) == (u16) FIELD(temp_r26_2, u16 *, 0x10)) {
block_40:
            if ((temp_r4 = (*(u16 *)((sp28 + 0x40) + 0xC)) - FIELD(temp_r26_2, u16 *, 0xC)) != 0) {
                if ((temp_r4 >= 0x100U) || (temp_r4 == 0)) {
                    *var_r25 = 0;
                    var_r3_2 = PP_put16(var_r25 + 1, temp_r4);
                } else {
                    *var_r25 = (s8) temp_r4;
                    var_r3_2 = var_r25 + 1;
                }
                var_r25 = var_r3_2;
                var_r28 |= 2;
            }
            temp_r22 = (*(u16 *)((sp28 + 0x40) + 0x8)) - FIELD(temp_r26_2, s32 *, 8);
            if (temp_r22 != 0) {
                if (temp_r22 <= -1U) {
                    if ((temp_r22 >= 0x100U) || (temp_r22 == 0)) {
                        *var_r25 = 0;
                        var_r3_3 = PP_put16(var_r25 + 1, temp_r22);
                    } else {
                        *var_r25 = (s8) temp_r22;
                        var_r3_3 = var_r25 + 1;
                    }
                    var_r25 = var_r3_3;
                    var_r28 |= 4;
                    goto block_53;
                }
                goto block_83;
            }
block_53:
            temp_r26_3 = (*(u16 *)((sp28 + 0x40) + 0x4)) - FIELD(temp_r26_2, s32 *, 4);
            if (temp_r26_3 != 0) {
                if (temp_r26_3 <= -1U) {
                    if ((temp_r26_3 >= 0x100U) || (temp_r26_3 == 0)) {
                        *var_r25 = 0;
                        var_r3_4 = PP_put16(var_r25 + 1, temp_r26_3);
                    } else {
                        *var_r25 = (s8) temp_r26_3;
                        var_r3_4 = var_r25 + 1;
                    }
                    var_r25 = var_r3_4;
                    var_r28 |= 8;
                    goto block_60;
                }
                goto block_83;
            }
block_60:
            if ((u32) var_r28 <= 0xFU) {
                switch (var_r28) {
                case 1: case 2: case 3: case 4: case 5: case 6: case 7: case 9: case 10: case 13: case 14:
                    goto block_70;
                case 11: case 15:
                    goto block_83;
                case 0:
                    temp_r3 = FIELD(var_r31, u16 *, 0x10);
                    if ((*(u16 *)(sp28 + 0x8)) != temp_r3) {
                        if ((s32) temp_r3 != temp_r24_2) {
                            goto block_83;
                        }
                        goto block_70;
                    }
                    goto block_83;
                case 12:
                    if ((temp_r26_3 == temp_r22) && (temp_r26_3 == (u32) (FIELD(var_r31, u16 *, 0x10) - temp_r24_2))) {
                        var_r25 = lbl_804A0E20 + 0x11B8;
                        var_r28 = 0xB;
                    }
                    goto block_70;
                case 8:
                    if (temp_r26_3 == (u32) (FIELD(var_r31, u16 *, 0x10) - temp_r24_2)) {
                        var_r28 = 0xF;
                        var_r25 = lbl_804A0E20 + 0x11B8;
                    }
                    goto block_70;
                }
            } else {
block_70:
                if ((temp_r4_2 = (*(u16 *)(sp28 + 0xA)) - FIELD(var_r31, u16 *, 0x12)) != 1) {
                    if ((temp_r4_2 >= 0x100U) || (temp_r4_2 == 0)) {
                        *var_r25 = 0;
                        var_r3_5 = PP_put16(var_r25 + 1, temp_r4_2);
                    } else {
                        *var_r25 = (s8) temp_r4_2;
                        var_r3_5 = var_r25 + 1;
                    }
                    var_r25 = var_r3_5;
                    var_r28 |= 0x20;
                }
                if ((*(u8 *)((sp28 + 0x40) + 0x17)) != 0) {
                    var_r28 |= 0x10;
                }
                *(VjSave *)(var_r31 + 8) = *(VjSave *)sp28; /* the saved headers, one struct copy */
                temp_r22_2 = var_r25 - (lbl_804A0E20 + 0x11B8);
                if ((arg2 == 0) || ((u8) FIELD(arg0, u8 *, 0xB) != (u8) FIELD(var_r31, u8 *, 0))) {
                    temp_r3_2 = PP_pushdown(*arg1, temp_r22_2 + 4);
                    *arg1 = temp_r3_2;
                    temp_r3_3 = *temp_r3_2;
                    FIELD(temp_r3_3, s8 *, 0) = var_r28 | 0x40;
                    FIELD(temp_r3_3, u8 *, 1) = (u8) FIELD(var_r31, u8 *, 0);
                    var_r3_6 = temp_r3_3 + 2;
                    FIELD(arg0, u8 *, 0xB) = (u8) FIELD(var_r31, u8 *, 0);
                } else {
                    temp_r3_4 = PP_pushdown(*arg1, temp_r22_2 + 3);
                    *arg1 = temp_r3_4;
                    temp_r3_5 = *temp_r3_4;
                    *temp_r3_5 = (s8) var_r28;
                    var_r3_6 = temp_r3_5 + 1;
                }
                PP_put16(var_r3_6, (*(u16 *)((sp28 + 0x40) + 0xE)));
                AT_memcpy(var_r3_6, lbl_804A0E20 + 0x11B8, temp_r22_2);
                FIELD(arg0, s32 *, 0x1C) += 1;
                return 0x80;
            }
        } else {
            goto block_83;
        }
    } else {
block_83:
        (*(u8 *)(sp28 + 0x16)) = FIELD(var_r31, u8 *, 0);
        *(VjSave *)(var_r31 + 8) = *(VjSave *)sp28; /* the saved headers, one struct copy */
        FIELD(arg0, u8 *, 0xB) = (u8) FIELD(var_r31, u8 *, 0);
        FIELD(arg0, s32 *, 0x18) += 1;
        *arg1 = (s8 **)PP_htontcp((u8 *)((u8*)(sp28 + 0x40)), (s32)(*arg1), (u8 *)(0));
        *arg1 = PP_htonip(sp28, *arg1, 1);
        return 0x70;
    }
}



void PP_slhc_free(u32 arg0) {
    if (arg0 == 0) {
        return;
    }
}


/* VJ compression state (RFC 1144's struct slcompress). */
typedef struct VjCstate {
    /* 0x00 */ u8 mId;
    /* 0x04 */ struct VjCstate* mNext;
    /* 0x08 */ u8 unk8[0x84];
} VjCstate;

typedef struct VjComp {
    /* 0x000 */ VjCstate* mTstate; /* the send states (a ring) */
    /* 0x004 */ VjCstate* mRstate; /* the receive states */
    /* 0x008 */ u8 mTslotLimit;
    /* 0x009 */ u8 mRslotLimit;
    /* 0x00A */ u8 mLastRecv;
    /* 0x00B */ u8 mLastXmit;
    /* 0x00C */ u8 mFlags;
    /* 0x00D */ u8 unkD[0x2B];
    /* 0x038 */ VjCstate mRstates[16];
    /* 0x8F8 */ VjCstate mTstates[16];
} VjComp;


s32 *PP_slhc_init(s16 arg0, s16 arg1) {
    VjCstate* tstate;
    s16 i;
    VjComp* comp = (VjComp*)lbl_804A0E20;

    if (arg0 > 0 && arg0 <= 16) {
        comp->mRstate = comp->mRstates;
        comp->mRslotLimit = arg0 - 1;
    }
    if (arg1 > 0 && arg1 <= 16) {
        comp->mTstate = comp->mTstates;
        comp->mTslotLimit = arg1 - 1;
    }
    comp->mLastRecv = 0;
    comp->mLastXmit = 0xFF;
    comp->mFlags = 0xFF;
    if (arg1 > 0) {
        tstate = comp->mTstate;
        for (i = comp->mTslotLimit; i > 0; i--) {
            tstate[i].mId = i;
            tstate[i].mNext = &tstate[i - 1];
        }
        tstate[0].mNext = &tstate[comp->mTslotLimit];
        tstate[0].mId = 0;
    }
    return (s32 *)comp;
}
