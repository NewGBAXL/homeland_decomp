/* AVE-TCP: the network interfaces: a table of 0x34-byte entries, each
 * with its flags, its MTU and its driver's operations; adding one, and
 * the checked calls into its operations. */
#include "avetcp/avetcp.h"

typedef s32 (*IfOp)();

/* A driver's operations (0x2C bytes, copied in when an interface is added). */
typedef struct IfOps {
    /* 0x00 */ IfOp mOp8;
    /* 0x04 */ IfOp mOpC;
    /* 0x08 */ IfOp mOp10;
    /* 0x0C */ IfOp mMtu;
    /* 0x10 */ IfOp mOp18;
    /* 0x14 */ IfOp mOp1C;
    /* 0x18 */ IfOp mOp20;
    /* 0x1C */ IfOp mOp24;
    /* 0x20 */ IfOp mOutput;
    /* 0x24 */ IfOp mOp2C;
    /* 0x28 */ IfOp mOp30;
} IfOps;

typedef struct IfEntry {
    /* 0x00 */ s16 mUsed;
    /* 0x02 */ s16 mFlags;
    /* 0x04 */ s16 mMtu; /* 0: the driver's */
    /* 0x06 */ u8 unk6[2];
    /* 0x08 */ IfOps mOps;
} IfEntry;

typedef struct IfTable {
    /* 0x0 */ s16 mCount;
    /* 0x4 */ IfEntry* mEntries;
} IfTable;

extern IfTable lbl_804D8BF0; /* the interfaces */
extern void* lbl_804A2378[]; /* their lock */

void AT_WaitSemaphore(void* lock);
void AT_SignalSemaphore(void* lock);
void AT_memset(void* dst, s32 c, u32 size); /* fills bytes */
void AT_TASK_SendMessage(void* pkt);
void AT_DL_Unassign(IfTable* t);
void AT_DL_Assign(IfTable* t);

typedef struct PktList {
    /* 0x0 */ u8 unk0[4];
    /* 0x4 */ s32 mCount;
    /* 0x8 */ s32 mTotal;
} PktList;

s16 AT_DL_Add(IfOps* ops, s16 flags);

#define IF_CHECK(n)                                \
    if ((n) < 0 || (n) > lbl_804D8BF0.mCount) {    \
        return -0x10F;                             \
    }

/* Hands a received packet of type to the interface (IP, ARP and IPv6 go to
 * the IP input). */
void dl_receiver(void* pkt, s32 a, s16 n, s32 b, u16 type) {
    if (n < 0 || !(n < lbl_804D8BF0.mCount)) {
        return;
    }
    switch (type) {
    default:
        lbl_804D8BF0.mEntries[n].mOps.mOutput(b, pkt);
        break;
    case 0x800:
    case 0x806:
    case 0x86DD:
        AT_TASK_SendMessage(pkt);
        break;
    }
}



/* A piece list's total length (its stored total if it matches). */
s16 getrevbufflen(u8* list) {
    s16* len;
    s16 i;
    s16 total;

    total = 0;
    i = *(s32*)(list + 4);
    len = (s16*)(list + i * 0xC);

    while (i > 0) {
        total += *len;
        len -= 6;
        i--;
    }
    return (total == (s16)*(s32*)(list + 8)) ? *(s32*)(list + 8) : total;
}


void AT_VP_SetVptrLocal(BufCursor* c, u32 addr);


/* Copies a piece list into a flat buffer; returns the length. */
s16 copyrevbufftoflat(u32 dst, u8* list) {
    s32 unused0; /* frame filler */
    BufCursor c;
    s16 total = 0;
    s16 i = *(s32*)(list + 4);
    s16* len = (s16*)(list + i * 0xC);

    while (i > 0) {
        AT_VP_SetVptrLocal(&c, dst);
        AT_VP_Vmemcpy(&c, (BufCursor*)(list + (i - 1) * 0xC + 0x10), *len);
        dst += *len;
        total += *len;
        len -= 6;
        i--;
    }
    return (total == (s16)*(s32*)(list + 8)) ? *(s32*)(list + 8) : total;
}



/* Removes an interface. */
s32 dl_del(s16 n) {
    s32 result;

    AT_WaitSemaphore(lbl_804A2378[0]);
    if (n < 0 || n > lbl_804D8BF0.mCount) {
        result = -0x10F;
    } else {
        AT_memset(&lbl_804D8BF0.mEntries[n], 0, sizeof(IfEntry));
        result = 0;
    }
    AT_SignalSemaphore(lbl_804A2378[0]);
    return result;
}



/* Adds an interface with the driver's operations. */
s16 dl_add(IfOps* ops, s16 flags) {
    s16 result;

    AT_WaitSemaphore(lbl_804A2378[0]);
    result = AT_DL_Add(ops, flags);
    AT_SignalSemaphore(lbl_804A2378[0]);
    return result;
}



s32 AT_DL_Term(void) {
    AT_DL_Unassign(&lbl_804D8BF0);
    lbl_804D8BF0.mCount = 0;
    return 0;
}



s32 AT_DL_Init(void) {
    s16 i;
    IfEntry* e;

    AT_DL_Assign(&lbl_804D8BF0);
    e = lbl_804D8BF0.mEntries;
    for (i = 0; i < lbl_804D8BF0.mCount; i++, e++) {
        AT_memset(e, 0, sizeof(IfEntry));
    }
    return 0;
}


#define IF_CALL(n, op, args)                       \
    IfEntry* e;                                    \
    IF_CHECK(n);                                   \
    e = &lbl_804D8BF0.mEntries[n];                 \
    if (e->mUsed == 0) {                           \
        return -2;                                 \
    }                                              \
    if (e->mOps.op == 0) {                         \
        return -2;                                 \
    }                                              \
    return e->mOps.op args;


