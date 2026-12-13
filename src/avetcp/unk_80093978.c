/* AVE-TCP: the IP and TCP core (unk_80093978; see docs/avetcp.md). IP
 * fragment reassembly (entries tagged "FPK", pieces "FRG"), the IP input
 * thread and its message handlers, the checksum, the timer tasks, then the
 * TCP connection machinery: input (fn_80096910), output and
 * retransmission (fn_80095930), the connection table and the per-call
 * entry points. Names are placeholders.
 * NONMATCHING: m2c draft, partly cleaned up. */
#include "avetcp/avetcp.h"

/* This file is still largely m2c output: fields are reached by offset. */
#define FIELD(expr, type_ptr, offset) (((type_ptr)(expr))[(offset) / sizeof(*(type_ptr)0)])
#define FIELD_B(expr, type_ptr, offset) (*(type_ptr)((s8*)(expr) + (offset)))

/* the draft passes raw addresses to the typed helpers */
#define fn_8008190C(a, b, c) fn_8008190C((BufCursor*)(a), (BufCursor*)(b), (c))
#define fn_800817EC(a, b) fn_800817EC((BufCursor*)(a), (b))
#define fn_80074960(a, b, c) fn_80074960((void*)(a), (const void*)(b), (c))

extern u8 lbl_804A2360[];
extern u8 lbl_804A2378[];

s32 fn_80073274();
s32 fn_80073278();
s32 fn_80073480();
s32 fn_80073484();
s32 fn_80073924();
s32 fn_800739C0();
s32 fn_80073DF8();
s32 fn_80073E4C();
s32 fn_80073E7C();
s32 fn_80073F28();
s32 fn_80074084();
s16 fn_800740D4();
s32 fn_80074188();
s32 fn_800741A8();
s32 fn_800741C8();
s16 fn_80074290();
s32 fn_8007439C();
s32 fn_800743CC();
s32 fn_80074508();
s32 fn_8007456C();
s32 fn_800745A8();
s32 fn_800745C8();
s16 fn_80074614();
s32 fn_80074940();
s32 fn_800814A0();
u32 fn_80081840();
s32 fn_800818DC();
s32 fn_800818FC();
s32 fn_80081BF8();
u8 * fn_80081C44();
s32 fn_80084C44();
s32 fn_8008801C();
s32 fn_800886D4();
s16 fn_80088A30();
u16 fn_80088AB4(); /* the checksum */
s16 fn_80088B20();
s16 fn_80088C18();
s16 fn_80088C80();
s16 fn_80088CF8();
s16 fn_80088D58();
s16 fn_80088DC0();
s16 fn_80088E50();
s32 fn_80090698();
s16 fn_80090850();
s32 fn_8009A4D0();
s32 fn_8009A860();
s32 fn_8009A948();
s32 fn_8009B058();
s32 fn_8009B73C();
s32 fn_8009BB54();
s32 fn_8009C314();
s32 fn_8009DFD8();
s32 fn_8009E410();
s32 fn_8009EB78();
s32 fn_8009F018();

s32 fn_80093978(void);
s32 fn_800939C8(void);
s32 fn_80093AD4(u8 *arg0);
u8 *fn_80093B3C(u8 *arg0, u16 arg1, u16 arg2, s8 arg3, u32 arg4, s32 arg5, u16 arg6, u8 arg7, s16 arg_sp8);
u8 *fn_80093C78(u8 *arg0, u8 *arg1, u16 arg2, u16 arg3, u16 arg4, u8 arg5, s16 arg6);
void fn_80094154(void);
s32 fn_80094270(u8 *arg0);
/* IP reassembly: the list of datagrams being put together, and the
 * fragments each one holds (0x18 bytes). */
typedef struct ReasmFrag {
    u8 mTag[4];                /* 0x00: 'F' 'R' 'G' and its index */
    s16 mUsed;                 /* 0x04 */
    u8 unk6[2];
    u8 mBuf[0xC];              /* 0x08: the fragment's buffer */
    struct ReasmFrag *mNext;   /* 0x14 */
} ReasmFrag;

typedef struct ReasmEntry {
    u8 mTag[4];                /* 0x00: 'F' 'P' 'K' and its index */
    s16 mUsed;                 /* 0x04 */
    u8 unk6[2];
    u8 mAddr[0x14];            /* 0x08: the sender (an AveAddr) */
    u32 mId;                   /* 0x1C */
    s16 m20;                   /* 0x20 */
    u8 mTtl;                   /* 0x22: the timer ticks left */
    u8 m23;                    /* 0x23 */
    s16 m24;                   /* 0x24 */
    u8 unk26[2];
    struct ReasmEntry *mNext;  /* 0x28 */
    ReasmFrag *mFrags;         /* 0x2C */
    s32 m30;                   /* 0x30 */
} ReasmEntry;

typedef struct ReasmState {
    s16 mCount;                /* 0x00 */
    s16 mFragCount;            /* 0x02 */
    u8 unk4[4];
    ReasmEntry *mEntries;      /* 0x08 */
    ReasmFrag *mFragPool;      /* 0x0C */
    ReasmEntry *mHead;         /* 0x10 */
    ReasmEntry *mTail;         /* 0x14 */
} ReasmState;

s32 fn_8009436C(s32 arg0, u32 arg1);
u8 *fn_80094458(u8 *addr, u32 id, s8 ttl);
s32 fn_800945E8(u8 *arg0);
s32 fn_80094698(void);
u16 fn_80094760();
void fn_800948FC(void);
void fn_80094930(void);
s32 fn_80094978(void);
s32 fn_80094A00(void);
void fn_80094B04(void);
void fn_80094B68(void);
s32 fn_80094C80(void (*arg0)());
s32 fn_80094D08(s32 arg0, s16 arg1, void (*arg2)());
void fn_80094E5C(s32 arg0, s16 arg1, s16 arg2, s16 arg3, s16 arg4);
void fn_80094EA4(void);
s32 fn_80094F64(u16 arg0);
s32 fn_80094FD4(u16 arg0, u32 arg1);
s32 fn_8009507C(void);
s32 fn_800950D4(void);
void fn_80095270(void);
void fn_8009541C(u8 *arg0, s16 arg1);
void fn_80095538(void);
s32 fn_80095628(u8 *arg0, s16 arg1);
void fn_80095918(u8 *arg0);
s16 fn_80095930(u8 *arg0);
s16 fn_80096358(u8 *arg0, u8 *arg1, u16 arg2, u16 arg3, s32 arg4, s32 arg5, s8 arg6);
u8 *fn_80096544(u8 *arg0);
s16 fn_800966A8(u8 *arg0);
u8 *fn_800966F8(u8 *arg0, u16 *arg1, u8 *arg2, u8 *arg3);
/* A TCP header as copied out of a segment (0x14 bytes). */
typedef struct TcpHdr {
    /* 0x00 */ u16 mSrcPort;
    /* 0x02 */ u16 mDstPort;
    /* 0x04 */ u32 mSeq;
    /* 0x08 */ u32 mAck;
    /* 0x0C */ u8 mOffset;  /* the header length in words, << 4 */
    /* 0x0D */ u8 mFlags;   /* FIN 1, SYN 2, RST 4, PSH 8, ACK 0x10, URG 0x20 */
    /* 0x0E */ u16 mWindow;
    /* 0x10 */ u16 mSum;
    /* 0x12 */ u16 mUrgent;
} TcpHdr;

s32 fn_80096910(u8 *arg0, u8 *arg1, u8 *arg2);
s32 fn_80098064(u8 *arg0, u8 *arg1, s16 arg2, u8 *arg3);
void fn_80098254(u8 *arg0, s16 arg1, s32 arg2, s32 arg3);
s16 fn_80098304(u8 *arg0);
void fn_80098320(u8 *arg0);
void fn_80098334(u8 *arg0, s32 arg1, s32 arg2);
s32 fn_800983FC(Tcb *t, s32 *start, s32 *end);
s16 fn_800984C0(u8 *arg0, s32 arg1);
void fn_80098520(u8 *arg0, u8 *arg1, u8 *arg2, s16 arg3);
s16 fn_80098AF4(s16 arg0);
s32 fn_80098B70(s16 arg0, u16 arg1);
s32 fn_80098CC4(s16 arg0, s32 arg1, s32 arg2, s32 arg3);
s32 fn_80098DE0(s16 arg0, u8 *arg1, u8 arg3);
s32 fn_80098F0C(s16 arg0, s16 arg1, u32 *arg2);
s32 fn_8009919C(s16 arg0, s16 arg1, s32 *arg2);
s32 fn_800993A4(s16 arg0, s16 *arg1, s16 *arg2, s32 *arg3, s32 *arg4);
s32 fn_800994B4(s16 arg0, s32 arg1, s32 arg2, u16 *arg3, u16 *arg4);
s32 fn_800995A0(s16 arg0);
s16 fn_8009964C(s16 arg0);
s16 fn_8009976C(s16 arg0);
void fn_80099818(s16 arg0, u8 *arg1, u8 *arg2);
s32 fn_80099878(s16 arg0, u8 *arg1, s16 arg2, s16 arg3);
s16 fn_80099968(s16 arg0, s32 arg1, s16 arg2);
s32 fn_80099BAC(s16 arg0);
s32 fn_80099C00(s16 arg0, s32 arg1, s32 arg2);
s32 fn_80099D1C(s16 arg0, u8 *arg1, u16 arg2);
s16 fn_80099EB8(void);
void fn_80099FE0(s16 arg0);
u16 fn_8009A158(void);
s32 fn_8009A268(s16 arg0);
s32 fn_8009A2B8(u8 *arg0);
s32 fn_8009A308(u8 *arg0);
s16 fn_8009A358(u8 *arg0);
s16 fn_8009A3E8(u8 *arg0);
s32 fn_8009A468(u8 *arg0);
s32 fn_8009A470(u8 *arg0);
s32 fn_8009A478(u8 *arg0);
s32 fn_8009A49C(u8 *arg0);
s32 fn_8009A4AC(u8 *arg0);

s32 fn_80093978(void) {
    u8 *p = lbl_804A2360;

    fn_80094C80(fn_80094154);
    fn_80073480(p);
    ((s16 *) p)[0] = 0;
    ((s16 *) p)[1] = 0;
    return 0;
}

/* Sets up IP reassembly: clears and tags the datagram and fragment
 * pools and starts the reassembly timer. */
s32 fn_800939C8(void) {
    ReasmState *st = (ReasmState *)lbl_804A2360;
    s16 i;
    ReasmEntry *e;
    ReasmFrag *f;

    fn_80073484(lbl_804A2360);
    st->mTail = NULL;
    st->mHead = NULL;
    for (i = 0, e = st->mEntries; i < st->mCount; i++, e++) {
        fn_80074940(e, 0, 0x34);
        e->mTag[0] = 'F';
        e->mTag[1] = 'P';
        e->mTag[2] = 'K';
        e->mTag[3] = (s8)i;
        e->mUsed = 0;
    }
    for (i = 0, f = st->mFragPool; i < st->mFragCount; i++, f++) {
        fn_80074940(f, 0, 0x18);
        f->mTag[0] = 'F';
        f->mTag[1] = 'R';
        f->mTag[2] = 'G';
        f->mTag[3] = (s8)i;
        f->mUsed = 0;
    }
    fn_80094D08(0x3E8, 1, fn_80094154);
    return 0;
}

s32 fn_80093AD4(u8 *arg0) {
    u32 i;

    for (i = 0; i < *(u32 *)(arg0 + 4); i++) {
        fn_800814A0(arg0 + i * 0xC + 0x10);
    }
    return 0;
}

u8 *fn_80093B3C(u8 *arg0, u16 arg1, u16 arg2, s8 arg3, u32 arg4, s32 arg5, u16 arg6, u8 arg7, s16 arg_sp8) {
    u8 *tbl;
    s16 i;
    u8 *r;
    u8 *e;

    tbl = lbl_804A2360;
    for (i = 0, e = *(u8 **)(tbl + 0x10); e != NULL && i < *(s16 *)tbl; e = *(u8 **)(e + 0x28), i++) {
        if ((s16)fn_80088DC0(e + 8, arg5) == 0 && *(u32 *)(e + 0x1C) == arg4) {
            r = fn_80093C78(e, arg0, arg1, arg6, arg2, arg7, arg_sp8);
            if (r == NULL) {
                return NULL;
            }
            fn_8009436C(arg5, arg4);
            return r;
        }
    }
    e = (u8 *)fn_80094458((u8 *)arg5, arg4, arg3);
    if (e == NULL) {
        return NULL;
    }
    r = fn_80093C78(e, arg0, arg1, arg6, arg2, arg7, arg_sp8);
    if (r == NULL) {
        return NULL;
    }
    fn_8009436C(arg5, arg4);
    return r;
}

u8 *fn_80093C78(u8 *arg0, u8 *arg1, u16 arg2, u16 arg3, u16 arg4, u8 arg5, s16 arg6) {
    s32 sp1C;
    s16 temp_r23;
    s16 var_r0;
    s16 var_r25;
    s16 var_r27_2;
    s16 var_r28;
    s16 var_r4;
    s16 var_r4_2;
    s16 var_r4_4;
    s16 var_r5;
    s16 var_r7;
    u8 *var_r22;
    u16 temp_r0_2;
    u16 temp_r3_3;
    u16 temp_r5;
    u16 var_r6_2;
    u8 *temp_r0;
    u8 *temp_r26;
    u8 *temp_r3;
    u8 *temp_r3_2;
    u8 *temp_r3_4;
    u8 *var_r27;
    u8 *var_r29;
    u8 *var_r3;
    u8 *var_r3_2;
    u8 *var_r4_3;
    u8 *var_r6;
    u8 *var_r7_2;

    var_r22 = arg1;
    if (arg3 == 0) {
        FIELD(arg0, u16 *, 0x20) = arg2;
        FIELD(arg0, s16 *, 0x24) = arg6;
    } else {
        var_r22 += arg2;
    }
    var_r3 = FIELD(lbl_804A2360, u8 **, 0xC);
    var_r4 = 0;
loop_7:
    if (var_r4 >= (s16) FIELD(lbl_804A2360, s16 *, 2)) {
        var_r3 = NULL;
    } else if ((s16) FIELD(var_r3, s16 *, 4) == 0) {
        FIELD(var_r3, s16 *, 4) = 1;
        FIELD(var_r3, s16 *, 0x10) = 0;
        FIELD(var_r3, s16 *, 0x12) = 0;
        FIELD(var_r3, s32 *, 0x14) = 0;
    } else {
        var_r3 += 0x18;
        var_r4 += 1;
        goto loop_7;
    }
    var_r27 = var_r3;
    if (var_r27 == NULL) {
        fn_800945E8(arg0);
        var_r3_2 = FIELD(lbl_804A2360, u8 **, 0xC);
        var_r4_2 = 0;
loop_14:
        if (var_r4_2 >= (s16) FIELD(lbl_804A2360, s16 *, 2)) {
            var_r3_2 = NULL;
        } else if ((s16) FIELD(var_r3_2, s16 *, 4) == 0) {
            FIELD(var_r3_2, s16 *, 4) = 1;
            FIELD(var_r3_2, s16 *, 0x10) = 0;
            FIELD(var_r3_2, s16 *, 0x12) = 0;
            FIELD(var_r3_2, s32 *, 0x14) = 0;
        } else {
            var_r3_2 += 0x18;
            var_r4_2 += 1;
            goto loop_14;
        }
        var_r27 = var_r3_2;
        if (var_r27 == NULL) {
            return NULL;
        }
        goto block_18;
    }
block_18:
    FIELD(var_r27, u16 *, 0x10) = arg3;
    FIELD(var_r27, u16 *, 0x12) = arg4;
    fn_800818FC(&sp1C, var_r22);
    if (arg3 == 0) {
        temp_r23 = arg4 + arg2;
        if (fn_80090850(var_r27 + 8, temp_r23, 2) < 0) {
            fn_800945E8(arg0);
            if (fn_80090850(var_r27 + 8, temp_r23, 2) < 0) {
                FIELD(var_r27, s16 *, 4) = 0;
                FIELD(var_r27, u8 **, 0x14) = NULL;
                return NULL;
            }
        }
        fn_8008190C(var_r27 + 8, &sp1C, temp_r23);
        goto block_27;
    }
    if (fn_80090850(var_r27 + 8, (s16) arg4, 2) < 0) {
        fn_800945E8(arg0);
        if (fn_80090850(var_r27 + 8, (s16) arg4, 2) < 0) {
            FIELD(var_r27, s16 *, 4) = 0;
            FIELD(var_r27, u8 **, 0x14) = NULL;
            return NULL;
        }
    }
    fn_8008190C(var_r27 + 8, &sp1C, (s16) arg4);
block_27:
    FIELD(var_r27, u8 **, 0x14) = NULL;
    var_r4_3 = FIELD(arg0, u8 **, 0x2C);
    if (var_r4_3 == NULL) {
        FIELD(arg0, u8 **, 0x30) = var_r27;
        FIELD(arg0, u8 **, 0x2C) = var_r27;
        goto block_44;
    }
    temp_r3_2 = FIELD(arg0, u8 **, 0x30);
    if ((temp_r5 = FIELD(var_r27, u16 *, 0x10)) > (u16) FIELD(temp_r3_2, u16 *, 0x10)) {
        FIELD(temp_r3_2, u8 **, 0x14) = var_r27;
        FIELD(arg0, u8 **, 0x30) = var_r27;
        goto block_44;
    }
    if (temp_r5 < (u16) FIELD(var_r4_3, u16 *, 0x10)) {
        FIELD(var_r27, u8 **, 0x14) = var_r4_3;
        FIELD(arg0, u8 **, 0x2C) = var_r27;
        goto block_44;
    }
    temp_r0 = FIELD(var_r4_3, u8 **, 0x14);
    var_r7 = FIELD(lbl_804A2360, s16 *, 2);
    var_r6 = temp_r0;
    if (temp_r0 == NULL) {
        fn_800814A0(var_r27 + 8);
        FIELD(var_r27, s16 *, 4) = 0;
        FIELD(var_r27, u8 **, 0x14) = NULL;
        return NULL;
    }
loop_42:
    if ((var_r6 != NULL) && (var_r7 > 0)) {
        temp_r3_3 = FIELD(var_r4_3, u16 *, 0x10);
        if ((temp_r5 > temp_r3_3) && (temp_r5 < (u16) FIELD(var_r6, u16 *, 0x10))) {
            FIELD(var_r27, u8 **, 0x14) = var_r6;
            FIELD(var_r4_3, u8 **, 0x14) = var_r27;
        } else if (temp_r5 == temp_r3_3) {
            fn_800814A0(var_r27 + 8);
            FIELD(var_r27, s16 *, 4) = 0;
            FIELD(var_r27, u8 **, 0x14) = NULL;
        } else {
            var_r4_3 = FIELD(var_r4_3, u8 **, 0x14);
            var_r7 -= 1;
            var_r6 = FIELD(var_r6, u8 **, 0x14);
            goto loop_42;
        }
    }
block_44:
    if ((u8) FIELD(arg0, u8 *, 0x23) == 0) {
        if (arg5 != 0) {
            return NULL;
        }
        FIELD(arg0, u8 *, 0x23) = 1U;
        goto block_48;
    }
block_48:
    var_r6_2 = 0;
    var_r7_2 = FIELD(arg0, u8 **, 0x2C);
    var_r4_4 = FIELD(lbl_804A2360, s16 *, 2);
    var_r5 = 0;
loop_54:
    if ((var_r7_2 == NULL) || (var_r4_4 <= 0)) {
        var_r0 = 0;
    } else if ((u16) FIELD(var_r7_2, u16 *, 0x10) != var_r6_2) {
        var_r0 = -1;
    } else {
        var_r5 += 1;
        if (var_r5 > (s16) FIELD(lbl_804A2360, s16 *, 4)) {
            var_r0 = -1;
        } else {
            temp_r0_2 = FIELD(var_r7_2, u16 *, 0x12);
            var_r4_4 -= 1;
            var_r7_2 = FIELD(var_r7_2, u8 **, 0x14);
            var_r6_2 += (s32) temp_r0_2 / 8;
            goto loop_54;
        }
    }
    if (var_r0 < 0) {
        return NULL;
    }
    temp_r3 = fn_80081C44();
    if (temp_r3 == NULL) {
        fn_80094698();
        return NULL;
    }
    FIELD(temp_r3, s32 *, 4) = 0;
    temp_r26 = temp_r3 + 0x18;
    var_r25 = 0;
    FIELD(temp_r3, s32 *, 8) = 0;
    var_r27_2 = 0;
    var_r29 = FIELD(arg0, u8 **, 0x2C);
    var_r28 = FIELD(lbl_804A2360, s16 *, 2);
loop_66:
    if ((var_r29 != NULL) && (var_r28 > 0)) {
        if (var_r27_2 == 0) {
            fn_80074960(temp_r3 + 0x10, var_r29 + 8, 8);
            FIELD(temp_r3, s32 *, 4) = 1;
            var_r27_2 += 1;
            FIELD(temp_r3, s32 *, 8) = (s32) FIELD(arg0, u16 *, 0x20);
            FIELD(temp_r3, s16 *, 0xC) = (s16) FIELD(arg0, u16 *, 0x20);
            fn_80074960(temp_r26 + 4, var_r29 + 8, 8);
            var_r25 = 2;
            FIELD(temp_r3, s32 *, 4) += 1;
            FIELD(temp_r3, s32 *, 8) += FIELD(var_r29, u16 *, 0x12);
            FIELD(temp_r3, s16 *, 0x18) = (s16) FIELD(var_r29, u16 *, 0x12);
            fn_800817EC(temp_r26 + 4, FIELD(arg0, u16 *, 0x20));
        } else {
            fn_80074960(temp_r3 + ((var_r25 * 0xC) + 0x10), var_r29 + 8, 8);
            FIELD(temp_r3, s32 *, 4) += 1;
            var_r25 += 1;
            FIELD(temp_r3, s32 *, 8) += FIELD(var_r29, u16 *, 0x12);
            *(temp_r3 + ((var_r27_2 * 0xC) + 0xC)) = (s16) FIELD(var_r29, u16 *, 0x12);
        }
        temp_r3_4 = var_r29;
        var_r29 = FIELD(var_r29, u8 **, 0x14);
        FIELD(temp_r3_4, s16 *, 4) = 0;
        var_r28 -= 1;
        var_r27_2 += 1;
        FIELD(temp_r3_4, s32 *, 0x14) = 0;
        goto loop_66;
    }
    return temp_r3;
}

/* The reassembly timer: drops the datagrams whose time has run out. */
void fn_80094154(void) {
    ReasmState *st = (ReasmState *)lbl_804A2360;
    ReasmEntry *e;
    ReasmEntry *prev;
    s16 i;
    ReasmEntry *dead;
    s16 k;
    ReasmFrag *f;
    ReasmFrag *fd;
    ReasmEntry **head = &st->mHead;
    ReasmEntry **tail = &st->mTail;

    prev = NULL;
    for (i = 0, e = *head; e != NULL && i < st->mCount; i++) {
        if (e->mTtl != 0) {
            e->mTtl--;
        }
        if (e->mTtl != 0) {
            prev = e;
            e = e->mNext;
        } else {
            fn_80094270((u8 *)e);
            for (k = 0, f = e->mFrags; f != NULL && k < st->mFragCount; k++) {
                fd = f;
                f = f->mNext;
                fn_800814A0(fd->mBuf);
                fd->mUsed = 0;
                fd->mNext = NULL;
            }
            if (prev != NULL) {
                prev->mNext = e->mNext;
            } else {
                *head = e->mNext;
            }
            if (*tail == e) {
                *tail = prev;
            }
            dead = e;
            e = e->mNext;
            dead->mUsed = 0;
            dead->mNext = NULL;
            dead->m24 = 0;
        }
    }
}

/* An ICMP error's type, code and unused word. */
typedef struct IcmpHead {
    u8 mType;
    u8 mCode;
    s32 mRest;
} IcmpHead;

/* The fields of a failed send that the ICMP error is built from. */
typedef struct ErrSend {
    /* 0x00 */ u8 unk0[8];
    /* 0x08 */ s32 mKind;
    /* 0x0C */ u8 unkC[0x14];
    /* 0x20 */ u16 mHeadLen;
    /* 0x22 */ u8 unk22[2];
    /* 0x24 */ s16 mIf;
    /* 0x26 */ u8 unk26[6];
    /* 0x2C */ u8 *mPkt;
} ErrSend;

s32 fn_80094270(u8 *arg0) {
    ErrSend *e = (ErrSend *)arg0;
    IcmpHead head;
    IcmpHead unreach;
    u8 *buf;
    s32 len;

    if (e->mPkt == NULL) {
        return 0;
    }
    if (FIELD(e->mPkt, u16 *, 0x10) != 0) {
        return 0;
    }
    buf = (u8 *)fn_80081840(e->mPkt + 8);
    if (buf == NULL) {
        return -1;
    }
    len = e->mHeadLen + FIELD(e->mPkt, u16 *, 0x12);
    switch (e->mKind) {
    case 4:
        head.mType = 0xB;
        head.mCode = 1;
        head.mRest = 0;
        return fn_8008801C(&head, buf, len, e->mIf);
    case 6:
        unreach.mType = 3;
        unreach.mCode = 1;
        unreach.mRest = 0;
        return fn_800886D4(&unreach, buf, len, e->mIf);
    case 5:
    default:
        return -1;
    }
}

s32 fn_8009436C(s32 arg0, u32 arg1) {
    ReasmState *st;
    ReasmEntry **head;
    s16 i;
    ReasmEntry *e;
    ReasmEntry *prev;

    st = (ReasmState *) lbl_804A2360;
    head = &st->mHead;
    if (st->mHead == 0) {
        return -1;
    }
    e = st->mHead;
    prev = 0;
    i = 0;
    while (e != 0 && i < st->mCount) {
        if (fn_80088DC0(e->mAddr, arg0) == 0 && e->mId == arg1) {
            if (prev != 0) {
                prev->mNext = e->mNext;
            } else {
                *head = e->mNext;
            }
            if (st->mTail == e) {
                st->mTail = prev;
            }
            e->mUsed = 0;
            e->mNext = 0;
            e->m24 = 0;
            return 0;
        }
        prev = e;
        e = e->mNext;
        i++;
    }
    return -1;
}

/* Takes a free datagram entry (cleared), or NULL. */
static inline ReasmEntry *ReasmAlloc(ReasmState *st) {
    ReasmEntry *e = st->mEntries;
    s16 i;

    for (i = 0; i < st->mCount; i++, e++) {
        if (e->mUsed == 0) {
            e->mUsed = 1;
            e->m20 = 0;
            e->mId = 0;
            fn_80074940(e->mAddr, 0, 0x14);
            e->mTtl = 0;
            e->m23 = 0;
            e->mNext = NULL;
            e->m30 = 0;
            e->mFrags = NULL;
            return e;
        }
    }
    return NULL;
}

/* Starts reassembling a datagram from addr with id: a new entry (freeing
 * everything to make room if need be) at the end of the list. */
u8 *fn_80094458(u8 *addr, u32 id, s8 ttl) {
    ReasmState *st = (ReasmState *)lbl_804A2360;
    ReasmEntry *e;

    e = ReasmAlloc(st);
    if (e == NULL) {
        fn_80094698();
        e = ReasmAlloc(st);
        if (e == NULL) {
            return NULL;
        }
    }
    if (st->mHead == NULL) {
        st->mTail = e;
        st->mHead = e;
    } else {
        st->mTail->mNext = e;
        st->mTail = e;
    }
    fn_80074960(e->mAddr, addr, 0x14);
    e->mId = id;
    e->m23 = 0;
    e->mTtl = ttl;
    e->mNext = NULL;
    e->m30 = 0;
    e->mFrags = NULL;
    return (u8 *)e;
}

s32 fn_800945E8(u8 *self) {
    u8 *g = lbl_804A2360;
    u8 *q;
    u8 *cur;
    u8 *c;
    s16 n;

    n = *(s16 *)g;
    c = *(u8 **)(g + 8);
    for (; n > 0; n--, c += 0x34) {
        if (*(s16 *)(c + 4) == 1 && c != self) {
            q = *(u8 **)(c + 0x2C);
            while (q != NULL) {
                cur = q;
                q = *(u8 **)(q + 0x14);
                fn_800814A0(cur + 8);
                *(s16 *)(cur + 4) = 0;
                *(s32 *)(cur + 0x14) = 0;
            }
            *(s16 *)(c + 4) = 0;
            *(s32 *)(c + 0x28) = 0;
            *(s16 *)(c + 0x24) = 0;
        }
    }
    *(s32 *)(self + 0x28) = 0;
    *(u8 **)(g + 0x10) = self;
    *(u8 **)(g + 0x14) = self;
    return 0;
}

/* Frees every datagram and fragment being reassembled. */
s32 fn_80094698(void) {
    ReasmState *st = (ReasmState *)lbl_804A2360;
    ReasmEntry *e;
    ReasmFrag *f;
    s16 i;

    for (i = st->mCount, e = st->mEntries; i > 0; i--, e++) {
        if (e->mUsed == 1) {
            e->mUsed = 0;
            e->mNext = NULL;
            e->m24 = 0;
        }
    }
    for (i = st->mFragCount, f = st->mFragPool; i > 0; i--, f++) {
        if (f->mUsed == 1) {
            fn_800814A0(f->mBuf);
            f->mUsed = 0;
            f->mNext = NULL;
        }
    }
    st->mHead = NULL;
    st->mTail = NULL;
    return 0;
}

/* The ones' complement sum of n 16-bit words (BSD in_cksum style; an odd
 * leading byte is folded in through a byte union). */
u16 fn_80094760(w, n)
u16* w;
s16 n;
{
    union {
        u8 c[2];
        u16 s;
    } u;
    u32 odd;
    u32 sum;

    if (n <= 0) {
        return 0;
    }
    u.s = 0;
    odd = 0;
    sum = 0;
    if ((u32)w & 1) {
        u.c[1] = *(u8*)w;
        w = (u16*)((u8*)w + 1);
        n--;
        odd = 1;
    }
    while (n > 0) {
        if (((u32)w & 0xF) == 0 && n >= 8) {
            break;
        }
        sum += *w++;
        n--;
    }
    if (n > 8) {
        sum += *w;
        n--;
        while (n > 8) {
            n -= 8;
            sum += w[1] + w[2] + w[3] + w[4] + w[5] + w[6] + w[7] + w[8];
            w += 8;
        }
        w++;
    }
    while (n >= 8) {
        n -= 8;
        sum += w[0] + w[1] + w[2] + w[3] + w[4] + w[5] + w[6] + w[7];
        w += 8;
    }
    while (n > 0) {
        sum += *w++;
        n--;
    }
    if (odd) {
        u.c[0] = *(u8*)w;
        sum += u.s;
        sum = (sum << 8) | (sum >> 24);
    }
    sum = (sum >> 16) + (sum & 0xFFFF);
    sum += sum >> 16;
    return sum;
}

void fn_800948FC(void) {
    fn_80074940(lbl_804A2378, 0, 0x108);
    fn_80073924();
}

void fn_80094930(void) {
    fn_80074940(lbl_804A2378, 0, 0x108);
    FIELD(lbl_804A2378, s32 *, 0x10) = 0x14;
    fn_800739C0();
}

s32 fn_80094978(void) {
    fn_800741A8(FIELD(lbl_804A2378, s32 *, 0));
    fn_8007456C(FIELD(lbl_804A2378, s32 *, 0xC));
    fn_8007456C(FIELD(lbl_804A2378, s32 *, 8));
    fn_800745C8(FIELD(lbl_804A2378, s32 *, 0xC));
    fn_800745C8(FIELD(lbl_804A2378, s32 *, 8));
    fn_80074084(FIELD(lbl_804A2378, s32 *, 4));
    fn_80074188(FIELD(lbl_804A2378, s32 *, 0));
    fn_800741C8(FIELD(lbl_804A2378, s32 *, 0));
    return 0;
}

s32 fn_80094A00(void) {
    if (fn_800740D4(lbl_804A2378 + 4) < 0) {
        return -0x100;
    }
    if (fn_80074290(lbl_804A2378) < 0) {
        fn_80074084(FIELD(lbl_804A2378, s32 *, 4));
        return -0x100;
    }
    if (fn_80074614(fn_80094EA4, lbl_804A2378 + 8) < 0) {
        fn_80074084(FIELD(lbl_804A2378, s32 *, 4));
        fn_800741C8(FIELD(lbl_804A2378, s32 *, 0));
        return -0x100;
    }
    if (fn_80074614(fn_80094B68, lbl_804A2378 + 0xC) < 0) {
        fn_800745C8(FIELD(lbl_804A2378, s32 *, 8));
        fn_80074084(FIELD(lbl_804A2378, s32 *, 4));
        fn_800741C8(FIELD(lbl_804A2378, s32 *, 0));
        return -0x100;
    }
    fn_800745A8(FIELD(lbl_804A2378, s32 *, 8));
    fn_800745A8(FIELD(lbl_804A2378, s32 *, 0xC));
    return 0;
}

void fn_80094B04(void) {
    u8 *p = lbl_804A2378;
    u32 self;

    fn_8007439C(&self);
    if (self != *(u32 *)(p + 8) && self != *(u32 *)(p + 0xC)) {
        fn_80074188(*(s32 *)(p + 0));
        fn_80074508();
        fn_800741A8(*(s32 *)(p + 0));
    }
}

/* A periodic timer of the stack's timer thread (0x14 bytes, from
   lbl_804A2378 + 0x2C). */
typedef struct NetTimer {
    /* 0x00 */ s16 mUsed;
    /* 0x02 */ s16 mUnlock;    /* run the handler outside the stack lock */
    /* 0x04 */ s32 mPeriod;
    /* 0x08 */ u32 mLast;
    /* 0x0C */ u32 mNext;
    /* 0x10 */ void (*mFunc)(void);
} NetTimer;

typedef struct NetTimers {
    /* 0x00 */ s32 mLock;
    /* 0x04 */ u8 unk4[0xC];
    /* 0x10 */ s32 mTick;      /* ms between runs of the timer thread */
    /* 0x14 */ u8 unk14[0x18];
    /* 0x2C */ NetTimer mTimers[11];
} NetTimers;

/* The timer thread: every tick, run each timer that is due. */
void fn_80094B68(void) {
    u32 now;
    s16 i;
    s16 due;
    u32 next;
    NetTimers *g = (NetTimers *)lbl_804A2378;

    for (;;) {
        fn_800743CC(g->mTick);
        for (i = 0; i < 0xB; i++) {
            if (g->mTimers[i].mUsed == 0 || g->mTimers[i].mFunc == 0) {
                continue;
            }
            fn_80073DF8(&now);
            due = 0;
            if (g->mTimers[i].mLast < g->mTimers[i].mNext) {
                if (g->mTimers[i].mNext <= now || now < g->mTimers[i].mLast) {
                    due = 1;
                }
            } else if (g->mTimers[i].mNext <= now && now < g->mTimers[i].mLast) {
                due = 1;
            }
            if (due == 0) {
                continue;
            }
            if (g->mTimers[i].mUnlock != 0) {
                fn_800741A8(g->mLock);
            }
            g->mTimers[i].mFunc();
            if (g->mTimers[i].mUnlock != 0) {
                fn_80074188(g->mLock);
            }
            next = g->mTimers[i].mNext + g->mTimers[i].mPeriod;
            if ((s32)(next - now) <= 0) {
                next = now + g->mTimers[i].mPeriod;
            }
            g->mTimers[i].mLast = now;
            g->mTimers[i].mNext = next;
        }
    }
}

s32 fn_80094C80(void (*fn)()) {
    u8 *base = lbl_804A2378;
    u8 *p;
    s16 i;

    if (fn == 0) {
        return -0x100;
    }
    p = lbl_804A2378;
    for (i = 0; i < 0xB; i++) {
        if (*(s16 *)(p + 0x2C) != 0 && *(void (**)())(p + 0x3C) == fn) {
            u8 *e = base + i * 0x14;
            *(s16 *)(e + 0x2C) = 0;
            *(s32 *)(e + 0x3C) = 0;
            *(s16 *)(e + 0x2E) = 0;
            *(s32 *)(e + 0x30) = 0;
            *(s32 *)(e + 0x34) = 0;
            *(s32 *)(e + 0x38) = 0;
            return 0;
        }
        p += 0x14;
    }
    return -0x100;
}

s32 fn_80094D08(s32 arg0, s16 arg1, void (*arg2)()) {
    u8 *tbl;
    s16 slot;
    s32 *q;
    s32 now;
    u8 *e;
    s16 i;
    u32 when;
    s32 quantum;

    tbl = lbl_804A2378;
    if (arg2 == 0) {
        return -0x100;
    }
    q = (s32 *)(tbl + 0x10);
    quantum = *q;
    if (arg0 < quantum) {
        arg0 = quantum;
    }
    e = tbl;
    slot = -1;
    for (i = 0; i < 11; e += 0x14, i++) {
        if (*(s16 *)(e + 0x2C) != 0) {
            if (*(void (**)())(e + 0x3C) == arg2) {
                return -0x100;
            }
        } else if (slot < 0) {
            slot = i;
        }
    }
    if (slot < 0 || slot >= 11) {
        return -0x100;
    }
    fn_80073DF8(&now);
    quantum = *q;
    when = now + arg0;
    if (arg0 > quantum) {
        e = tbl;
        for (i = 0; i < 11; e += 0x14, i++) {
            if (*(s16 *)(e + 0x2C) != 0 && *(u32 *)(e + 0x38) == when && *(s32 *)(e + 0x30) > quantum) {
                when += quantum;
            }
        }
    }
    e = tbl + slot * 0x14;
    *(s32 *)(e + 0x30) = arg0;
    *(s32 *)(e + 0x34) = now;
    *(u32 *)(e + 0x38) = when;
    *(s16 *)(e + 0x2E) = arg1;
    *(void (**)())(e + 0x3C) = arg2;
    *(s16 *)(e + 0x2C) = 1;
    return 0;
}

/* A message to the IP input thread (12 bytes). */
typedef struct IpMsg {
    /* 0x0 */ s16 m0;
    /* 0x2 */ s16 m2;
    /* 0x4 */ s16 mType;
    /* 0x6 */ s16 m6;
    /* 0x8 */ s32 m8;
} IpMsg;

typedef void (*IpMsgHandler)(s32 a, s16 b, s16 c, s16 d);

/* The handlers by message type (3 of 8 bytes at lbl_804A2378 + 0x14). */
typedef struct IpMsgSlot {
    /* 0x0 */ s16 mUsed;
    /* 0x2 */ u16 mType;
    /* 0x4 */ IpMsgHandler mFunc;
} IpMsgSlot;

void fn_80094E5C(s32 arg0, s16 arg1, s16 arg2, s16 arg3, s16 arg4) {
    IpMsg m;

    m.m0 = arg2;
    m.m2 = arg3;
    m.mType = arg4;
    m.m6 = arg1;
    m.m8 = arg0;
    fn_80073F28(FIELD(lbl_804A2378, s32 *, 4), &m, 0xC);
}

void fn_80094EA4(void) {
    u8 *gb = (u8 *)lbl_804A2378;
    IpMsg m;
    IpMsgSlot* slot;
    s16 i;

    for (;;) {
        fn_80073E7C(FIELD(gb, s32 *, 4), &m, 0xC);
        fn_800741A8(FIELD(gb, s32 *, 0));
        slot = (IpMsgSlot*)(gb + 0x14);
        for (i = 0; i < 3; i++, slot++) {
            if (slot->mUsed != 0 && slot->mType == (u16)m.mType) {
                if (((IpMsgSlot*)(gb + 0x14))[i].mFunc != 0) {
                    ((IpMsgSlot*)(gb + 0x14))[i].mFunc(m.m8, m.m6, m.m0, m.m2);
                }
                break;
            }
        }
        fn_80074188(FIELD(gb, s32 *, 0));
        fn_80084C44(m.m0, m.m2, m.m8);
        fn_80074508();
    }
}

s32 fn_80094F64(u16 port) {
    u8 *base = lbl_804A2378;
    u8 *p = base;
    s16 i;

    for (i = 0; i < 3; i++) {
        if (*(s16 *)(p + 0x14) != 0 && *(u16 *)(p + 0x16) == port) {
            u8 *e = base + i * 8;
            *(s16 *)(e + 0x14) = 0;
            *(s16 *)(e + 0x16) = 0;
            *(s32 *)(e + 0x18) = 0;
            return 0;
        }
        p += 8;
    }
    return -0x100;
}