s32 AT_DL_RawSend(s16 n, s32 a, s32 b, s32 c, s32 d) {
    IF_CALL(n, mOp30, (a, b, c, d));
}



s32 AT_DL_Send(s16 n, s32 a, s32 b, s32 c) {
    IF_CALL(n, mOp2C, (a, b, c));
}



s32 AT_DL_FreeBuff(s16 n, s32 a, s32 b) {
    IF_CALL(n, mOutput, (a, b));
}



s32 AT_DL_Ctl_MultiCast(s16 n, s32 a, s32 b, s32 c) {
    IfEntry* e;

    IF_CHECK(n);
    e = &lbl_804D8BF0.mEntries[n];
    if (e->mUsed == 0) {
        return -2;
    }
    if (!(e->mFlags & 4)) {
        return 0;
    }
    if (e->mOps.mOp24 == 0) {
        return -2;
    }
    return e->mOps.mOp24(a, b, c);
}



s32 AT_DL_Ctl_UniCast(s16 n, s32 a, s32 b, s32 c) {
    IfEntry* e;

    IF_CHECK(n);
    e = &lbl_804D8BF0.mEntries[n];
    if (e->mUsed == 0) {
        return -2;
    }
    if (!(e->mFlags & 4)) {
        return 0;
    }
    if (e->mOps.mOp20 == 0) {
        return -2;
    }
    return e->mOps.mOp20(a, b, c);
}



s32 AT_DL_Get_MacAddress(s16 n, s32 a, s32 b) {
    IF_CALL(n, mOp1C, (a, b));
}



s32 AT_DL_Get_MacAddressLen(s16 n, s32 a) {
    IF_CALL(n, mOp18, (a));
}



/* Sets an interface's MTU (0: the driver's). */
s32 AT_DL_Set_MTU(s16 n, s16 mtu) {
    IfEntry* e;

    IF_CHECK(n);
    e = &lbl_804D8BF0.mEntries[n];
    if (e->mUsed == 0) {
        return -2;
    }
    e->mMtu = mtu;
    return 0;
}



/* An interface's MTU for a kind (-1: the set one), capped by the set one. */
s16 AT_DL_Get_MTU(s16 n, s16 kind) {
    IfEntry* e;
    s16 mtu;

    IF_CHECK(n);
    e = &lbl_804D8BF0.mEntries[n];
    if (e->mUsed == 0) {
        return -2;
    }
    if (e->mOps.mMtu == 0) {
        return -2;
    }
    if (kind == -1) {
        return e->mMtu;
    }
    mtu = ((s16 (*)(s16))e->mOps.mMtu)(kind);
    if (e->mMtu != 0) {
        mtu = (mtu < e->mMtu) ? mtu : e->mMtu;
    }
    return mtu;
}



s32 AT_DL_Close(s16 n, s32 a) {
    IF_CALL(n, mOp10, (a));
}



s32 AT_DL_Open(s16 n, s32 a, s32 b, s32 c) {
    IfEntry* e;
    IF_CHECK(n);
    e = &lbl_804D8BF0.mEntries[n];
    if (e->mUsed == 0) {
        return -2;
    }
    if (e->mOps.mOpC == 0) {
        return -2;
    }
    return ((s32 (*)(s16, s32, s32, s32))e->mOps.mOpC)(n, a, b, c);
}



s32 AT_DL_GetEUI64(s16 n, s32 a) {
    IfEntry* e;
    IF_CHECK(n);
    e = &lbl_804D8BF0.mEntries[n];
    if (e->mUsed == 0) {
        return -2;
    }
    if (e->mOps.mOp8 == 0) {
        return -2;
    }
    return ((s32 (*)(s16, s32))e->mOps.mOp8)(n, a);
}


#define IF_FLAG(n, bit)                                    \
    if ((n) < 0 || (n) > lbl_804D8BF0.mCount) {            \
        return 0;                                          \
    }                                                      \
    if (lbl_804D8BF0.mEntries[n].mUsed == 0) {             \
        return 0;                                          \
    }                                                      \
    if (lbl_804D8BF0.mEntries[n].mFlags & (bit)) {         \
        return 1;                                          \
    }                                                      \
    return 0;


s32 AT_DL_NeedRD(s16 n) {
    IF_FLAG(n, 0x40);
}



s32 AT_DL_NeedND(s16 n) {
    IF_FLAG(n, 0x20);
}



s32 AT_DL_NeedDAD(s16 n) {
    IF_FLAG(n, 0x10);
}



s32 AT_DL_IsLoopback(s16 n) {
    IF_FLAG(n, 1);
}



/* Takes a free entry for the driver (entry 0 is the loopback, flags 1). */
s16 AT_DL_Add(IfOps* ops, s16 flags) {
    IfEntry* e;
    s16 i;

    if (ops == 0 || ops->mOpC == 0) {
        return -2;
    }
    switch (flags) {
    case 1:
        e = lbl_804D8BF0.mEntries;
        if (e->mUsed == 0) {
            AT_memcpy(&e->mOps, ops, sizeof(IfOps));
            e->mMtu = 0;
            e->mFlags = flags;
            e->mUsed = 1;
            return 0;
        }
        return -2;
    default:
        e = lbl_804D8BF0.mEntries + 1;
        for (i = 1; i < lbl_804D8BF0.mCount; i++, e++) {
            if (e->mUsed == 0) {
                AT_memcpy(&e->mOps, ops, sizeof(IfOps));
                e->mMtu = 0;
                e->mFlags = flags;
                e->mUsed = 1;
                return i;
            }
        }
        return -0x10F;
    }
}