s32 fn_80094FD4(u16 port, u32 val) {
    u8 *base = lbl_804A2378;
    u8 *p;
    s16 i;
    s16 found;

    if (val == 0U) {
        return -0x100;
    }
    p = lbl_804A2378;
    found = -1;
    for (i = 0; i < 3; p += 8, i++) {
        if (*(s16 *)(p + 0x14) != 0) {
            if (*(u16 *)(p + 0x16) == port) {
                return -0x100;
            }
        } else if (found < 0) {
            found = i;
        }
    }
    if (found < 0 || found >= 3) {
        return -0x100;
    }
    p = base + found * 8;
    *(s16 *)(p + 0x14) = 1;
    *(u16 *)(p + 0x16) = port;
    *(u32 *)(p + 0x18) = val;
    return 0;
}

s32 fn_8009507C(void) {
    fn_80094C80(fn_80095538);
    fn_80094C80(fn_80095270);
    fn_80073274(((u8*)&lbl_804A2480));
    FIELD(&lbl_804A2480, s16 *, 4) = 0;
    return 0;
}

s32 fn_800950D4(void) {
    TcpState *st = &lbl_804A2480;
    s16 i;
    Tcb *t;

    fn_80073278((u8 *)st);
    for (i = 0, t = st->mTable; i < st->mCount; i++, t++) {
        FIELD(t, s16 *, 8) = -1;
        t->mUsed = 0;
        t->unk0[0] = 'T';
        t->unk0[1] = 'C';
        t->unk0[2] = 'B';
        t->unk0[3] = i;
    }
    st->mNext = st->mCount;
    FIELD(st, s16 *, 0x10) = 0;
    fn_80073E4C((u8 *)st + 0x18);
    FIELD(st, s16 *, 0x14) = 0x7FF;
    FIELD(st, s16 *, 0x12) = 0x400;
    FIELD(st, s16 *, 0x22) = 0x3840;
    FIELD(st, s16 *, 0x20) = 0x96;
    FIELD(st, s16 *, 0x1E) = 3;
    FIELD(st, u8 *, 0x50) = 0U;
    FIELD(st, u8 *, 0x50) = (u8) (FIELD(st, u8 *, 0x50) | 1);
    FIELD(st, s8 *, 0xA2) = 2;
    FIELD(st, s8 *, 0x51) = 0x14;
    FIELD(st, s8 *, 0x52) = 0;
    FIELD(st, s8 *, 0x53) = 2;
    FIELD(st, s8 *, 0x54) = 0x12;
    FIELD(st, s8 *, 0x55) = 0x10;
    FIELD(st, s8 *, 0x56) = 0x10;
    FIELD(st, s8 *, 0x57) = 0x11;
    FIELD(st, s8 *, 0x58) = 0x11;
    FIELD(st, s8 *, 0x59) = 0x11;
    FIELD(st, s8 *, 0x5A) = 0x10;
    FIELD(st, s8 *, 0x5B) = 0x10;
    FIELD(st, s16 *, 0x5C) = 1;
    FIELD(st, s16 *, 0x5E) = 2;
    FIELD(st, s16 *, 0x60) = 4;
    FIELD(st, s16 *, 0x62) = 8;
    FIELD(st, s16 *, 0x64) = 0x10;
    FIELD(st, s16 *, 0x66) = 0x20;
    FIELD(st, s16 *, 0x68) = 0x40;
    FIELD(st, s16 *, 0x6A) = 0x40;
    FIELD(st, s16 *, 0x6C) = 0x40;
    FIELD(st, s16 *, 0x6E) = 0x40;
    FIELD(st, s16 *, 0x70) = 0x40;
    FIELD(st, s16 *, 0x72) = 0x40;
    FIELD(st, s16 *, 0x74) = 0x40;
    fn_80094D08(0x1F4, 1, fn_80095538);
    fn_80094D08(0x64, 1, fn_80095270);
    return 0;
}

void fn_80095270(void) {
    s16 temp_r3;
    s16 var_r29;
    u32 temp_r3_2;
    u32 temp_r3_3;
    u32 temp_r3_4;
    u8 *var_r28;

    var_r29 = 0;
    var_r28 = ((u8*)gTcbTable);
loop_18:
    if (var_r29 < (s16) FIELD(&lbl_804A2480, s16 *, 4)) {
        if ((u16) FIELD(var_r28, u16 *, 4) != 0) {
            temp_r3 = FIELD(var_r28, s16 *, 0x538);
            if (temp_r3 != 0) {
                FIELD(var_r28, s16 *, 0x538) = (s16) (temp_r3 - 1);
                if ((s16) FIELD(var_r28, s16 *, 0x538) == 0) {
                    FIELD(var_r28, s16 *, 0x538) = (s16) (FIELD(&lbl_804A2480, s16 *, 0xA0) / 100);
                    FIELD(var_r28, u8 *, 0xB) |= 1;
                    fn_80095930(var_r28);
                }
            }
            temp_r3_2 = FIELD(var_r28, u32 *, 0x550);
            if ((temp_r3_2 != 0U) && (FIELD(var_r28, u8 *, 0x2A4) & 1)) {
                FIELD(var_r28, u32 *, 0x550) = (u32) (temp_r3_2 - 1);
                if ((u32) FIELD(var_r28, u32 *, 0x550) == 0U) {
                    fn_80098B70((s16) ((var_r28 - ((u8*)gTcbTable)) / 1372), 2);
                }
            }
            temp_r3_3 = FIELD(var_r28, u32 *, 0x554);
            if ((temp_r3_3 != 0U) && (FIELD(var_r28, u8 *, 0x2B4) & 1)) {
                FIELD(var_r28, u32 *, 0x554) = (u32) (temp_r3_3 - 1);
                if ((u32) FIELD(var_r28, u32 *, 0x554) == 0U) {
                    fn_80098B70((s16) ((var_r28 - ((u8*)gTcbTable)) / 1372), 1);
                }
            }
            temp_r3_4 = FIELD(var_r28, u32 *, 0x558);
            if ((temp_r3_4 != 0U) && (FIELD(var_r28, u8 *, 0x2BC) & 1)) {
                FIELD(var_r28, u32 *, 0x558) = (u32) (temp_r3_4 - 1);
                if ((u32) FIELD(var_r28, u32 *, 0x558) == 0U) {
                    fn_80098B70((s16) ((var_r28 - ((u8*)gTcbTable)) / 1372), 4);
                }
            }
        }
        var_r28 += 0x55C;
        var_r29 += 1;
        goto loop_18;
    }
}

void fn_8009541C(u8 *arg0, s16 arg1) {
    s16 temp_r31;

    temp_r31 = (s16) ((arg0 - ((u8*)gTcbTable)) / 1372);
    if ((s16) FIELD(arg0, s16 *, 6) >= 3) {
        FIELD(arg0, s16 *, 6) = 0;
        fn_80095930(arg0);
    }
    FIELD(arg0, s8 *, 0xE) = (s8) arg1;
    if (arg1 != 4) {
        fn_8009E410(temp_r31, FIELD(arg0, s32 *, 0x1FC), -5);
        fn_8009DFD8(temp_r31, FIELD(arg0, s32 *, 0x200), -5);
        fn_8009F018(temp_r31, FIELD(arg0, s32 *, 0x2D0), 3, 0xA);
    } else {
        fn_8009E410(temp_r31, FIELD(arg0, s32 *, 0x1FC), -8);
        fn_8009DFD8(temp_r31, FIELD(arg0, s32 *, 0x200), -8);
        fn_8009F018(temp_r31, FIELD(arg0, s32 *, 0x2D0), 3, 0xB);
    }
    if (fn_80096544(arg0) != 0U) {
        FIELD(arg0, s16 *, 6) = -1;
    }
}

/* The TCP slow timer (every 500 ms): counts each open connection's
 * timers down, firing those that run out, and ages the rest. */
void fn_80095538(void) {
    TcpState *st = &lbl_804A2480;
    Tcb *t;
    s16 i;
    s16 k;

    st->m24 = st->m20 * 8;
    t = st->mTable;
    for (i = 0; i < st->mCount; t++, i++) {
        if (t->mUsed != 0 && t->mUsed == 1) {
            for (k = 0; k < 4; k++) {
                if (t->mTimers[k] > 0) {
                    t->mTimers[k]--;
                    if (t->mTimers[k] == 0) {
                        fn_80095628((u8 *)t, k);
                    }
                }
            }
            t->mIdle++;
            if (t->mRttTicks != 0) {
                t->mRttTicks++;
            }
        }
    }
    st->mIss += 0xFA00;
}

s32 fn_80095628(u8 *arg0, s16 arg1) {
    s16 temp_r0_3;
    s16 temp_r3_4;
    s16 temp_r3_5;
    s16 temp_r3_6;
    s16 temp_r4;
    s16 var_r0_2;
    s16 var_r0_3;
    u16 temp_r0_2;
    u16 temp_r3_2;
    u32 temp_r0;
    u32 temp_r3;
    u32 temp_r3_3;
    u32 var_r0;
    u32 var_r4;

    switch (arg1) {                                 /* irregular */
    case 3:
        if (((s16) FIELD(arg0, s16 *, 6) != 0xA) && ((s16) FIELD(arg0, s16 *, 0x244) <= (s16) FIELD(&lbl_804A2480, s16 *, 0x24))) {
            FIELD(arg0, s16 *, 0x262) = (s16) FIELD(&lbl_804A2480, s16 *, 0x20);
        } else {
            fn_80096544(arg0);
        }
        break;
    case 0:
        FIELD(arg0, u32 *, 0x258) += 1;
        temp_r0 = FIELD(arg0, u32 *, 0x258);
        if (temp_r0 > 0xCU) {
            FIELD(arg0, u32 *, 0x258) = 0xCU;
            fn_8009541C(arg0, 4);
        } else {
            FIELD(arg0, u16 *, 0x254) = (u16) ((((s16) FIELD(arg0, s16 *, 0x24C) >> 3) + FIELD(arg0, s16 *, 0x24E)) * FIELD((((u8*)&lbl_804A2480) + (temp_r0 * 2)), s16 *, 0x5C));
            temp_r0_2 = FIELD(arg0, u16 *, 0x254);
            if (temp_r0_2 < 2U) {
                FIELD(arg0, u16 *, 0x254) = 2U;
            } else if (temp_r0_2 > 0x80U) {
                FIELD(arg0, u16 *, 0x254) = 0x80U;
            }
            FIELD(arg0, s16 *, 0x25C) = (s16) FIELD(arg0, u16 *, 0x254);
            if ((u32) FIELD(arg0, u32 *, 0x258) > 3U) {
                FIELD(arg0, s16 *, 0x24E) += ((s16) FIELD(arg0, s16 *, 0x24C) >> 3);
                FIELD(arg0, s16 *, 0x24C) = 0;
            }
            fn_80098320(arg0);
            FIELD(arg0, s32 *, 0x2EC) = 0;
            FIELD(arg0, s32 *, 0x2F0) = 0;
            FIELD(arg0, s32 *, 0x2F4) = (s32) FIELD(arg0, s32 *, 0x208);
            FIELD(arg0, s32 *, 0x20C) = (s32) FIELD(arg0, s32 *, 0x208);
            FIELD(arg0, s16 *, 0x246) = 0;
            var_r0 = FIELD(arg0, u32 *, 0x220);
            temp_r3 = FIELD(arg0, u32 *, 0x23C);
            if (var_r0 < temp_r3) {

            } else {
                var_r0 = temp_r3;
            }
            temp_r3_2 = FIELD(arg0, u16 *, 0x264);
            var_r4 = (u32) (var_r0 >> 1U) / temp_r3_2;
            if ((s32) var_r4 < 2) {
                var_r4 = 2;
            }
            FIELD(arg0, u32 *, 0x23C) = (u32) temp_r3_2;
            FIELD(arg0, s32 *, 0x240) = (s32) (var_r4 * FIELD(arg0, u16 *, 0x264));
            fn_80095930(arg0);
        }
        break;
    case 1:
        FIELD(arg0, s16 *, 0x25E) = (s16) (((s32) (((s16) FIELD(arg0, s16 *, 0x24C) >> 2) + FIELD(arg0, s16 *, 0x24E)) >> 1) * FIELD((((u8*)&lbl_804A2480) + (FIELD(arg0, u32 *, 0x258) * 2)), s16 *, 0x5C));
        temp_r0_3 = FIELD(arg0, s16 *, 0x25E);
        if (temp_r0_3 < 0xA) {
            FIELD(arg0, s16 *, 0x25E) = 0xA;
        } else if (temp_r0_3 > 0x78) {
            FIELD(arg0, s16 *, 0x25E) = 0x78;
        }
        temp_r3_3 = FIELD(arg0, u32 *, 0x258);
        if (temp_r3_3 < 0xCU) {
            FIELD(arg0, u32 *, 0x258) = (u32) (temp_r3_3 + 1);
        }
        FIELD(arg0, s8 *, 0xC) = 1;
        fn_80095930(arg0);
        FIELD(arg0, s8 *, 0xC) = 0;
        break;
    case 2:
        temp_r3_4 = FIELD(arg0, s16 *, 6);
        if (temp_r3_4 >= 4) {
            temp_r4 = FIELD(arg0, s16 *, 0x2D4);
            if ((temp_r4 != 0) && (temp_r3_4 <= 5)) {
                var_r0_2 = FIELD(&lbl_804A2480, s16 *, 0x24);
                temp_r3_5 = temp_r4 * 8;
                if (var_r0_2 < temp_r3_5) {

                } else {
                    var_r0_2 = temp_r3_5;
                }
                if ((s16) FIELD(arg0, s16 *, 0x244) < (s32) (temp_r4 + var_r0_2)) {
                    fn_80096358(arg0 + 0x27C, arg0 + 0x290, FIELD(arg0, u16 *, 0x268), FIELD(arg0, u16 *, 0x26A), FIELD(arg0, s32 *, 0x208) - 1, FIELD(arg0, s32 *, 0x228), 0x10);
                    var_r0_3 = FIELD(&lbl_804A2480, s16 *, 0x20);
                    temp_r3_6 = FIELD(arg0, s16 *, 0x2D4);
                    if (var_r0_3 < temp_r3_6) {

                    } else {
                        var_r0_3 = temp_r3_6;
                    }
                    FIELD(arg0, s16 *, 0x260) = var_r0_3;
                } else {
                    goto block_45;
                }
            } else if (temp_r4 != 0) {
                FIELD(arg0, s16 *, 0x260) = temp_r4;
            } else {
                FIELD(arg0, s16 *, 0x260) = (s16) FIELD(&lbl_804A2480, s16 *, 0x22);
            }
        } else {
block_45:
            fn_8009541C(arg0, 4);
        }
        break;
    }
    return 0;
}

void fn_80095918(u8 *arg0) {
    FIELD(arg0, s16 *, 0x25C) = 0;
    FIELD(arg0, s16 *, 0x25E) = 0;
    FIELD(arg0, s16 *, 0x260) = 0;
    FIELD(arg0, s16 *, 0x262) = 0;
}

#define AMIN(a, b) ((a) < (b) ? (a) : (b))
#define AMAX(a, b) ((a) > (b) ? (a) : (b))

/* The connection as tcp_output sees it (a typed view of Tcb). */
typedef struct TcpCb {
    /* 0x000 */ u8 unk0[6];
    /* 0x006 */ s16 mState;
    /* 0x008 */ u8 unk8[3];
    /* 0x00B */ u8 mTFlags;     /* ACK now 1, NODELAY 4, SENTFIN 0x10 */
    /* 0x00C */ u8 mForce;
    /* 0x00D */ u8 unkD[0x204 - 0xD];
    /* 0x204 */ u8 mFlags2;
    /* 0x205 */ u8 unk205[3];
    /* 0x208 */ u32 mSndUna;
    /* 0x20C */ u32 mSndNxt;
    /* 0x210 */ u32 mSndUp;
    /* 0x214 */ u8 unk214[0xC];
    /* 0x220 */ s32 mSndWnd;
    /* 0x224 */ u8 unk224[4];
    /* 0x228 */ u32 mRcvNxt;
    /* 0x22C */ u8 unk22C[8];
    /* 0x234 */ u32 mRcvAdv;
    /* 0x238 */ u32 mSndMax;
    /* 0x23C */ u32 mCwnd;
    /* 0x240 */ u8 unk240[4];
    /* 0x244 */ s16 mIdle;
    /* 0x246 */ s16 mRtt;
    /* 0x248 */ u32 mRtSeq;
    /* 0x24C */ s16 mSrtt;
    /* 0x24E */ s16 mRttVar;
    /* 0x250 */ u32 mMaxSndWnd;
    /* 0x254 */ u16 mRxtCur;
    /* 0x256 */ u8 unk256[2];
    /* 0x258 */ u32 mRxtShift;
    /* 0x25C */ s16 mRexmtTimer;
    /* 0x25E */ s16 mPersistTimer;
    /* 0x260 */ u8 unk260[4];
    /* 0x264 */ u16 mMss;
    /* 0x266 */ u8 unk266[2];
    /* 0x268 */ TcpHdr mHdr;
    /* 0x27C */ u8 mLocal[0x14];
    /* 0x290 */ u8 mRemote[0x14];
    /* 0x2A4 */ u8 unk2A4[0x2D0 - 0x2A4];
    /* 0x2D0 */ u32 m2D0;
    /* 0x2D4 */ u8 unk2D4[2];
    /* 0x2D6 */ u8 m2D6[6];
    /* 0x2DC */ u8 m2DC[0x2E8 - 0x2DC];
    /* 0x2E8 */ u8 mOptFlags;   /* window scale 1, SACK 2 */
    /* 0x2E9 */ u8 unk2E9[3];
    /* 0x2EC */ s32 m2EC;
    /* 0x2F0 */ u32 m2F0;
    /* 0x2F4 */ u32 m2F4;
    /* 0x2F8 */ TcbRange mSack[5];
    /* 0x320 */ u8 unk320[0x530 - 0x320];
    /* 0x530 */ u32 mSendSize;
    /* 0x534 */ u32 mRecvSize;
    /* 0x538 */ s16 m538;
    /* 0x53A */ u8 unk53A[6];
    /* 0x540 */ s32 mCcMode;
} TcpCb;

/* The TCP globals tcp_output reads (lbl_804A2480). */
typedef struct TcpGlob {
    /* 0x00 */ u8 unk0[0x28];
    /* 0x28 */ u8 mOpt[0x28];      /* the options being built */
    /* 0x50 */ u8 unk50;
    /* 0x51 */ u8 mOutFlags[11];   /* the flags to send in each state */
    /* 0x5C */ s16 mBackoff[13];
} TcpGlob;

/* Sends what the connection may send now (BSD tcp_output): decides whether
 * to send, builds the header and its MSS/SACK options in front of the data
 * pieces, and advances the send sequence; again while more is due. */
s16 fn_80095930(u8 *arg0) {
    TcpCb *t = (TcpCb *)arg0;
    s32 pad[5];
    s32 sp24;
    s32 sp20;
    u16 sp1C;
    u32 sp18;
    u32 sp14;
    s16 sfill0;
    s32 sfill1;
    TcpHdr *th;
    TcpGlob *g;
    u8 *opt;
    s32 idle;
    s16 mss;
    s32 sendalot;
    s32 len;
    s32 off;
    u32 flags;
    s32 fin;
    s32 win;
    s32 rwin;
    s32 adv;
    s32 w;
    u8 *optp;
    u16 optlen;
    u16 lenpos;
    u16 n;
    u8 sacklen;
    u16 hlen;
    IoList *io;
    u32 start;
    s16 err;

    th = &t->mHdr;
    g = (TcpGlob *)&lbl_804A2480;
    if (t->mState < 0) {
        return -1;
    }
    if (fn_80088C18(t->mLocal, t->mRemote) == 0) {
        fn_8009F018(TCB_INDEX((Tcb *)t), t->m2D0, 3, 0xC);
        return -6;
    }
    mss = fn_80088E50(t->mLocal, t->mRemote);
    mss = AMIN(t->mMss, mss);
    if (mss < 0) {
        return mss;
    }
    idle = t->mSndMax == t->mSndUna;
    if (t->mSndMax == t->mSndUna && t->mIdle >= t->mRxtCur) {
        switch (t->mCcMode) {
        case 1:
            t->mCwnd = t->mMss;
            break;
        case 2:
            t->mCwnd = t->mMss << 1;
            break;
        case 3:
            t->mCwnd = AMIN(t->mMss << 2, AMAX(t->mMss << 1, 0x111C));
            break;
        default:
            t->mCwnd = fn_8009A4AC((u8 *)t);
            break;
        }
    }
    opt = g->mOpt;
again:
    sendalot = 0;
    len = 0;
    if (t->m2F4 != t->mSndUna) {
        if ((len = fn_800983FC((Tcb *)t, &sp24, &sp20)) != 0) {
            sendalot = 1;
            off = sp24 - t->mSndUna;
        } else {
            off = t->mSndNxt - t->mSndUna;
        }
    } else {
        off = t->mSndNxt - t->mSndUna;
    }
    flags = g->mOutFlags[t->mState];
    w = t->mSndWnd;
    if (t->mForce != 0) {
        if (w == 0) {
            w = 1;
        } else {
            t->mPersistTimer = 0;
            t->mRxtShift = 0;
        }
    }
    if (len == 0) {
        len = AMIN((u32)fn_8009A478((u8 *)t), (u32)w) - off;
    }
    win = t->mCwnd - t->m2F0;
    if (t->m2F4 == t->mSndUna) {
        win -= t->mSndNxt - t->mSndUna;
    }
    if (win < 0) {
        win = 0;
    }
    if (len > win) {
        len = win;
        sendalot = 0;
    }
    if (off + len < fn_8009A478((u8 *)t)) {
        flags &= ~1;
    }
    if (len < 0) {
        len = 0;
        if (w == 0) {
            t->mRexmtTimer = 0;
            t->mSndNxt = t->mSndUna;
        }
    }
    if ((u32)len > t->mMss) {
        len = t->mMss;
        sendalot = 1;
    }
    if ((s32)(t->mSndNxt + len - (t->mSndUna + fn_8009A478((u8 *)t))) < 0) {
        flags &= ~1;
    }
    rwin = fn_8009A49C((u8 *)t);
    if ((fin = flags & 1) != 0 && (!(t->mTFlags & 0x10) || t->mSndNxt == t->mSndUna)) {
        goto send;
    }
    if (t->mTFlags & 1) {
        goto send;
    }
    if (flags & 6) {
        goto send;
    }
    if ((s32)(t->mSndUp - t->mSndUna) > 0) {
        goto send;
    }
    if (len != 0) {
        if ((u32)len == t->mMss) {
            goto send;
        }
        if (sendalot != 0) {
            goto send;
        }
        if ((u32)((t->mFlags2 >> 7) & 1) == 1) {
            adv = fn_8009A478((u8 *)t);
        } else {
            adv = AMIN((u32)fn_8009A478((u8 *)t), t->mSendSize);
        }
        if ((idle != 0 || (t->mTFlags & 4)) && len + off >= adv) {
            goto send;
        }
        if (t->mForce != 0) {
            goto send;
        }
        if ((u32)len >= t->mMaxSndWnd >> 1) {
            goto send;
        }
        if ((s32)(t->mSndNxt - t->mSndMax) < 0) {
            goto send;
        }
    }
    if (rwin > 0) {
        if ((adv = rwin - (t->mRcvAdv - t->mRcvNxt)) < 0) {
            adv = -adv;
        }
        if ((u32)adv >= (t->mMss > 0x28 ? t->mMss - 0x28 : 1) << 1) {
            goto send;
        }
        if (adv << 1 >= fn_8009A468((u8 *)t)) {
            goto send;
        }
    }
    if ((u32)fn_8009A478((u8 *)t) != 0 && t->mRexmtTimer == 0 && t->mPersistTimer == 0) {
        t->mRxtShift = 0;
        t->mPersistTimer = (((t->mSrtt >> 2) + t->mRttVar) >> 1) * g->mBackoff[t->mRxtShift];
        if (t->mPersistTimer < 10) {
            t->mPersistTimer = 10;
        } else if (t->mPersistTimer > 120) {
            t->mPersistTimer = 120;
        }
        if (t->mRxtShift < 12) {
            t->mRxtShift++;
        }
    }
    return 0;

send:
    if (fin != 0 && (t->mTFlags & 0x10) && t->mSndNxt == t->mSndMax) {
        t->mSndNxt--;
        off--;
    }
    th->mSeq = t->mSndUna + off;
    optp = 0;
    optlen = 0;
    th->mAck = t->mRcvNxt;
    if (flags & 2) {
        t->m2EC = 0;
        fn_80098320((u8 *)t);
        opt[0] = 2;
        optp = opt;
        opt[1] = 4;
        sp1C = AMIN(t->mRecvSize, (u32)mss);
        fn_80074960(optp + 2, &sp1C, 2);
        optlen = 4;
        if (t->mOptFlags & 1) {
            opt[4] = 4;
            opt[5] = 2;
            optlen = 8;
            opt[6] = 1;
            opt[7] = 1;
        }
    }
    if ((t->mOptFlags & 2) && t->mSack[0].mStart != t->mSack[0].mEnd) {
        opt[optlen++] = 1;
        opt[optlen++] = 1;
        opt[optlen] = 5;
        lenpos = optlen + 1;
        optp = opt;
        sacklen = 2;
        n = 0;
        optlen += 2;
        while (n < 5 && t->mSack[n].mStart != t->mSack[n].mEnd && optlen + 8 <= 0x28) {
            sp18 = t->mSack[n].mStart;
            sp14 = t->mSack[n].mEnd;
            fn_80074960(optp + optlen, &sp18, 4);
            fn_80074960(optp + (u16)(optlen + 4), &sp14, 4);
            optlen += 8;
            sacklen += 8;
            n++;
        }
        opt[lenpos] = sacklen;
    }
    while ((hlen = optlen) % 4 != 0) {
        optp[optlen] = 1;
        optlen++;
    }
    if (len > t->mMss - hlen) {
        len = t->mMss - hlen;
        flags &= ~1;
        sendalot = 1;
    }
    th->mFlags = flags;
    if ((u32)rwin < (u32)fn_8009A468((u8 *)t) >> 2 && (u32)rwin < t->mMss) {
        rwin = 0;
    }
    if (rwin < (s32)(t->mRcvAdv - t->mRcvNxt)) {
        rwin = t->mRcvAdv - t->mRcvNxt;
    }
    if ((u32)rwin > t->mRecvSize) {
        rwin = t->mRecvSize;
    }
    th->mWindow = rwin;
    if ((s32)(t->mSndUp - t->mSndNxt) > 0) {
        th->mUrgent = t->mSndUp - t->mSndNxt;
        flags |= 0x20;
    } else {
        t->mSndUp = t->mSndUna;
    }
    if (len != 0 && off + len == fn_8009A478((u8 *)t)) {
        flags |= 8;
    }
    th->mSum = 0;
    th->mFlags = flags;
    th->mOffset = ((hlen + 0x14) >> 2) << 4;
    if ((io = (IoList *)fn_80081C44()) == 0) {
        return -0x101;
    }
    io->mCount = 0;
    io->unk8 = 0;
    if (fn_8009BB54(off, len, io, (Tcb *)t) < 0) {
        io->mCount = 0;
        io->unk8 = 0;
    }
    if (optlen != 0) {
        io->unk8 += optlen;
        io->mVecs[io->mCount].mLen = optlen;
        fn_800818FC(&io->mVecs[io->mCount].mCur, optp);
        io->mCount++;
    }
    io->unk8 += 0x14;
    io->mVecs[io->mCount].mLen = 0x14;
    fn_800818FC(&io->mVecs[io->mCount].mCur, th);
    io->mCount++;
    th->mSum = fn_80088AB4(t->mRemote, t->mLocal, 6, io, 1);
    if (t->mForce == 0 || t->mPersistTimer == 0) {
        start = t->mSndNxt;
        if (flags & 2) {
            t->mSndNxt = start + 1;
        }
        if (flags & 1) {
            t->mSndNxt++;
            t->mTFlags |= 0x10;
        }
        if (t->mSndUna != t->m2F4) {
            t->m2F0 += len;
        }
        if (len > 0) {
            if ((s32)(len + (t->mSndUna + off) - t->mSndNxt) > 0) {
                t->mSndNxt += len;
            } else {
                fn_80098334((u8 *)t, t->mSndUna + off, len + (t->mSndUna + off));
            }
        }
        if ((s32)(t->mSndNxt - t->mSndMax) > 0) {
            t->mSndMax = t->mSndNxt;
            if (t->mRtt == 0) {
                t->mRtt = 1;
                t->mRtSeq = start;
            }
        }
        if (t->mRexmtTimer == 0 && t->mSndNxt != t->mSndUna) {
            t->mRexmtTimer = t->mRxtCur;
            if (t->mPersistTimer != 0) {
                t->mPersistTimer = 0;
                t->mRxtShift = 0;
            }
        }
    } else if ((s32)(t->mSndNxt + len - t->mSndMax) > 0) {
        t->mSndMax = t->mSndNxt + len;
    }
    err = fn_80088A30(io, t->mLocal, t->mRemote, t->m2D6, t->m2DC, 6);
    fn_80081BF8(io);
    if (err < 0) {
        return err;
    }
    if (rwin > 0 && (s32)(t->mRcvNxt + rwin - t->mRcvAdv) > 0) {
        t->mRcvAdv = t->mRcvNxt + rwin;
    }
    t->mTFlags &= ~1;
    t->m538 = 0;
    if (sendalot != 0) {
        fn_80094B04();
        goto again;
    }
    return 0;
}



s16 fn_80096358(u8 *arg0, u8 *arg1, u16 arg2, u16 arg3, s32 arg4, s32 arg5, s8 arg6) {
    s32 unused0; /* frame filler */
    s16 sp56;
    s16 sp54;
    s16 sp52;
    s8 sp51;
    s8 sp50;
    s32 sp4C;
    s32 sp48;
    s16 sp46;
    s16 sp44;
    s32 sp42;
    s32 sp40;
    s32 sp3E;
    s32 sp3D;
    s32 sp3C;
    s32 sp38;
    s32 sp34;
    s32 sp32;
    s32 sp30;
    s32 sp24;
    s32 sp20;
    u8 *temp_r3;

    fn_80074940(&sp20, 0, 0x10);
    if (fn_80088C18(arg0, arg1) == 0) {
        return -1;
    }
    sp44 = arg2;
    sp46 = arg3;
    sp48 = arg4;
    sp4C = arg5;
    sp50 = 0x50;
    sp51 = arg6;
    sp56 = 0;
    sp54 = 0;
    sp52 = 0;
    temp_r3 = fn_80081C44(0x50);
    if (temp_r3 == NULL) {
        return -0x101;
    }
    FIELD(temp_r3, s32 *, 4) = 1;
    FIELD(temp_r3, s32 *, 8) = 0x14;
    FIELD(temp_r3, s16 *, 0xC) = 0x14;
    fn_80074960(&sp30, &sp44, 2);
    fn_80074960(&sp32, &sp46, 2);
    fn_80074960(&sp34, (s16 *) &sp48, 4);
    fn_80074960(&sp38, (s16 *) &sp4C, 4);
    fn_80074960(&sp3C, (s16 *) &sp50, 1);
    fn_80074960(&sp3D, (s16 *) &sp51, 1);
    fn_80074960(&sp3E, &sp52, 2);
    fn_80074960(&sp40, &sp54, 2);
    fn_80074960(&sp42, &sp56, 2);
    fn_800818FC(temp_r3 + 0x10, &sp30);
    sp54 = fn_80088AB4(arg1, arg0, 6, temp_r3, 1);
    fn_80074960(&sp40, &sp54, 2);
    if (fn_80088A30(temp_r3, arg0, arg1, &sp24, &sp24, 6) < 0) {
        fn_80081BF8(temp_r3);
        return -1;
    }
    fn_80081BF8(temp_r3);
    return 0;
}

u8 *fn_80096544(u8 *arg0) {
    s16 temp_r3_2;
    u8 temp_r3;
    u8 *temp_r4;

    if (arg0 == NULL) {
        return NULL;
    }
    temp_r3 = FIELD(arg0, u8 *, 0xB);
    if (temp_r3 & 0x80) {
        if (!(temp_r3 & 0x20)) {
            fn_8009F018((s16) ((arg0 - ((u8*)gTcbTable)) / 1372), FIELD(arg0, s32 *, 0x2D0), 3, 3);
            FIELD(arg0, u8 *, 0xB) |= 0x20;
        }
        fn_8009A308(arg0);
        fn_8009A2B8(arg0);
        temp_r3_2 = FIELD(arg0, s16 *, 8);
        if ((u32) temp_r3_2 != -1U) {
            {
                Tcb *t_ = gTcbTable;
                t_ += temp_r3_2;
                temp_r4 = (u8 *)t_;
            }
            if ((u16) FIELD(temp_r4, u16 *, 4) == 1) {
                FIELD(temp_r4, s16 *, 0x2C6) -= 1;
            }
        }
        fn_8009F018((s16) ((arg0 - ((u8*)gTcbTable)) / 1372), FIELD(arg0, s32 *, 0x2D0), 3, 0xFF);
        FIELD(arg0, s16 *, 4) = 0;
        FIELD(&lbl_804A2480, s16 *, 6) = (s16) ((arg0 - ((u8*)gTcbTable)) / 1372);
        return NULL;
    }
    FIELD(arg0, s16 *, 6) = 0;
    FIELD(arg0, s16 *, 0x25C) = 0;
    FIELD(arg0, s16 *, 0x25E) = 0;
    FIELD(arg0, s16 *, 0x260) = 0;
    FIELD(arg0, s16 *, 0x262) = 0;
    return arg0;
}

s16 fn_800966A8(u8 *arg0) {
    s16 temp_r3;
    u16 var_r0;

    temp_r3 = fn_80088E50(arg0 + 0x27C, arg0 + 0x290);
    var_r0 = FIELD(arg0, u16 *, 0x264);
    return (s16) ((s32) var_r0 < temp_r3 ? var_r0 : temp_r3);
}

u8 *fn_800966F8(u8 *arg0, u16 *arg1, u8 *arg2, u8 *arg3) {
    s32 unused0; /* frame filler */
    s16 temp_r3;
    s16 temp_r3_2;
    u16 temp_r0;
    u16 var_r0;
    u8 *temp_r31;

    if ((s16) FIELD(arg0, s16 *, 0x2C4) <= (s16) FIELD(arg0, s16 *, 0x2C6)) {
        return NULL;
    }
    temp_r3 = fn_80099EB8();
    if (temp_r3 < 0) {
        return NULL;
    }
    temp_r31 = ((u8*)&gTcbTable[temp_r3]);
    FIELD(temp_r31, u16 *, 0x268) = (u16) FIELD(arg0, u16 *, 0x268);
    temp_r0 = FIELD(arg0, u16 *, 0x26A);
    if (temp_r0 == 0) {
        FIELD(temp_r31, u16 *, 0x26A) = (u16) *arg1;
    } else {
        FIELD(temp_r31, u16 *, 0x26A) = temp_r0;
    }
    if (fn_80088D58(arg0 + 0x27C) != 0) {
        fn_80074960(temp_r31 + 0x27C, arg2, 0x14);
    } else {
        fn_80074960(temp_r31 + 0x27C, arg0 + 0x27C, 0x14);
    }
    fn_80074960(temp_r31 + 0x290, arg3, 0x14);
    fn_80074960(temp_r31 + 0x2D6, arg0 + 0x2D6, 3);
    fn_80074960(temp_r31 + 0x2DC, arg0 + 0x2DC, 0xC);
    temp_r3_2 = fn_80088E50(temp_r31 + 0x27C, temp_r31 + 0x290);
    var_r0 = FIELD(temp_r31, u16 *, 0x264);
    if ((s32) var_r0 < temp_r3_2) {

    } else {
        var_r0 = (u16) temp_r3_2;
    }
    if ((s16) var_r0 < 0) {
        FIELD(temp_r31, s16 *, 4) = 0;
        return NULL;
    }
    FIELD(temp_r31, s32 *, 0x530) = (s32) FIELD(arg0, s32 *, 0x530);
    FIELD(temp_r31, s32 *, 0x534) = (s32) FIELD(arg0, s32 *, 0x534);
    if (fn_8009A3E8(temp_r31) < 0) {
        FIELD(temp_r31, s16 *, 4) = 0;
        return NULL;
    }
    if (fn_8009A358(temp_r31) < 0) {
        fn_8009A308(temp_r31);
        FIELD(temp_r31, s16 *, 4) = 0;
        return NULL;
    }
    FIELD(temp_r31, s32 *, 0x2D0) = (s32) FIELD(arg0, s32 *, 0x2D0);
    FIELD(temp_r31, s16 *, 8) = (s16) ((arg0 - ((u8*)gTcbTable)) / 1372);
    FIELD(arg0, s16 *, 0x2C6) += 1;
    FIELD(temp_r31, u8 *, 0x2E8) = (u8) FIELD(arg0, u8 *, 0x2E8);
    FIELD(temp_r31, s32 *, 0x53C) = (s32) FIELD(arg0, s32 *, 0x53C);
    FIELD(temp_r31, s32 *, 0x540) = (s32) FIELD(arg0, s32 *, 0x540);
    FIELD(temp_r31, u8 *, 0xB) = (u8) FIELD(arg0, u8 *, 0xB);
    FIELD(temp_r31, u16 *, 0x264) = (u16) FIELD(arg0, u16 *, 0x264);
    FIELD(temp_r31, s32 *, 0x544) = (s32) FIELD(arg0, s32 *, 0x544);
    FIELD(temp_r31, s32 *, 0x548) = (s32) FIELD(arg0, s32 *, 0x548);
    FIELD(temp_r31, s32 *, 0x54C) = (s32) FIELD(arg0, s32 *, 0x54C);
    return temp_r31;
}

/* The connection overlay tcp_input uses (0x55C bytes, as Tcb). */
typedef struct TcpInCb {
    /* 0x000 */ u8 unk0[4];
    /* 0x004 */ u16 mUsed;
    /* 0x006 */ s16 mState;
    /* 0x008 */ u8 unk8[2];
    /* 0x00A */ u8 mOpts;       /* 4: no delay ack; 0xC: data in SYN states */
    /* 0x00B */ u8 mTFlags;     /* ACK now 1, RCVD FIN 8, 0x80 dropped */
    /* 0x00C */ u8 unkC;
    /* 0x00D */ u8 mDupAcks;
    /* 0x00E */ u8 unkE[0xD8 - 0xE];
    /* 0x0D8 */ u32 mRecvCount;
    /* 0x0DC */ u8 unkDC[0x1FC - 0xDC];
    /* 0x1FC */ s32 m1FC;
    /* 0x200 */ s32 m200;
    /* 0x204 */ u8 unk204[4];
    /* 0x208 */ u32 mSndUna;
    /* 0x20C */ u32 mSndNxt;
    /* 0x210 */ u32 mSndUp;
    /* 0x214 */ u32 mSndWl1;
    /* 0x218 */ u32 mSndWl2;
    /* 0x21C */ u32 mIss;
    /* 0x220 */ u32 mSndWnd;
    /* 0x224 */ u32 mRcvWnd;
    /* 0x228 */ u32 mRcvNxt;
    /* 0x22C */ u32 mRcvUp;
    /* 0x230 */ u32 mIrs;
    /* 0x234 */ u32 mRcvAdv;
    /* 0x238 */ u32 mSndMax;
    /* 0x23C */ u32 mCwnd;
    /* 0x240 */ u32 mSsthresh;
    /* 0x244 */ s16 mIdle;
    /* 0x246 */ s16 mRtt;
    /* 0x248 */ u32 mRtSeq;
    /* 0x24C */ s16 mSrtt;
    /* 0x24E */ s16 mRttVar;
    /* 0x250 */ u32 mMaxSndWnd;
    /* 0x254 */ u16 mRxtCur;
    /* 0x256 */ u8 unk256[2];
    /* 0x258 */ u32 mRxtShift;
    /* 0x25C */ s16 mRexmt;
    /* 0x25E */ s16 mPersist;
    /* 0x260 */ s16 mKeep;
    /* 0x262 */ s16 m2Msl;
    /* 0x264 */ u16 mMss;
    /* 0x266 */ u8 unk266[2];
    /* 0x268 */ u16 mLport;
    /* 0x26A */ u16 mFport;
    /* 0x26C */ u8 unk26C[0x27C - 0x26C];
    /* 0x27C */ u8 mLocal[0x14];
    /* 0x290 */ u8 unk290[0x2C8 - 0x290];
    /* 0x2C8 */ s32 m2C8;
    /* 0x2CC */ s32 m2CC;
    /* 0x2D0 */ s32 m2D0;
    /* 0x2D4 */ s16 m2D4;
    /* 0x2D6 */ u8 unk2D6[0x2F0 - 0x2D6];
    /* 0x2F0 */ s32 m2F0;
    /* 0x2F4 */ u32 m2F4;
    /* 0x2F8 */ u8 unk2F8[0x324 - 0x2F8];
    /* 0x324 */ u32 m324;
    /* 0x328 */ u8 unk328[0x538 - 0x328];
    /* 0x538 */ s16 m538;
    /* 0x53A */ u8 unk53A[2];
    /* 0x53C */ u32 m53C;
    /* 0x540 */ s32 mCcMode;
    /* 0x544 */ u8 unk544[0x55C - 0x544];
} TcpInCb;

/* The globals tcp_input reads (lbl_804A2480). */
typedef struct TcpInGlob {
    /* 0x00 */ u8 unk0[0x18];
    /* 0x18 */ u32 mIss;
    /* 0x1C */ u8 unk1C[2];
    /* 0x1E */ s16 mRexmtThresh;
    /* 0x20 */ u8 unk20[4];
    /* 0x24 */ s16 m2Msl;
    /* 0x26 */ u8 unk26[0xA0 - 0x26];
    /* 0xA0 */ s16 mA0;
} TcpInGlob;

/* A segment as tcp_input gets it. */
typedef struct TcpInPkt {
    /* 0x00 */ u8 unk0[8];
    /* 0x08 */ u32 mLen;
    /* 0x0C */ s16 mHdrLen;
    /* 0x0E */ u8 unkE[0xA];
    /* 0x18 */ u32 m18;
    /* 0x1C */ BufCursor mCur;
} TcpInPkt;

#ifndef MIN
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#endif
#ifndef MAX
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#endif
#define TIG ((TcpInGlob *)&lbl_804A2480)
#define TIDX(t) ((s16)((Tcb *)(t) - gTcbTable))
#define TNOTIFY(t, ev) fn_8009F018(TIDX(t), (t)->m2D0, 3, ev)

/* The congestion window for a new connection, by the congestion mode. */
static inline void TcpInitCwnd(TcpInCb *t) {
    switch (t->mCcMode) {
    case 1:
        t->mCwnd = t->mMss;
        break;
    case 2:
        t->mCwnd = t->mMss << 1;
        break;
    case 3:
        t->mCwnd = MIN(t->mMss << 2, MAX(t->mMss << 1, 0x111C));
        break;
    default:
        t->mCwnd = fn_8009A4AC((u8 *)t);
        break;
    }
}

/* Enters TIME_WAIT. */
static inline void TcpTimeWait(TcpInCb *t) {
    t->mState = 10;
    if ((u32)fn_8009A478((u8 *)t) == 0) {
        fn_8009A308((u8 *)t);
    }
    if ((u32)fn_8009A470((u8 *)t) == 0) {
        fn_8009A2B8((u8 *)t);
    }
    fn_80095918((u8 *)t);
    t->m2Msl = 0x78;
}

/* TCP input (BSD tcp_input): checks a segment, finds its connection (or a
 * listener), runs the state machine on it (SYN handling, trimming to the
 * window, RST, ACK processing with fast retransmit and the RTT estimate,
 * window update, urgent data, data delivery and FIN), and answers. */
s32 fn_80096910(u8 *arg0, u8 *src, u8 *dst) {
    s16 oflags;
    u32 tmp;
    TcpHdr hdr;
    TcpHdr *th;
    TcpInCb *t;
    TcpInCb *c;
    s16 i;
    TcpInCb *nt;
    s16 tiflags;
    u16 tlen;
    u32 iss;
    u8 *optp;
    s32 drop;
    s16 optlen;
    TcpInPkt *m;
    u16 off;
    s32 needoutput;
    s32 todrop;
    s32 acked;
    u32 n;
    u32 win;

    m = (TcpInPkt *)arg0;
    optp = (u8 *)m + 0x18;
    needoutput = 0;
    drop = 0;
    iss = 0;
    m->mLen = m->mLen - m->mHdrLen;
    m->mHdrLen = 0;
    {
        u8 *p = (u8 *)fn_80081840(optp + 4);
        fn_80074960(&hdr.mSrcPort, p, 2);
        fn_80074960(&hdr.mDstPort, p + 2, 2);
        fn_80074960(&hdr.mSeq, p + 4, 4);
        fn_80074960(&hdr.mAck, p + 8, 4);
        fn_80074960(&hdr.mOffset, p + 0xC, 1);
        fn_80074960(&hdr.mFlags, p + 0xD, 1);
        fn_80074960(&hdr.mWindow, p + 0xE, 2);
        fn_80074960(&hdr.mSum, p + 0x10, 2);
        fn_80074960(&hdr.mUrgent, p + 0x12, 2);
    }
    th = &hdr;
    tiflags = hdr.mFlags;
    oflags = tiflags;
    off = hdr.mOffset >> 2;
    if (m->mLen < 0x14) {
        return -1;
    }
    if (fn_80088AB4(src, dst, 6, m, 0)) {
        goto drop;
    }
    optlen = off - 0x14;
    if (optlen != 0) {
        optp = (u8 *)fn_80081840(&m->mCur) + 0x14;
    } else {
        optp = NULL;
    }
    if (off < 0x14) {
        goto drop;
    }
    if ((u16)m->mLen < off) {
        goto drop;
    }
    fn_80074960(&tmp, &th->mSeq, 4);
    fn_80074960(&th->mSeq, &tmp, 4);
    fn_80074960(&tmp, &th->mAck, 4);
    fn_80074960(&th->mAck, &tmp, 4);
    tlen = m->mLen - off;

findpcb:
    t = NULL;
    for (c = (TcpInCb *)gTcbTable, i = 0; i < lbl_804A2480.mCount; c++, i++) {
        if (c->mUsed != 0 && c->mState != 1 && c->mState != -1 && fn_80088DC0(c->mLocal, src) == 0 &&
            c->mFport == hdr.mSrcPort && c->mLport == hdr.mDstPort) {
            t = c;
            break;
        }
    }
    if (t == NULL) {
        for (c = (TcpInCb *)gTcbTable, i = 0; i < lbl_804A2480.mCount; c++, i++) {
            if (c->mUsed != 0 && c->mState == 1 && c->mLport == hdr.mDstPort &&
                (fn_80088DC0(c->mLocal, src) == 0 || fn_80088D58(c->mLocal) != 0) &&
                (c->mFport == hdr.mSrcPort || c->mFport == 0)) {
                t = c;
                break;
            }
        }
    }
    if (t == NULL) {
        goto dropwithreset;
    }
    if (t->mState == 0) {
        if (t->mTFlags & 0x80) {
            goto drop;
        }
        if (t->mOpts & 4) {
            goto drop;
        }
    }
    if (t->mState != 1) {
        t->mIdle = 0;
        t->mKeep = t->m2D4;
    }
    if (optp != NULL && t->mState != 1) {
        fn_80098064((u8 *)t, optp, optlen, (u8 *)th);
    }
    t->mRcvWnd = (u16)(t->mRcvAdv - t->mRcvNxt);

    switch (t->mState) {
    case 1: {
        if (tiflags & 4) {
            TNOTIFY(t, 10);
            goto drop;
        }
        if (tiflags & 0x10) {
            goto dropwithreset;
        }
        if (!(tiflags & 2)) {
            goto drop;
        }
        if (fn_80088CF8(dst, 0) == 1) {
            goto drop;
        }
        nt = (TcpInCb *)fn_800966F8((u8 *)t, (u16 *)th, src, dst);
        if (nt == NULL) {
            goto drop;
        }
        if (optp != NULL) {
            fn_80098064((u8 *)nt, optp, optlen, (u8 *)th);
        }
        if (iss) {
            nt->mIss = iss;
        } else {
            nt->mIss = TIG->mIss;
        }
        TIG->mIss += 0xFA00;
        nt->mIrs = hdr.mSeq;
        nt->mSndUna = nt->mSndNxt = nt->mSndMax = nt->mSndUp = nt->m2F4 = nt->m324 = nt->mIss;
        nt->mRcvAdv = nt->mRcvNxt = nt->mIrs + 1;
        nt->mTFlags |= 1;
        nt->mState = 3;
        nt->mKeep = 0x96;
        TcpInitCwnd(nt);
        nt->m2D0 = t->m2CC;
        t->m2CC = 0;
        fn_8009EB78(TIDX(t), t->m2C8, TIDX(nt), nt->mLocal, nt->mLport, nt->mFport);
        t = nt;
        goto trimthenstep6;
    }
    case 2: {
        s32 ack = tiflags & 0x10;
        if ((ack && (s32)(hdr.mAck - t->mIss) <= 0) || (s32)(hdr.mAck - t->mSndMax) > 0) {
            TNOTIFY(t, 14);
            goto dropwithreset;
        }
        if (tiflags & 4) {
            TNOTIFY(t, 10);
            if (ack) {
                fn_8009541C((u8 *)t, 1);
            }
            goto drop;
        }
        if (!(tiflags & 2)) {
            goto drop;
        }
        if (ack) {
            t->mSndUna = hdr.mAck;
            t->m2F4 = hdr.mAck;
            if ((s32)(t->mSndNxt - t->mSndUna) < 0) {
                t->mSndNxt = t->mSndUna;
            }
        }
        t->mRexmt = 0;
        t->mIrs = hdr.mSeq;
        t->mRcvAdv = t->mRcvNxt = t->mIrs + 1;
        t->mTFlags |= 1;
        if (ack && (s32)(t->mSndUna - t->mIss) > 0) {
            TNOTIFY(t, 1);
            t->mState = 4;
            t->mMss = fn_800966A8((u8 *)t);
            TcpInitCwnd(t);
            if (t->mRtt) {
                t->mSrtt = t->mRtt << 3;
                t->mRttVar = t->mRtt << 1;
                t->mRxtCur = (t->mSrtt >> 3) + t->mRttVar;
                if (t->mRxtCur < 2) {
                    t->mRxtCur = 2;
                } else if (t->mRxtCur > 0x80) {
                    t->mRxtCur = 0x80;
                }
                t->mRtt = 0;
            }
        } else {
            t->mState = 3;
        }
    trimthenstep6:
        hdr.mSeq++;
        if (tlen > t->mRcvWnd) {
            tlen = t->mRcvWnd;
            tiflags &= ~1;
        }
        t->mSndWl1 = hdr.mSeq - 1;
        t->mRcvUp = hdr.mSeq;
        goto step6;
    }
    }

    todrop = t->mRcvNxt - hdr.mSeq;
    if (todrop > 0) {
        if (tiflags & 2) {
            hdr.mSeq++;
            tiflags &= ~2;
            if (hdr.mUrgent > 1) {
                hdr.mUrgent--;
            } else {
                tiflags &= ~0x20;
            }
            todrop--;
        }
        if (todrop > tlen || (todrop == tlen && !(tiflags & 1))) {
            if (!(tiflags & 1) || tlen != todrop + 1) {
                goto dropafterack;
            }
            tiflags &= ~1;
            todrop = tlen;
            t->mTFlags |= 1;
        }
        drop += todrop;
        hdr.mSeq += todrop;
        tlen -= (u16)todrop;
        if (hdr.mUrgent > (u16)todrop) {
            hdr.mUrgent -= (u16)todrop;
        } else {
            hdr.mUrgent = 0;
            tiflags &= ~0x20;
        }
    }
    todrop = (hdr.mSeq + tlen) - (t->mRcvNxt + t->mRcvWnd);
    if (todrop > 0) {
        if (todrop >= tlen) {
            if ((tiflags & 2) && t->mState == 10 && t->mRecvCount == 0 && (s32)(hdr.mSeq - t->mRcvNxt) > 0) {
                iss = t->mRcvNxt + 0x1F400;
                TNOTIFY(t, 4);
                t->mTFlags |= 0x80;
                fn_80096544((u8 *)t);
                goto findpcb;
            }
            if (t->mRcvWnd != 0 || hdr.mSeq != t->mRcvNxt) {
                goto dropafterack;
            }
            t->mTFlags |= 1;
        }
        tlen -= (u16)todrop;
        tiflags &= ~9;
    }
    if (tiflags & 4) {
        TNOTIFY(t, 10);
        switch (t->mState) {
        case 3:
        case 4:
        case 5:
        case 6:
        case 9:
            t->mState = 0;
            TNOTIFY(t, 4);
            fn_8009E410(TIDX(t), t->m1FC, -5);
            fn_8009DFD8(TIDX(t), t->m200, -5);
            if (fn_80096544((u8 *)t) != NULL) {
                t->mState = -1;
            }
            goto drop;
        case 7:
        case 8:
        case 10:
            TNOTIFY(t, 4);
            t->mTFlags |= 0x80;
            fn_80096544((u8 *)t);
            goto drop;
        }
    }
    if (tiflags & 2) {
        goto dropafterack;
    }
    if (!(tiflags & 0x10)) {
        goto drop;
    }
    switch (t->mState) {
    case 3:
        if ((s32)(t->mSndUna - hdr.mAck) > 0 || (s32)(hdr.mAck - t->mSndMax) > 0) {
            goto dropwithreset;
        }
        TNOTIFY(t, 1);
        t->mState = 4;
        t->mMss = fn_800966A8((u8 *)t);
        TcpInitCwnd(t);
        t->mCwnd -= t->mMss;
        t->mSndWl1 = hdr.mSeq - 1;
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
        if ((s32)(hdr.mAck - t->mSndUna) <= 0 && t->mSndUna == t->m2F4) {
            if (tlen == 0 && hdr.mWindow == t->mSndWnd) {
                if (t->mRexmt == 0 || hdr.mAck != t->mSndUna) {
                    t->mDupAcks = 0;
                } else if (++t->mDupAcks == (u8)TIG->mRexmtThresh) {
                    u32 onxt = t->mSndNxt;
                    win = MIN(t->mSndWnd, t->mCwnd) / 2 / t->mMss;
                    if (fn_80098304((u8 *)t) == 0) {
                        t->m2F4 = t->mSndNxt;
                        t->mDupAcks--;
                        goto newack;
                    }
                    if (win < 2) {
                        win = 2;
                    }
                    t->mSsthresh = win * t->mMss;
                    t->mRexmt = 0;
                    t->mRtt = 0;
                    t->mSndNxt = hdr.mAck;
                    t->mCwnd = t->mMss;
                    fn_80095930((u8 *)t);
                    t->mCwnd = t->mSsthresh + t->mMss * t->mDupAcks;
                    if ((s32)(onxt - t->mSndNxt) > 0) {
                        t->mSndNxt = onxt;
                    }
                    goto drop;
                } else if (t->mDupAcks > (u8)TIG->mRexmtThresh) {
                    t->mCwnd += t->mMss;
                    fn_80095930((u8 *)t);
                    goto drop;
                }
            } else {
                t->mDupAcks = 0;
            }
            break;
        }
    newack:
        if ((s32)(t->mSndUna - t->m2F4) < 0 && (s32)(hdr.mAck - t->m2F4) < 0) {
            if (tlen == 0 && hdr.mWindow <= t->mSndWnd) {
                if (hdr.mAck != t->mSndUna) {
                    acked = hdr.mAck - t->mSndUna;
                    fn_8009B73C(acked, t);
                    t->mSndWnd -= acked;
                    if (hdr.mWindow > t->mSndWnd) {
                        t->mSndWnd = hdr.mWindow;
                    }
                    t->mSndUna = hdr.mAck;
                }
                if (++t->mDupAcks == (u8)TIG->mRexmtThresh) {
                    win = MIN(t->mSndWnd, t->mCwnd) / 2 / t->mMss;
                    t->m2F0 = t->mSndNxt - t->mSndUna - t->mMss * t->mDupAcks - t->mMss;
                    if (t->m2F0 < 0) {
                        t->m2F0 = 0;
                    }
                    if (win < 2) {
                        win = 2;
                    }
                    t->mSsthresh = win * t->mMss;
                    t->mRexmt = 0;
                    t->mRtt = 0;
                    t->mCwnd = t->m2F0 + t->mMss;
                    fn_80095930((u8 *)t);
                    t->mCwnd = t->mSsthresh;
                    goto drop;
                } else if (t->mDupAcks > (u8)TIG->mRexmtThresh) {
                    t->m2F0 -= t->mMss;
                    fn_80095930((u8 *)t);
                    goto drop;
                }
            } else if (hdr.mWindow > t->mSndWnd) {
                t->mSndWnd = hdr.mWindow;
            } else {
                t->mDupAcks = 0;
            }
            break;
        }
        fn_80098320((u8 *)t);
        t->m2F0 = 0;
        t->m2F4 = hdr.mAck;
        if (t->mDupAcks > TIG->mRexmtThresh && t->mCwnd > t->mSsthresh) {
            t->mCwnd = t->mSsthresh;
        }
        t->mDupAcks = 0;
        if ((s32)(hdr.mAck - t->mSndMax) > 0) {
            goto dropafterack;
        }
        acked = hdr.mAck - t->mSndUna;
        if (t->mRtt && (s32)(hdr.mAck - t->mRtSeq) > 0) {
            if (t->mSrtt != 0) {
                s16 delta = t->mRtt - 1 - (t->mSrtt >> 3);
                if ((t->mSrtt += delta) <= 0) {
                    t->mSrtt = 1;
                }
                if (delta < 0) {
                    delta = -delta;
                }
                delta -= t->mRttVar >> 2;
                if ((t->mRttVar += delta) <= 0) {
                    t->mRttVar = 1;
                }
            } else {
                t->mSrtt = t->mRtt << 3;
                t->mRttVar = t->mRtt << 1;
            }
            t->mRtt = 0;
        }
        if (acked > 0 && t->mRxtShift) {
            t->mRxtShift = 0;
            t->mRxtCur = (t->mSrtt >> 3) + t->mRttVar;
            if (t->mRxtCur < 2) {
                t->mRxtCur = 2;
            } else if (t->mRxtCur > 0x80) {
                t->mRxtCur = 0x80;
            }
        }
        if (hdr.mAck == t->mSndMax) {
            if (t->mRexmt) {
                t->mRexmt = 0;
                t->mRxtShift = 0;
            }
            needoutput = 1;
        } else if (t->mPersist == 0) {
            t->mRexmt = t->mRxtCur;
        }
        if (acked == 0) {
            break;
        }
        {
            u32 cw = t->mCwnd;
            u16 incr = t->mMss;
            if (cw > t->mSsthresh) {
                incr = MAX(incr * incr / cw, 1);
            }
            cw = MIN((s32)(cw + incr), 0xFFFF);
            t->mCwnd = (u16)cw;
        }
        n = fn_8009A478((u8 *)t);
        if (acked > (s32)n) {
            acked = 1;
        } else {
            n = acked;
            acked = 0;
        }
        fn_8009B73C(n, t);
        t->mSndWnd -= (u16)n;
        t->mSndUna = hdr.mAck;
        if ((s32)(t->mSndNxt - t->mSndUna) < 0) {
            t->mSndNxt = t->mSndUna;
        }
        switch (t->mState) {
        case 6:
            if (acked) {
                if (t->mOpts & 4) {
                    t->m2Msl = TIG->m2Msl;
                }
                t->mState = 9;
            }
            break;
        case 7:
            if (acked) {
                TcpTimeWait(t);
            }
            break;
        case 8:
            if (acked) {
                TNOTIFY(t, 4);
                fn_80096544((u8 *)t);
                goto drop;
            }
            break;
        case 10:
            t->m2Msl = 0x78;
            goto dropafterack;
        }
        break;
    }
    goto step6;

step6:
    if ((tiflags & 0x10) &&
        ((s32)(t->mSndWl1 - hdr.mSeq) < 0 ||
         (t->mSndWl1 == hdr.mSeq && ((s32)(t->mSndWl2 - hdr.mAck) < 0 || (t->mSndWl2 == hdr.mAck && hdr.mWindow > t->mSndWnd))))) {
        t->mSndWnd = hdr.mWindow;
        t->mSndWl1 = hdr.mSeq;
        t->mSndWl2 = hdr.mAck;
        if (t->mSndWnd > t->mMaxSndWnd) {
            t->mMaxSndWnd = t->mSndWnd;
        }
        needoutput = 1;
    }
    if ((tiflags & 0x20) && hdr.mUrgent != 0 && !(t->mTFlags & 8)) {
        if ((u32)(hdr.mUrgent + fn_8009A49C((u8 *)t)) > 0x10000) {
            hdr.mUrgent = 0;
            tiflags &= ~0x20;
        } else if ((s32)(hdr.mSeq + hdr.mUrgent - t->mRcvUp) > 0) {
            t->mRcvUp = hdr.mSeq + hdr.mUrgent;
        }
    } else if (t->mRcvNxt != t->mRcvUp) {
        t->mRcvUp = t->mRcvNxt;
    }
    if ((tlen != 0 || (tiflags & 1)) && !(t->mTFlags & 8)) {
        if (hdr.mSeq == t->mRcvNxt && (t->mState == 4 || (t->mOpts & 0xC))) {
            tiflags = oflags & 1;
            t->mRcvNxt += tlen;
            if (!(t->mOpts & 4)) {
                fn_8009A948(m, (u16)(off + drop), t);
            }
            if (t->m53C == 0) {
                if (t->m538 == 0) {
                    t->m538 = TIG->mA0 / 100;
                }
            } else {
                t->mTFlags |= 1;
            }
        } else {
            if ((s32)(hdr.mSeq - t->mRcvNxt) > 0) {
                fn_8009B058(m, (u16)(off + drop), t, th);
            }
            tiflags &= ~1;
            t->mTFlags |= 1;
        }
    } else {
        tiflags &= ~1;
    }
    if (tiflags & 1) {
        TNOTIFY(t, 2);
        if (!(t->mTFlags & 8)) {
            fn_8009A860(t);
            t->mTFlags |= 1;
            t->mRcvNxt++;
        }
        t->mTFlags |= 8;
        switch (t->mState) {
        case 3:
        case 4:
            t->mState = 5;
            break;
        case 6:
            t->mState = 7;
            break;
        case 9:
            TcpTimeWait(t);
            break;
        case 10:
            t->m2Msl = 0x78;
            break;
        }
    }
    if (needoutput || (t->mTFlags & 1)) {
        fn_80095930((u8 *)t);
    }
    return 0;

dropafterack:
    if (tiflags & 4) {
        goto drop;
    }
    t->mTFlags |= 1;
    fn_80095930((u8 *)t);
    return 0;

dropwithreset:
    if (tiflags & 4) {
        goto drop;
    }
    if (fn_80088CF8(dst, 0) == 1) {
        goto drop;
    }
    if (tiflags & 0x10) {
        if (fn_80096358(src, dst, hdr.mDstPort, hdr.mSrcPort, hdr.mAck, 0, 4) < 0) {
            return -1;
        }
    } else {
        if (tiflags & 2) {
            tlen++;
        }
        if (fn_80096358(src, dst, hdr.mDstPort, hdr.mSrcPort, 0, hdr.mSeq + tlen, 0x14) < 0) {
            return -1;
        }
    }
    return 0;

drop:
    return 0;
}

s32 fn_80098064(u8 *arg0, u8 *arg1, s16 arg2, u8 *arg3) {
    u16 sp1C;
    u16 sp18;
    s16 var_r27;
    s16 var_r29;
    s32 temp_r30;
    s32 temp_r3_2;
    s32 var_r26;
    u16 var_r4;
    u8 temp_r0;
    u8 temp_r3;
    u8 var_r28;
    u8 *temp_r31;
    u8 *var_r20;
    u8 *var_r23;
    u8 *var_r25;

    temp_r31 = ((u8*)&lbl_804A2480) + 0x78;
    var_r23 = arg1;
    var_r29 = 0;
loop_27:
    if (var_r29 < arg2) {
        temp_r0 = FIELD(var_r23, u8 *, 0);
        if (temp_r0 != 0) {
            if (temp_r0 == 1) {
                var_r28 = 1;
            } else {
                var_r28 = FIELD(var_r23, u8 *, 1);
                switch ((s32) temp_r0) {            /* irregular */
                case 2:
                    if ((var_r28 == 4) && (FIELD(arg3, u8 *, 0xD) & 2)) {
                        fn_80074960(&sp1C, var_r23 + 2, 2);
                        FIELD(arg0, u16 *, 0x266) = sp1C;
                    }
                    break;
                case 4:
                    if (var_r28 == 2) {
                        temp_r3 = FIELD(arg0, u8 *, 0x2E8);
                        if (temp_r3 & 1) {
                            FIELD(arg0, u8 *, 0x2E8) = (u8) (temp_r3 | 2);
                        }
                    }
                    break;
                case 5:
                    var_r26 = FIELD(arg0, s32 *, 0x208);
                    if ((((var_r28 - 2) % 8) == 0) && (var_r28 <= 0x22U) && (var_r28 >= 0xAU)) {
                        var_r20 = temp_r31;
                        var_r25 = var_r23 + 2;
                        temp_r30 = (s32) (var_r28 - 2) / 8;
                        var_r27 = 0;
loop_23:
                        if (var_r27 < temp_r30) {
                            fn_80074960(&sp18, var_r25, 4);
                            FIELD(var_r20, s32 *, 0) = (s32) sp18;
                            fn_80074960(&sp18, var_r25 + 4, 4);
                            var_r25 += 8;
                            FIELD(var_r20, s32 *, 4) = (s32) sp18;
                            temp_r3_2 = FIELD(var_r20, s32 *, 4);
                            if ((temp_r3_2 - var_r26) > 0) {
                                var_r26 = temp_r3_2;
                            }
                            var_r20 += 8;
                            var_r27 += 1;
                            goto loop_23;
                        }
                        fn_80098520(arg0, arg3, temp_r31, (s16) temp_r30);
                        if (fn_800984C0(arg0, var_r26) != 0) {
                            FIELD(arg0, s32 *, 0x328) = (s32) FIELD(arg0, s32 *, 0x208);
                        }
                    }
                    break;
                }
            }
            var_r29 += var_r28;
            var_r23 += var_r28;
            goto loop_27;
        }
    }
    var_r4 = FIELD(arg0, u16 *, 0x266);
    if ((s32) var_r4 < fn_800966A8(arg0)) {

    } else {
        var_r4 = (u16) fn_800966A8(arg0);
    }
    FIELD(arg0, u16 *, 0x264) = var_r4;
    return 0;
}

/* The timed-segment list as fn_80098254 sees it: up to 32 entries at 0x330. */
typedef struct TcbTimedTab {
    u8 pad[0x320];
    s16 mCount;
    u8 pad322[0x330 - 0x322];
    TcbTimed mEnts[32];
} TcbTimedTab;

void fn_80098254(u8 *arg0, s16 pos, s32 seq, s32 end) {
    TcbTimedTab *t = (TcbTimedTab *)arg0;
    s16 i;

    if (pos >= 0 && pos <= t->mCount + 1 && pos <= 0x1F) {
        if (t->mCount >= 0x1F) {
            t->mCount = 0x1E;
        }
        for (i = t->mCount; i >= pos; i--) {
            t->mEnts[i + 1] = t->mEnts[i];
        }
        t->mEnts[pos].mSeq = seq;
        t->mEnts[pos].mTime = end;
        t->mEnts[pos].mEnd = end;
        t->mEnts[pos].mC = ((Tcb *)arg0)->mNow;
        t->mCount++;
    }
}

s16 fn_80098304(u8 *arg0) {
    if ((s16) FIELD(arg0, s16 *, 0x320) == -1) {
        return 1;
    }
    return 0;
}

void fn_80098320(u8 *arg0) {
    FIELD(arg0, s16 *, 0x320) = -1;
    FIELD(arg0, s32 *, 0x328) = (s32) FIELD(arg0, s32 *, 0x324);
}

void fn_80098334(u8 *arg0, s32 arg1, s32 arg2) {
    Tcb *t;
    TcbTimed *e;
    TcbTimed *p;
    s16 i;

    t = (Tcb *) arg0;
    t->mSentBytes += arg2 - arg1;
    e = t->mTimed;
    p = t->mTimed;
    for (i = 0; i <= t->mTimedCount; i++) {
        if ((s32) (arg1 - e->mEnd) < 0) {
            if (i == 0) {
                if ((s32) (arg2 - e->mEnd) <= 0) {
                    if ((s32) (arg2 - t->mTimed[0].mSeq) < 0) {
                        return;
                    }
                    t->mTimed[0].mSeq = arg2;
                    t->mTimed[0].mTime = t->mNow;
                    return;
                }
                t->mTimed[0].mSeq = e->mEnd;
                t->mTimed[0].mTime = t->mNow;
            } else {
                if ((s32) (arg2 - e->mEnd) <= 0) {
                    if ((s32) (arg2 - t->mTimed[i].mSeq) < 0) {
                        return;
                    }
                    t->mTimed[i].mSeq = arg2;
                    t->mTimed[i].mTime = t->mNow;
                    return;
                }
                p->mSeq = e->mEnd;
                p->mTime = t->mNow;
            }
        }
        e++;
        p++;
    }
}

/* Finds the first timed segment not yet acknowledged in full: its range
 * into *start and *end, and its length back (0 if there is none). */
s32 fn_800983FC(Tcb *t, s32 *start, s32 *end) {
    s16 last = t->mTimedCount;
    s16 i;

    if (last == -1) {
        *end = 0;
        *start = 0;
        return 0;
    }
    if ((s32)(t->mTimed[0].mSeq - t->mTimed[0].mEnd) < 0) {
        *start = t->mTimed[0].mSeq;
        *end = t->mTimed[0].mEnd;
        return *end - *start;
    }
    for (i = 0; i < last; i++) {
        if ((s32)(t->mTimed[i + 1].mSeq - t->mTimed[i + 1].mEnd) < 0) {
            *start = t->mTimed[i + 1].mSeq;
            *end = t->mTimed[i + 1].mEnd;
            return *end - *start;
        }
    }
    *end = 0;
    *start = 0;
    return 0;
}

s16 fn_800984C0(u8 *arg0, s32 now) {
    s16 count;
    s16 i;

    count = *(s16 *)(arg0 + 0x320);
    if (count == -1) {
        return 0;
    }
    if ((*(s32 *)(arg0 + 0x32C) - now) < 0) {
        return 1;
    }
    for (i = 0; i < count; i++) {
        if ((*(s32 *)(arg0 + 0x33C) - now) < 0) {
            return 1;
        }
        arg0 += 0x10;
    }
    return 0;
}

void fn_80098520(u8 *arg0, u8 *arg1, u8 *arg2, s16 arg3) {
    s16 temp_r3_2;
    s16 temp_r3_3;
    s16 temp_r5_2;
    s16 temp_r6_3;
    s16 temp_r6_5;
    s16 temp_r6_7;
    s16 temp_r7_2;
    s16 temp_r7_4;
    s16 temp_r7_6;
    s16 temp_r7_8;
    s16 var_r29;
    s16 var_r30;
    s16 var_r4;
    s16 var_r9;
    s16 var_r9_2;
    s16 var_r9_3;
    u8 * temp_r4_3;
    s32 temp_r0;
    s32 temp_r10;
    s32 temp_r11;
    s32 temp_r3;
    s32 temp_r3_4;
    s32 temp_r3_5;
    s32 temp_r3_6;
    s32 temp_r3_7;
    s32 temp_r4;
    s32 temp_r5;
    s32 temp_r6;
    s32 temp_r6_2;
    s32 temp_r6_4;
    s32 temp_r6_6;
    s32 temp_r6_8;
    s32 temp_r7;
    s32 temp_r7_3;
    s32 temp_r7_5;
    s32 temp_r7_7;
    s32 temp_r7_9;
    s32 temp_r8;
    s32 temp_r8_2;
    s32 temp_r9;
    s32 temp_r9_2;
    u8 *temp_r4_2;
    u8 *temp_r4_4;
    u8 *var_r10;
    u8 *var_r10_2;
    u8 *var_r10_3;
    u8 *var_r11;
    u8 *var_r11_2;
    u8 *var_r11_3;
    u8 *var_r31;
    u8 *var_r3;
    u8 *var_r4_2;
    u8 *var_r7;
    u8 *var_r8;

    if ((FIELD(arg1, s32 *, 8) - FIELD(arg0, s32 *, 0x324)) > 0) {
loop_1:
        if ((s16) FIELD(arg0, s16 *, 0x320) >= 0) {
            temp_r4 = FIELD(arg0, s32 *, 0x328);
            temp_r7 = FIELD(arg1, s32 *, 8);
            if ((temp_r7 - temp_r4) > 0) {
                FIELD(arg0, s32 *, 0x2EC) -= (temp_r4 - FIELD(arg0, s32 *, 0x324));
                FIELD(arg0, s32 *, 0x328) = (s32) FIELD(arg1, s32 *, 8);
                if ((s32) FIELD(arg0, s32 *, 0x2EC) < 0) {
                    FIELD(arg0, s32 *, 0x2EC) = 0;
                }
            } else {
                FIELD(arg0, s32 *, 0x2EC) -= (temp_r7 - FIELD(arg0, s32 *, 0x324));
                if ((s32) FIELD(arg0, s32 *, 0x2EC) < 0) {
                    FIELD(arg0, s32 *, 0x2EC) = 0;
                }
            }
            temp_r3 = FIELD(arg1, s32 *, 8);
            if ((temp_r3 - FIELD(arg0, s32 *, 0x334)) >= 0) {
                FIELD(arg0, s32 *, 0x328) = (s32) FIELD(arg0, s32 *, 0x338);
                FIELD(arg0, s32 *, 0x32C) = (s32) FIELD(arg0, s32 *, 0x33C);
                FIELD(arg0, s32 *, 0x324) = (s32) FIELD(arg0, s32 *, 0x334);
                temp_r3_2 = FIELD(arg0, s16 *, 0x320);
                if ((temp_r3_2 >= 0) && (temp_r3_2 >= 0)) {
                    var_r7 = arg0;
                    var_r8 = arg0;
                    var_r4 = 0;
loop_12:
                    temp_r3_3 = FIELD(arg0, s16 *, 0x320);
                    if (var_r4 < temp_r3_3) {
                        var_r4 += 1;
                        FIELD(var_r8, s32 *, 0x330) = (s32) FIELD(var_r7, s32 *, 0x340);
                        FIELD(var_r8, s32 *, 0x334) = (s32) FIELD(var_r7, s32 *, 0x344);
                        temp_r3_4 = FIELD(var_r7, s32 *, 0x348);
                        temp_r0 = FIELD(var_r7, s32 *, 0x34C);
                        var_r7 += 0x10;
                        FIELD(var_r8, s32 *, 0x338) = temp_r3_4;
                        FIELD(var_r8, s32 *, 0x33C) = temp_r0;
                        var_r8 += 0x10;
                        goto loop_12;
                    }
                    FIELD(arg0, s16 *, 0x320) = (s16) (temp_r3_3 - 1);
                }
                goto loop_1;
            }
            if ((temp_r3 - FIELD(arg0, s32 *, 0x330)) >= 0) {
                FIELD(arg0, s16 *, 0x320) = -1;
                FIELD(arg0, s32 *, 0x328) = (s32) FIELD(arg0, s32 *, 0x324);
            }
        }
        FIELD(arg0, s32 *, 0x324) = (s32) FIELD(arg1, s32 *, 8);
    }
    var_r31 = arg2;
    var_r30 = 0;
loop_78:
    if (var_r30 < arg3) {
        temp_r5 = FIELD(var_r31, s32 *, 4);
        temp_r6 = FIELD(var_r31, s32 *, 0);
        if ((temp_r6 - temp_r5) < 0) {
            if ((temp_r7_2 = FIELD(arg0, s16 *, 0x320)) == -1) {
                FIELD(arg0, s32 *, 0x328) = (s32) FIELD(arg1, s32 *, 8);
                FIELD(arg0, s32 *, 0x32C) = (s32) FIELD(arg0, s32 *, 0x238);
                fn_80098254(arg0, 0, FIELD(var_r31, s32 *, 0), FIELD(var_r31, s32 *, 4));
            } else {
                temp_r3_5 = FIELD(arg0, s32 *, 0x324);
                if ((temp_r5 - temp_r3_5) > 0) {
                    if ((temp_r6 - temp_r3_5) <= 0) {
                        FIELD(arg0, s16 *, 0x320) = -1;
                        FIELD(arg0, s32 *, 0x328) = (s32) FIELD(arg0, s32 *, 0x324);
                    } else {
                        if ((temp_r6 - FIELD(arg0, s32 *, 0x330)) <= 0) {
                            temp_r3_6 = FIELD(arg0, s32 *, 0x328);
                            if ((temp_r6 - temp_r3_6) < 0) {
                                FIELD(arg0, s32 *, 0x2EC) -= (temp_r3_6 - temp_r6);
                                FIELD(arg0, s32 *, 0x328) = (s32) FIELD(var_r31, s32 *, 0);
                                if ((s32) FIELD(arg0, s32 *, 0x2EC) < 0) {
                                    FIELD(arg0, s32 *, 0x2EC) = 0;
                                }
                            }
                            fn_80098254(arg0, 0, FIELD(var_r31, s32 *, 0), FIELD(var_r31, s32 *, 4));
                            var_r29 = 0;
                            goto block_47;
                        }
                        var_r3 = arg0 + 0x10;
                        var_r4_2 = var_r3;
                        var_r29 = 1;
loop_44:
                        if (var_r29 <= temp_r7_2) {
                            temp_r8 = FIELD(var_r31, s32 *, 0);
                            if ((temp_r8 - FIELD(var_r3, s32 *, 0x330)) <= 0) {
                                temp_r9 = FIELD(var_r4_2, s32 *, 0x324);
                                if ((temp_r8 - temp_r9) < 0) {
                                    if ((FIELD(var_r31, s32 *, 4) - temp_r9) >= 0) {
                                        temp_r4_2 = arg0 + (var_r29 * 0x10);
                                        temp_r6_2 = FIELD(temp_r4_2, s32 *, 0x328);
                                        if ((temp_r5 - temp_r6_2) > 0) {
                                            FIELD(arg0, s32 *, 0x2EC) -= (temp_r6_2 - FIELD(temp_r4_2, s32 *, 0x324));
                                            FIELD(temp_r4_2, s32 *, 0x324) = (s32) FIELD(var_r31, s32 *, 4);
                                            FIELD(temp_r4_2, s32 *, 0x328) = (s32) FIELD(var_r31, s32 *, 4);
                                            if ((s32) FIELD(arg0, s32 *, 0x2EC) < 0) {
                                                FIELD(arg0, s32 *, 0x2EC) = 0;
                                            }
                                        } else {
                                            FIELD(arg0, s32 *, 0x2EC) -= (temp_r5 - FIELD(temp_r4_2, s32 *, 0x324));
                                            FIELD(temp_r4_2, s32 *, 0x324) = (s32) FIELD(var_r31, s32 *, 4);
                                            if ((s32) FIELD(arg0, s32 *, 0x2EC) < 0) {
                                                FIELD(arg0, s32 *, 0x2EC) = 0;
                                            }
                                        }
                                        var_r29 = var_r29 - 1;
                                    } else {
                                        goto block_43;
                                    }
                                } else {
                                    temp_r4_3 = arg0 + ((var_r29 * 0x10) + 0x328);
                                    temp_r3_7 = *temp_r4_3;
                                    if ((temp_r6 - temp_r3_7) < 0) {
                                        FIELD(arg0, s32 *, 0x2EC) -= (temp_r3_7 - temp_r6);
                                        *temp_r4_3 = FIELD(var_r31, s32 *, 0);
                                        if ((s32) FIELD(arg0, s32 *, 0x2EC) < 0) {
                                            FIELD(arg0, s32 *, 0x2EC) = 0;
                                        }
                                    }
                                    fn_80098254(arg0, var_r29, FIELD(var_r31, s32 *, 0), FIELD(var_r31, s32 *, 4));
                                }
                            } else {
block_43:
                                var_r3 += 0x10;
                                var_r4_2 += 0x10;
                                var_r29 += 1;
                                goto loop_44;
                            }
                        }
                        if (var_r29 == (s32) (FIELD(arg0, s16 *, 0x320) + 1)) {
                            fn_80098254(arg0, var_r29, FIELD(var_r31, s32 *, 0), FIELD(var_r31, s32 *, 4));
                        } else {
block_47:
                            temp_r5_2 = var_r29 + 1;
                            temp_r4_4 = arg0 + (var_r29 * 0x10);
                            temp_r8_2 = temp_r5_2 * 0x10;
loop_75:
                            if (temp_r5_2 <= (s16) FIELD(arg0, s16 *, 0x320)) {
                                temp_r7_3 = FIELD(temp_r4_4, s32 *, 0x334);
                                if ((temp_r7_3 - FIELD(temp_r4_4, s32 *, 0x340)) >= 0) {
                                    temp_r10 = FIELD(temp_r4_4, s32 *, 0x344);
                                    temp_r9_2 = temp_r7_3 - temp_r10;
                                    if (temp_r9_2 >= 0) {
                                        temp_r11 = FIELD(temp_r4_4, s32 *, 0x348);
                                        if ((temp_r11 - temp_r7_3) > 0) {
                                            FIELD(arg0, s32 *, 0x2EC) -= temp_r9_2;
                                            FIELD(temp_r4_4, s32 *, 0x338) = (s32) FIELD(temp_r4_4, s32 *, 0x348);
                                            temp_r7_4 = FIELD(arg0, s16 *, 0x320);
                                            if ((temp_r7_4 >= 0) && (temp_r5_2 >= 0) && (temp_r5_2 <= temp_r7_4)) {
                                                var_r10 = arg0 + temp_r8_2;
                                                var_r9 = temp_r5_2;
                                                var_r11 = var_r10;
loop_55:
                                                temp_r6_3 = FIELD(arg0, s16 *, 0x320);
                                                if (var_r9 < temp_r6_3) {
                                                    var_r9 += 1;
                                                    FIELD(var_r11, s32 *, 0x330) = (s32) FIELD(var_r10, s32 *, 0x340);
                                                    FIELD(var_r11, s32 *, 0x334) = (s32) FIELD(var_r10, s32 *, 0x344);
                                                    temp_r7_5 = FIELD(var_r10, s32 *, 0x348);
                                                    temp_r6_4 = FIELD(var_r10, s32 *, 0x34C);
                                                    var_r10 += 0x10;
                                                    FIELD(var_r11, s32 *, 0x338) = temp_r7_5;
                                                    FIELD(var_r11, s32 *, 0x33C) = temp_r6_4;
                                                    var_r11 += 0x10;
                                                    goto loop_55;
                                                }
                                                FIELD(arg0, s16 *, 0x320) = (s16) (temp_r6_3 - 1);
                                            }
                                            if ((s32) FIELD(arg0, s32 *, 0x2EC) < 0) {
                                                FIELD(arg0, s32 *, 0x2EC) = 0;
                                            }
                                        } else {
                                            FIELD(arg0, s32 *, 0x2EC) -= (temp_r11 - temp_r10);
                                            temp_r7_6 = FIELD(arg0, s16 *, 0x320);
                                            if ((temp_r7_6 >= 0) && (temp_r5_2 >= 0) && (temp_r5_2 <= temp_r7_6)) {
                                                var_r10_2 = arg0 + temp_r8_2;
                                                var_r9_2 = temp_r5_2;
                                                var_r11_2 = var_r10_2;
loop_64:
                                                temp_r6_5 = FIELD(arg0, s16 *, 0x320);
                                                if (var_r9_2 < temp_r6_5) {
                                                    var_r9_2 += 1;
                                                    FIELD(var_r11_2, s32 *, 0x330) = (s32) FIELD(var_r10_2, s32 *, 0x340);
                                                    FIELD(var_r11_2, s32 *, 0x334) = (s32) FIELD(var_r10_2, s32 *, 0x344);
                                                    temp_r7_7 = FIELD(var_r10_2, s32 *, 0x348);
                                                    temp_r6_6 = FIELD(var_r10_2, s32 *, 0x34C);
                                                    var_r10_2 += 0x10;
                                                    FIELD(var_r11_2, s32 *, 0x338) = temp_r7_7;
                                                    FIELD(var_r11_2, s32 *, 0x33C) = temp_r6_6;
                                                    var_r11_2 += 0x10;
                                                    goto loop_64;
                                                }
                                                FIELD(arg0, s16 *, 0x320) = (s16) (temp_r6_5 - 1);
                                            }
                                            if ((s32) FIELD(arg0, s32 *, 0x2EC) < 0) {
                                                FIELD(arg0, s32 *, 0x2EC) = 0;
                                            }
                                        }
                                    } else {
                                        FIELD(temp_r4_4, s32 *, 0x334) = temp_r10;
                                        FIELD(temp_r4_4, s32 *, 0x338) = (s32) FIELD(temp_r4_4, s32 *, 0x348);
                                        temp_r7_8 = FIELD(arg0, s16 *, 0x320);
                                        if ((temp_r7_8 >= 0) && (temp_r5_2 >= 0) && (temp_r5_2 <= temp_r7_8)) {
                                            var_r10_3 = arg0 + temp_r8_2;
                                            var_r9_3 = temp_r5_2;
                                            var_r11_3 = var_r10_3;
loop_73:
                                            temp_r6_7 = FIELD(arg0, s16 *, 0x320);
                                            if (var_r9_3 < temp_r6_7) {
                                                var_r9_3 += 1;
                                                FIELD(var_r11_3, s32 *, 0x330) = (s32) FIELD(var_r10_3, s32 *, 0x340);
                                                FIELD(var_r11_3, s32 *, 0x334) = (s32) FIELD(var_r10_3, s32 *, 0x344);
                                                temp_r7_9 = FIELD(var_r10_3, s32 *, 0x348);
                                                temp_r6_8 = FIELD(var_r10_3, s32 *, 0x34C);
                                                var_r10_3 += 0x10;
                                                FIELD(var_r11_3, s32 *, 0x338) = temp_r7_9;
                                                FIELD(var_r11_3, s32 *, 0x33C) = temp_r6_8;
                                                var_r11_3 += 0x10;
                                                goto loop_73;
                                            }
                                            FIELD(arg0, s16 *, 0x320) = (s16) (temp_r6_7 - 1);
                                        }
                                    }
                                    goto loop_75;
                                }
                            }
                        }
                    }
                }
            }
        }
        var_r31 += 8;
        var_r30 += 1;
        goto loop_78;
    }
}

s16 fn_80098AF4(s16 arg0) {
    s16 var_r0;

    if ((arg0 < 0) || (arg0 >= (s16) FIELD(&lbl_804A2480, s16 *, 4))) {
        var_r0 = -4;
    } else if (gTcbTable[arg0].mUsed != 1) {
        var_r0 = -4;
    } else {
        var_r0 = 0;
    }
    if (var_r0 < 0) {
        return -4;
    }
    return gTcbTable[arg0].mState;
}

s32 fn_80098B70(s16 arg0, u16 arg1) {
    s32 spC;
    s16 var_r0;
    u8 *temp_r29;

    if ((arg0 < 0) || (arg0 >= (s16) FIELD(&lbl_804A2480, s16 *, 4))) {
        var_r0 = -4;
    } else if (gTcbTable[arg0].mUsed != 1) {
        var_r0 = -4;
    } else {
        var_r0 = 0;
    }
    if (var_r0 < 0) {
        return -4;
    }
    {
        Tcb *t_ = gTcbTable;
        t_ += arg0;
        temp_r29 = (u8 *)t_;
    }
    if (arg1 & 0xFFF8) {
        return -2;
    }
    if ((s16) FIELD(temp_r29, s16 *, 6) == 1) {
        if (arg1 & 4) {
            fn_80074940(&spC, 0, 0x14);
            fn_8009EB78(arg0, FIELD(temp_r29, s32 *, 0x2C8), -0xA, &spC, 0, 0);
        }
    } else {
        if (arg1 & 1) {
            fn_80074940(temp_r29 + 0x2C, 0, 0x9C);
            fn_8009E410(arg0, FIELD(temp_r29, s32 *, 0x1FC), -0xA);
        }
        if (arg1 & 2) {
            fn_80074940(temp_r29 + 0xE4, 0, 8);
            fn_8009DFD8(arg0, FIELD(temp_r29, s32 *, 0x200), -0xA);
        }
    }
    return 0;
}

s32 fn_80098CC4(s16 arg0, s32 arg1, s32 arg2, s32 arg3) {
    s16 temp_r0;
    s16 var_r0;
    u8 *temp_r28;

    if ((arg0 < 0) || (arg0 >= (s16) FIELD(&lbl_804A2480, s16 *, 4))) {
        var_r0 = -4;
    } else if (gTcbTable[arg0].mUsed != 1) {
        var_r0 = -4;
    } else {
        var_r0 = 0;
    }
    if (var_r0 < 0) {
        return -4;
    }
    temp_r28 = ((u8*)&gTcbTable[arg0]);
    temp_r0 = FIELD(temp_r28, s16 *, 6);
    if (temp_r0 < 4) {
        if (temp_r0 != 0) {
            goto block_16;
        }
        goto block_12;
    }
    if (temp_r0 < 0xB) {
block_12:
        if ((FIELD(temp_r28, u8 *, 0xA) & 4) && (((u8) FIELD(temp_r28, u8 *, 0xCC) == 0) || (fn_8009A470(temp_r28) == 0U))) {
            return -4;
        }
        goto block_16;
    }
block_16:
    return fn_8009A4D0(temp_r28, arg1, arg2, arg3);
}

s32 fn_80098DE0(s16 arg0, u8 *arg1, u8 arg3) {
    s16 temp_r0;
    s16 var_r0;
    s32 temp_r30;
    u8 *temp_r29;

    if ((arg0 < 0) || (arg0 >= (s16) FIELD(&lbl_804A2480, s16 *, 4))) {
        var_r0 = -4;
    } else if (gTcbTable[arg0].mUsed != 1) {
        var_r0 = -4;
    } else {
        var_r0 = 0;
    }
    if (var_r0 < 0) {
        return -4;
    }
    temp_r29 = ((u8*)&gTcbTable[arg0]);
    temp_r0 = FIELD(temp_r29, s16 *, 6);
    if (temp_r0 <= 1) {
        return -4;
    }
    if (temp_r0 < 4) {
        return -4;
    }
    if ((temp_r0 > 5) && (FIELD(temp_r29, u8 *, 0xA) & 8)) {
        return -4;
    }
    fn_8009C314(arg1, temp_r29);
    if (arg3 != 0) {
        FIELD(temp_r29, s32 *, 0x210) = (s32) (FIELD(temp_r29, s32 *, 0x20C) + FIELD(arg1, s32 *, 8));
    }
    temp_r30 = fn_80095930(temp_r29);
    fn_8009B73C(0, temp_r29);
    return temp_r30;
}

s32 fn_80098F0C(s16 arg0, s16 arg1, u32 *arg2) {
    s16 var_r0;
    u32 temp_r0;
    u32 temp_r0_2;
    u32 temp_r4;
    u32 temp_r4_2;
    u8 *temp_r3;

    if ((arg0 < 0) || (arg0 >= (s16) FIELD(&lbl_804A2480, s16 *, 4))) {
        var_r0 = -4;
    } else if (gTcbTable[arg0].mUsed != 1) {
        var_r0 = -4;
    } else {
        var_r0 = 0;
    }
    if (var_r0 < 0) {
        return -4;
    }
    temp_r3 = ((u8*)&gTcbTable[arg0]);
    switch (arg1) {                                 /* irregular */
    case 0x8:
        FIELD(temp_r3, s16 *, 0x2D4) = (s16) (*arg2 * 2);
        FIELD(temp_r3, s16 *, 0x260) = (s16) FIELD(temp_r3, s16 *, 0x2D4);
        FIELD(temp_r3, s16 *, 0x244) = 0;
        return 0;
    case 0x1001:
        temp_r4 = *arg2;
        if (temp_r4 > (u32) FIELD(&lbl_804A2480, u32 *, 8)) {
            return -2;
        }
        FIELD(temp_r3, u32 *, 0x530) = temp_r4;
        /* Duplicate return node #62. Try simplifying control flow for better match */
        return 0;
    case 0x1002:
        temp_r4_2 = *arg2;
        if (temp_r4_2 > (u32) FIELD(&lbl_804A2480, u32 *, 0xC)) {
            return -2;
        }
        FIELD(temp_r3, u32 *, 0x534) = temp_r4_2;
        /* Duplicate return node #62. Try simplifying control flow for better match */
        return 0;
    case 0x2001:
        if ((u32) *arg2 != 0) {
            FIELD(temp_r3, s32 *, 0x53C) = 1;
        } else {
            FIELD(temp_r3, s32 *, 0x53C) = 0;
        }
        /* Duplicate return node #62. Try simplifying control flow for better match */
        return 0;
    case 0x2002:
        if ((u32) *arg2 != 0) {
            FIELD(temp_r3, u8 *, 0x2E8) |= 1;
        } else {
            FIELD(temp_r3, u8 *, 0x2E8) &= 0xFFFFFFFE;
        }
        /* Duplicate return node #62. Try simplifying control flow for better match */
        return 0;
    case 0x2004:
        temp_r0 = *arg2;
        if (temp_r0 > 3U) {
            return -2;
        }
        FIELD(temp_r3, u32 *, 0x540) = temp_r0;
        /* Duplicate return node #62. Try simplifying control flow for better match */
        return 0;
    case 0x2008:
        if ((u32) *arg2 != 0) {
            FIELD(temp_r3, u8 *, 0xB) |= 4;
        } else {
            FIELD(temp_r3, u8 *, 0xB) &= 0xFFFFFFFB;
        }
        /* Duplicate return node #62. Try simplifying control flow for better match */
        return 0;
    case 0x2010:
        temp_r0_2 = *arg2;
        if (((u16) temp_r0_2 < 0x28U) || ((u16) temp_r0_2 > (u16) FIELD(temp_r3, u16 *, 0x264))) {
            return -2;
        }
        FIELD(temp_r3, u16 *, 0x264) = (u16) temp_r0_2;
        /* Duplicate return node #62. Try simplifying control flow for better match */
        return 0;
    case 0x2020:
        if ((u32) *arg2 != 0) {
            FIELD(temp_r3, u8 *, 0xB) |= 0x40;
        } else {
            FIELD(temp_r3, u8 *, 0xB) &= 0xFFFFFFBF;
        }
        /* Duplicate return node #62. Try simplifying control flow for better match */
        return 0;
    case 0x2040:
        FIELD(temp_r3, u32 *, 0x544) = (u32) *arg2;
        /* Duplicate return node #62. Try simplifying control flow for better match */
        return 0;
    case 0x2080:
        FIELD(temp_r3, u32 *, 0x548) = (u32) *arg2;
        /* Duplicate return node #62. Try simplifying control flow for better match */
        return 0;
    case 0x2100:
        FIELD(temp_r3, u32 *, 0x54C) = (u32) *arg2;
        /* Duplicate return node #62. Try simplifying control flow for better match */
        return 0;
    default:
        return -2;
    }
}

s32 fn_8009919C(s16 arg0, s16 arg1, s32 *arg2) {
    s16 var_r0;
    u8 *temp_r4;

    if ((arg0 < 0) || (arg0 >= (s16) FIELD(&lbl_804A2480, s16 *, 4))) {
        var_r0 = -4;
    } else if (gTcbTable[arg0].mUsed != 1) {
        var_r0 = -4;
    } else {
        var_r0 = 0;
    }
    if (var_r0 < 0) {
        return -4;
    }
    {
        Tcb *t_ = gTcbTable;
        t_ += arg0;
        temp_r4 = (u8 *)t_;
    }
    switch (arg1) {                                 /* irregular */
    case 0x8:
        *arg2 = (s16) FIELD(temp_r4, s16 *, 0x2D4) >> 1;
        return 0;
    case 0x1001:
        *arg2 = FIELD(temp_r4, s32 *, 0x530);
        /* Duplicate return node #53. Try simplifying control flow for better match */
        return 0;
    case 0x1002:
        *arg2 = FIELD(temp_r4, s32 *, 0x534);
        /* Duplicate return node #53. Try simplifying control flow for better match */
        return 0;
    case 0x2001:
        if ((u32) FIELD(temp_r4, u32 *, 0x53C) != 0U) {
            *arg2 = 1;
        } else {
            *arg2 = 0;
        }
        /* Duplicate return node #53. Try simplifying control flow for better match */
        return 0;
    case 0x2002:
        if (FIELD(temp_r4, u8 *, 0x2E8) & 1) {
            *arg2 = 1;
        } else {
            *arg2 = 0;
        }
        /* Duplicate return node #53. Try simplifying control flow for better match */
        return 0;
    case 0x2004:
        *arg2 = FIELD(temp_r4, s32 *, 0x540);
        /* Duplicate return node #53. Try simplifying control flow for better match */
        return 0;
    case 0x2008:
        if (FIELD(temp_r4, u8 *, 0xB) & 4) {
            *arg2 = 1;
        } else {
            *arg2 = 0;
        }
        /* Duplicate return node #53. Try simplifying control flow for better match */
        return 0;
    case 0x2010:
        *arg2 = (s32) FIELD(temp_r4, u16 *, 0x264);
        /* Duplicate return node #53. Try simplifying control flow for better match */
        return 0;
    case 0x2020:
        if (FIELD(temp_r4, u8 *, 0xB) & 0x40) {
            *arg2 = 1;
        } else {
            *arg2 = 0;
        }
        /* Duplicate return node #53. Try simplifying control flow for better match */
        return 0;
    case 0x2040:
        *arg2 = FIELD(temp_r4, s32 *, 0x544);
        /* Duplicate return node #53. Try simplifying control flow for better match */
        return 0;
    case 0x2080:
        *arg2 = FIELD(temp_r4, s32 *, 0x548);
        /* Duplicate return node #53. Try simplifying control flow for better match */
        return 0;
    case 0x2100:
        *arg2 = FIELD(temp_r4, s32 *, 0x54C);
        /* Duplicate return node #53. Try simplifying control flow for better match */
        return 0;
    default:
        return -2;
    }
}

s32 fn_800993A4(s16 arg0, s16 *arg1, s16 *arg2, s32 *arg3, s32 *arg4) {
    s16 var_r0;
    u8 *temp_r29;

    if ((arg0 < 0) || (arg0 >= (s16) FIELD(&lbl_804A2480, s16 *, 4))) {
        var_r0 = -4;
    } else if (gTcbTable[arg0].mUsed != 1) {
        var_r0 = -4;
    } else {
        var_r0 = 0;
    }
    if (var_r0 < 0) {
        return -4;
    }
    temp_r29 = ((u8*)&gTcbTable[arg0]);
    if (arg1 != NULL) {
        *arg1 = FIELD(temp_r29, s16 *, 6);
    }
    if (arg2 != NULL) {
        if ((s16) FIELD(temp_r29, s16 *, 6) == 1) {
            *arg2 = FIELD(temp_r29, s16 *, 0x2C6);
        } else {
            *arg2 = 0;
        }
    }
    if (arg3 != NULL) {
        *arg3 = fn_8009A4AC(temp_r29);
    }
    if (arg4 != NULL) {
        *arg4 = fn_8009A470(temp_r29);
    }
    return 0;
}

s32 fn_800994B4(s16 arg0, s32 arg1, s32 arg2, u16 *arg3, u16 *arg4) {
    s16 var_r0;
    u8 *temp_r31;

    if ((arg0 < 0) || (arg0 >= (s16) FIELD(&lbl_804A2480, s16 *, 4))) {
        var_r0 = -4;
    } else if (gTcbTable[arg0].mUsed != 1) {
        var_r0 = -4;
    } else {
        var_r0 = 0;
    }
    if (var_r0 < 0) {
        return -4;
    }
    {
        Tcb *t_ = gTcbTable;
        t_ += arg0;
        temp_r31 = (u8 *)t_;
    }
    fn_80074960(arg1, temp_r31 + 0x290, 0x14);
    fn_80074960(arg2, temp_r31 + 0x27C, 0x14);
    *arg3 = FIELD(temp_r31, u16 *, 0x268);
    *arg4 = FIELD(temp_r31, u16 *, 0x26A);
    return 0;
}

s32 fn_800995A0(s16 arg0) {
    s16 var_r0;
    u8 *temp_r3;

    if ((arg0 < 0) || (arg0 >= (s16) FIELD(&lbl_804A2480, s16 *, 4))) {
        var_r0 = -4;
    } else if (gTcbTable[arg0].mUsed != 1) {
        var_r0 = -4;
    } else {
        var_r0 = 0;
    }
    if (var_r0 < 0) {
        return -4;
    }
    temp_r3 = ((u8*)&gTcbTable[arg0]);
    FIELD(temp_r3, s16 *, 6) = 0;
    FIELD(temp_r3, u8 *, 0xB) |= 0x80;
    fn_80096544(temp_r3);
    return 0;
}

#pragma push
#pragma opt_propagation off
s16 fn_8009964C(s16 arg0) {
    TcpState *st;
    u8 *t;
    u8 *e;
    s16 i;

    st = (TcpState *)&lbl_804A2480;
    t = (u8 *)&st->mTable[arg0];
    switch (*(s16 *)(t + 6)) {
    case 1:
        e = (u8 *)st->mTable;
        for (i = 0; i < st->mCount; e += 0x55C, i++) {
            if (*(u16 *)(e + 4) != 0 && arg0 == *(s16 *)(e + 8)) {
                e[0xB] |= 0x80;
                fn_80096544(e);
            }
        }
    case 0:
    case 2:
    case 3:
        *(s16 *)(t + 6) = 0;
        fn_80096544(t);
        return 0;
    case 4:
        *(s16 *)(t + 6) = 6;
        break;
    case 5:
        *(s16 *)(t + 6) = 8;
        break;
    case -1:
        *(s16 *)(t + 6) = 0;
        t[0xB] |= 0x80;
        fn_80096544(t);
        return 0;
    }
    return fn_80095930(t);
}
#pragma pop

s16 fn_8009976C(s16 arg0) {
    s16 var_r0;
    u8 *temp_r4;

    if ((arg0 < 0) || (arg0 >= (s16) FIELD(&lbl_804A2480, s16 *, 4))) {
        var_r0 = -4;
    } else if (gTcbTable[arg0].mUsed != 1) {
        var_r0 = -4;
    } else {
        var_r0 = 0;
    }
    if (var_r0 < 0) {
        return -4;
    }
    temp_r4 = ((u8*)&gTcbTable[arg0]);
    temp_r4[0xB] |= 0x80;
    temp_r4[0xA] |= 0xC;
    return fn_8009964C(arg0);
}

void fn_80099818(s16 arg0, u8 *arg1, u8 *arg2) {
    u8 * temp_r31;

    {
        Tcb *t_ = gTcbTable;
        t_ += arg0;
        temp_r31 = (u8 *)t_;
    }
    fn_80074960(temp_r31 + 0x2D6, arg1, 3);
    fn_80074960(temp_r31 + 0x2DC, arg2, 0xC);
}

s32 fn_80099878(s16 arg0, u8 *arg1, s16 arg2, s16 arg3) {
    s16 var_r0;
    u8 *temp_r29;

    if ((arg0 < 0) || (arg0 >= (s16) FIELD(&lbl_804A2480, s16 *, 4))) {
        var_r0 = -4;
    } else if (gTcbTable[arg0].mUsed != 1) {
        var_r0 = -4;
    } else {
        var_r0 = 0;
    }
    if (var_r0 < 0) {
        return -4;
    }
    {
        Tcb *t = gTcbTable;
        t += arg0;
        temp_r29 = (u8 *)t;
    }
    if ((s16) FIELD(temp_r29, s16 *, 6) >= 1) {
        return -4;
    }
    if (arg3 <= 0) {
        return -2;
    }
    fn_80074960(temp_r29 + 0x27C, arg1, 0x14);
    FIELD(temp_r29, s16 *, 0x26A) = arg2;
    FIELD(temp_r29, s16 *, 6) = 1;
    FIELD(temp_r29, s16 *, 0x2C4) = arg3;
    return 0;
}

s16 fn_80099968(s16 arg0, s32 arg1, s16 arg2) {
    s16 temp_r3;
    s16 temp_r3_2;
    s16 var_r0;
    s32 temp_r4;
    u8 *temp_r31;

    if ((arg0 < 0) || (arg0 >= (s16) FIELD(&lbl_804A2480, s16 *, 4))) {
        var_r0 = -4;
    } else if (gTcbTable[arg0].mUsed != 1) {
        var_r0 = -4;
    } else {
        var_r0 = 0;
    }
    if (var_r0 < 0) {
        return -4;
    }
    temp_r31 = ((u8*)&gTcbTable[arg0]);
    if (fn_80088C18(arg1, temp_r31 + 0x290) == 0) {
        fn_8009F018((s16) ((temp_r31 - ((u8*)gTcbTable)) / 1372), FIELD(temp_r31, s32 *, 0x2D0), 3, 0xC);
        return -6;
    }
    if ((fn_80088D58(temp_r31 + 0x290) != 0) && (fn_80088B20(temp_r31 + 0x290, arg1) < 0)) {
        fn_8009F018((s16) ((temp_r31 - ((u8*)gTcbTable)) / 1372), FIELD(temp_r31, s32 *, 0x2D0), 3, 0xC);
        return -6;
    }
    if ((u16) FIELD(temp_r31, u16 *, 0x268) == 0) {
        FIELD(temp_r31, u16 *, 0x268) = fn_8009A158();
    }
    fn_80074960(temp_r31 + 0x27C, arg1, 0x14);
    FIELD(temp_r31, s16 *, 0x26A) = arg2;
    if (fn_800966A8(temp_r31) < 0) {
        return -6;
    }
    temp_r3_2 = fn_8009A3E8(temp_r31);
    if (temp_r3_2 < 0) {
        return temp_r3_2;
    }
    temp_r3 = fn_8009A358(temp_r31);
    if (temp_r3 < 0) {
        fn_8009A308(temp_r31);
        return temp_r3;
    }
    FIELD(temp_r31, s32 *, 0x23C) = (s32) fn_8009A4AC(temp_r31);
    FIELD(temp_r31, s16 *, 6) = 2;
    FIELD(temp_r31, s16 *, 0x260) = 0x96;
    FIELD(temp_r31, s32 *, 0x21C) = (s32) FIELD(&lbl_804A2480, s32 *, 0x18);
    FIELD(temp_r31, s32 *, 0x324) = (s32) FIELD(&lbl_804A2480, s32 *, 0x18);
    FIELD(temp_r31, s32 *, 0x2F4) = (s32) FIELD(&lbl_804A2480, s32 *, 0x18);
    FIELD(temp_r31, s32 *, 0x210) = (s32) FIELD(&lbl_804A2480, s32 *, 0x18);
    FIELD(temp_r31, s32 *, 0x238) = (s32) FIELD(&lbl_804A2480, s32 *, 0x18);
    FIELD(temp_r31, s32 *, 0x20C) = (s32) FIELD(&lbl_804A2480, s32 *, 0x18);
    FIELD(temp_r31, s32 *, 0x208) = (s32) FIELD(&lbl_804A2480, s32 *, 0x18);
    temp_r4 = FIELD(&lbl_804A2480, s32 *, 0x18) + 0x10000;
    FIELD(&lbl_804A2480, s32 *, 0x18) += 0xFA00;
    return fn_80095930(temp_r31);
}

s32 fn_80099BAC(s16 arg0) {
    s16 temp_r4;
    u8 *temp_r4_2;
    u8 *temp_r5;

    TcpState *st = &lbl_804A2480;
    temp_r5 = ((u8*)&st->mTable[arg0]);
    temp_r4 = FIELD(temp_r5, s16 *, 8);
    if (temp_r4 >= 0) {
        temp_r4_2 = ((u8*)&st->mTable[temp_r4]);
        if ((u16) FIELD(temp_r4_2, u16 *, 4) == 1) {
            FIELD(temp_r4_2, s16 *, 0x2C6) -= 1;
        }
    }
    FIELD(temp_r5, s16 *, 8) = -1;
    return 0;
}

s32 fn_80099C00(s16 arg0, s32 arg1, s32 arg2) {
    s16 var_r0;
    s16 var_r5;
    u8 *temp_r8;
    u8 *var_r30;

    if ((arg0 < 0) || (arg0 >= (s16) FIELD(&lbl_804A2480, s16 *, 4))) {
        var_r0 = -4;
    } else if (gTcbTable[arg0].mUsed != 1) {
        var_r0 = -4;
    } else {
        var_r0 = 0;
    }
    if (var_r0 < 0) {
        return -4;
    }
    {
        Tcb *t_ = gTcbTable;
        t_ += arg0;
        temp_r8 = (u8 *)t_;
    }
    if ((s16) FIELD(temp_r8, s16 *, 6) != 1) {
        return -4;
    }
    var_r30 = ((u8*)gTcbTable);
    var_r5 = 0;
loop_15:
    if (var_r5 >= (s16) FIELD(&lbl_804A2480, s16 *, 4)) {
        FIELD(temp_r8, s32 *, 0x2C8) = arg1;
        FIELD(temp_r8, s32 *, 0x2CC) = arg2;
        return 0;
    }
    if (((u16) FIELD(var_r30, u16 *, 4) != 0) && ((s16) FIELD(var_r30, s16 *, 8) == (s32) (u16) arg0)) {
        fn_8009EB78(var_r30 + 0x27C, FIELD(var_r30, u16 *, 0x268), FIELD(var_r30, u16 *, 0x26A));
        FIELD(var_r30, s32 *, 0x2D0) = arg2;
        return 0;
    }
    var_r30 += 0x55C;
    var_r5 += 1;
    goto loop_15;
}

s32 fn_80099D1C(s16 arg0, u8 *arg1, u16 arg2) {
    s16 var_r0;
    s16 var_r26;
    u8 *temp_r30;
    u8 *var_r25;

    if ((arg0 < 0) || (arg0 >= (s16) FIELD(&lbl_804A2480, s16 *, 4))) {
        var_r0 = -4;
    } else if (gTcbTable[arg0].mUsed != 1) {
        var_r0 = -4;
    } else {
        var_r0 = 0;
    }
    if (var_r0 < 0) {
        return -4;
    }
    {
        Tcb *t_ = gTcbTable;
        t_ += arg0;
        temp_r30 = (u8 *)t_;
    }
    if ((u16) FIELD(temp_r30, u16 *, 0x268) != 0) {
        return -3;
    }
    if (fn_80088C80(arg1) < 0) {
        return -6;
    }
    if (arg2 == 0) {
        FIELD(temp_r30, u16 *, 0x268) = fn_8009A158();
        goto block_28;
    }
    var_r25 = ((u8*)gTcbTable);
    var_r26 = 0;
loop_26:
    if (var_r26 >= (s16) FIELD(&lbl_804A2480, s16 *, 4)) {
        FIELD(temp_r30, u16 *, 0x268) = arg2;
block_28:
        fn_80074960(temp_r30 + 0x290, arg1, 0x14);
        return 0;
    }
    if (((u16) FIELD(var_r25, u16 *, 4) != 0) && (var_r25 != temp_r30) && ((u16) FIELD(var_r25, u16 *, 0x268) == arg2) && ((fn_80088D58(arg1) != 0) || (fn_80088D58(var_r25 + 0x290) != 0) || (fn_80088DC0(var_r25 + 0x290, arg1) == 0))) {
        if (((s16) FIELD(var_r25, s16 *, 6) == 0xA) && (FIELD(var_r25, u8 *, 0xB) & 0x80)) {
            fn_80096544(var_r25);
            goto block_25;
        }
        return -3;
    }
block_25:
    var_r25 += 0x55C;
    var_r26 += 1;
    goto loop_26;
}

s16 fn_80099EB8(void) {
    s16 bestIdx;
    Tcb* best;
    s16 next;
    s16 count;
    Tcb* table;
    s16 i;
    Tcb* t;

    bestIdx = 0;
    best = NULL;
    next = lbl_804A2480.mNext;
    count = lbl_804A2480.mCount;
    table = lbl_804A2480.mTable;
    for (i = 0; i < count; i++) {
        next++;
        if (count <= next) {
            next = 0;
        }
        t = &table[next];
        if (t->mUsed == 0) {
            fn_80074940(t, 0, 0x55C);
            fn_80099FE0(next);
            return next;
        }
        if (*(s16*)((u8*)t + 6) == 0xA && (*((u8*)t + 0xB) & 0x80)) {
            if (best != NULL) {
                if (*(s16*)((u8*)t + 0x262) < *(s16*)((u8*)best + 0x262)) {
                    best = t;
                    bestIdx = next;
                }
            } else {
                best = t;
                bestIdx = next;
            }
        }
    }
    if (best != NULL) {
        fn_80096544((u8*)best);
        fn_80074940(best, 0, 0x55C);
        fn_80099FE0(bestIdx);
        return bestIdx;
    }
    return -0x103;
}

void fn_80099FE0(s16 arg0) {
    s16 var_r5;
    u16 temp_r0;
    u8 *temp_r31;
    u8 *var_r4;

    temp_r31 = ((u8*)&gTcbTable[arg0]);
    FIELD(temp_r31, s8 *, 0) = 0x54;
    FIELD(temp_r31, s8 *, 1) = 0x43;
    FIELD(temp_r31, s8 *, 2) = 0x42;
    FIELD(temp_r31, s8 *, 3) = (s8) arg0;
    FIELD(temp_r31, s16 *, 4) = 1;
    FIELD(temp_r31, s16 *, 6) = 0;
    FIELD(temp_r31, s16 *, 0x264) = 0x7FFF;
    FIELD(temp_r31, s16 *, 0x266) = 0x218;
    FIELD(temp_r31, s8 *, 0xB) = 0;
    FIELD(temp_r31, s8 *, 0xA) = 0;
    FIELD(temp_r31, s16 *, 0x24C) = 0;
    FIELD(temp_r31, s16 *, 0x24E) = 0x18;
    FIELD(temp_r31, u16 *, 0x254) = 0xCU;
    temp_r0 = FIELD(temp_r31, u16 *, 0x254);
    if (temp_r0 < 2U) {
        FIELD(temp_r31, u16 *, 0x254) = 2U;
    } else if (temp_r0 > 0x80U) {
        FIELD(temp_r31, u16 *, 0x254) = 0x80U;
    }
    FIELD(temp_r31, s32 *, 0x240) = 0xFFFF;
    FIELD(temp_r31, s16 *, 8) = -1;
    fn_80095918(temp_r31);
    fn_80074940(temp_r31 + 0x2D6, 0, 3);
    fn_80074940(temp_r31 + 0x2DC, 0, 0xC);
    var_r4 = temp_r31 + 0x2F8;
    var_r5 = 0;
    FIELD(temp_r31, u8 *, 0x2E8) = (u8) FIELD(&lbl_804A2480, u8 *, 0x50);
loop_6:
    if (var_r5 < 5) {
        FIELD(var_r4, s32 *, 4) = 0;
        var_r5 += 1;
        FIELD(var_r4, s32 *, 0) = 0;
        var_r4 += 8;
        goto loop_6;
    }
    FIELD(temp_r31, s16 *, 0x320) = -1;
    FIELD(temp_r31, s32 *, 0x530) = (s32) FIELD(&lbl_804A2480, s32 *, 8);
    FIELD(temp_r31, s32 *, 0x534) = (s32) FIELD(&lbl_804A2480, s32 *, 0xC);
    FIELD(temp_r31, s32 *, 0x2D0) = 0;
    FIELD(temp_r31, s32 *, 0x53C) = (s32) FIELD(&lbl_804A2480, s16 *, 0x26);
    FIELD(temp_r31, s16 *, 0x538) = 0;
    FIELD(temp_r31, s32 *, 0x540) = (s32) FIELD(&lbl_804A2480, u8 *, 0xA2);
    FIELD(temp_r31, s32 *, 0x544) = 0;
    FIELD(temp_r31, s32 *, 0x548) = 0;
    FIELD(temp_r31, s32 *, 0x54C) = 0;
}

static inline s16 TcpPortInUse(u16 port) {
    u8 *st = (u8 *)&lbl_804A2480;
    s16 i;
    u8 *e;

    e = *(u8 **)st;
    for (i = 0; i < *(s16 *)(st + 4); i++, e += 0x55C) {
        if (*(u16 *)(e + 4) == 1 && port == *(u16 *)(e + 0x268)) {
            return 1;
        }
    }
    return 0;
}

struct TcpPorts {
    u8 pad0[0x10];
    u16 mNext;
    u16 mMin;
    u16 mMax;
};

#pragma push
#pragma optimization_level 3
u16 fn_8009A158(void) {
    u16 *port;
    u8 *st;
    s32 t;

    st = (u8 *)&lbl_804A2480;
    port = (u16 *)(st + 0x10);
    if (*port == 0) {
        fn_80073E4C(&t);
        *port = *(u16 *)(st + 0x12);
        *port |= t & 0x3FF;
    } else if (*port < *(u16 *)(st + 0x14)) {
        *port += 1;
    } else {
        *port = *(u16 *)(st + 0x12);
    }
    while (TcpPortInUse(*port)) {
        if (*port < ((struct TcpPorts *)&lbl_804A2480)->mMax) {
            *port += 1;
        } else {
            *port = ((struct TcpPorts *)&lbl_804A2480)->mMin;
        }
    }
    return *port;
}
#pragma pop

s32 fn_8009A268(s16 arg0) {
    if ((arg0 < 0) || (arg0 >= (s16) FIELD(&lbl_804A2480, s16 *, 4))) {
        return -4;
    }
    if (gTcbTable[arg0].mUsed != 1) {
        return -4;
    }
    return 0;
}

typedef struct TimerHolder { u8 unk0[0x14]; u8 mOn14; u8 unk15[3]; u8 mTimer18[0xCC - 0x18]; u8 mOnCC; u8 unkCD[3]; u8 mTimerD0[4]; } TimerHolder;

s32 fn_8009A2B8(u8 *arg0) {
    TimerHolder *h = (TimerHolder *) arg0;
    if (h->mOnCC == 0) {
        return -1;
    }
    fn_80090698(h->mTimerD0);
    h->mOnCC = 0;
    return 0;
}

s32 fn_8009A308(u8 *arg0) {
    TimerHolder *h = (TimerHolder *) arg0;
    if (h->mOn14 == 0) {
        return -1;
    }
    fn_80090698(h->mTimer18);
    h->mOn14 = 0;
    return 0;
}

s16 fn_8009A358(u8 *arg0) {
    s32 unused; /* frame filler */
    s32 spC;

    if ((u8) FIELD(arg0, u8 *, 0xCC) == 0) {
        if (fn_80090850(&spC, FIELD(arg0, s32 *, 0x534), 1) < 0) {
            return -0x102;
        }
        fn_800818DC(arg0 + 0xD0, spC);
        fn_800818FC(arg0 + 0xC8, spC);
        goto block_4;
    }
block_4:
    FIELD(arg0, s32 *, 0xD8) = 0;
    FIELD(arg0, s32 *, 0xDC) = 0;
    FIELD(arg0, s32 *, 0xE0) = 0;
    FIELD(arg0, s32 *, 0xF4) = 0;
    FIELD(arg0, s16 *, 0xF8) = -1;
    FIELD(arg0, s16 *, 0xFA) = -1;
    return 0;
}

s16 fn_8009A3E8(u8 *arg0) {
    s32 unused; /* frame filler */
    s32 spC;

    if ((u8) FIELD(arg0, u8 *, 0x14) == 0) {
        if (fn_80090850(&spC, FIELD(arg0, s32 *, 0x530), 1) < 0) {
            return -0x102;
        }
        fn_800818DC(arg0 + 0x18, spC);
        fn_800818FC(arg0 + 0x10, spC);
        goto block_4;
    }
block_4:
    FIELD(arg0, s32 *, 0x20) = 0;
    FIELD(arg0, s32 *, 0x24) = 0;
    FIELD(arg0, s32 *, 0x28) = 0;
    return 0;
}

s32 fn_8009A468(u8 *arg0) {
    return FIELD(arg0, s32 *, 0x534);
}

s32 fn_8009A470(u8 *arg0) {
    return FIELD(arg0, s32 *, 0xD8);
}

s32 fn_8009A478(u8 *arg0) {
    if (((u8) FIELD(arg0, u8 *, 0x204) >> 7U) & 1) {
        return FIELD(arg0, s32 *, 0x34);
    }
    return FIELD(arg0, s32 *, 0x20) + FIELD(arg0, s32 *, 0x34);
}

s32 fn_8009A49C(u8 *arg0) {
    return FIELD(arg0, s32 *, 0x534) - FIELD(arg0, s32 *, 0xD8);
}

s32 fn_8009A4AC(u8 *arg0) {
    if (((u8) FIELD(arg0, u8 *, 0x204) >> 7U) & 1) {
        return FIELD(arg0, s32 *, 0x530);
    }
    return FIELD(arg0, s32 *, 0x530) - FIELD(arg0, s32 *, 0x20);
}
