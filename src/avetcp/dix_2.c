/* AVE-TCP: dix (m2c draft; see docs/avetcp.md).
 * NONMATCHING: m2c draft. */
#include "avetcp/avetcp.h"
#include "dix.h"

/* still largely m2c output: fields are reached by offset */
#define FIELD(expr, type_ptr, offset) (((type_ptr)(expr))[(offset) / sizeof(*(type_ptr)0)])
#define FIELD_B(expr, type_ptr, offset) (*(type_ptr)((s8*)(expr) + (offset)))

/* The DIX (Ethernet II) layer's state and its protocol entries. */
typedef struct DixEntry {
    /* 0x0 */ s16 mUsed;
    /* 0x2 */ s16 mIf;
    /* 0x4 */ s16 m4;
    /* 0x6 */ u8 unk6[0xA];
} DixEntry;

typedef struct DixState {
    /* 0x0 */ s16 mCount;
    /* 0x2 */ s16 m2;
    /* 0x4 */ s16 m4;
    /* 0x6 */ s16 m6;
    /* 0x8 */ u8* m8;
    /* 0xC */ DixEntry* mEntries;
} DixState;

s32 OSDisableInterrupts();
s32 OSRestoreInterrupts();
s32 AT_DIX_Unassign();
s32 AT_DIX_Assign();
s32 AT_GC_SetCfgFlag();
s16 AT_GC_CheckCfgFlag();
s32 AT_memset();
s32 AT_ARP_ProbeCancel(s16 arg0);
s32 arp_del_addr(s16 h, s32 addr);
s32 arp_add_addr(s16 h, s32 addr);
s32 arp_close();
s16 arp_resolve();
s16 arp_open(s16 arg0, s16 arg1, s16 arg2, u16 arg3, s16 arg4, u8 *arg5, s32 arg6, s32 arg7);
s32 dl_receiver();
s16 getrevbufflen();
s32 copyrevbufftoflat();
s32 dl_del();
s16 dl_add();
s32 AT_GC_FreeBuffer();
s8 * AT_GC_AllocBuffer();

s32 AT_DIX_Term(void);
s16 AT_DIX_Init(void);
u8 *AT_DixReceive(s16 arg0, s16 arg1, s16 arg2, s32 arg3);
s32 AT_DIX_RawSend(s16 arg0, s16 arg1, u8 *arg2, s32 arg3);
s16 AT_DIX_Send(s16 arg0, u8 *arg1, u8 *arg2);
s32 AT_DIX_Free(s16 arg0, s32 arg1);
s32 AT_DIX_CtlMulti(s16 arg0, s16 arg1, u8 *arg2);
s32 AT_DIX_CtlUni(s16 arg0, s16 arg1, s32 arg2);
s32 AT_DIX_MacAddress(s16 arg0, s32 arg1);
s32 AT_DIX_MacAddressLen(s16 arg0);
s32 AT_DIX_GetMTU();
s32 AT_DIX_Close(s16 arg0);
s16 AT_DIX_Open(s16 arg0, u16 arg1, s32 arg2, s32 arg3);
s32 AT_DIX_GetEUI64(s16 arg0, u8 *arg1);

s32 AT_DIX_Term(void) {
    DixState* st;
    s16 n;
    s16 i;
    DixEntry* e;

    st = (DixState*)AT_DixParam;
    i = 0;
    n = st->mCount;
    e = st->mEntries;
    for (; i < n; i++, e++) {
        if (e->mUsed != 0) {
            dl_del(e->mIf);
            e->mUsed = 0;
            e->mIf = 0;
            e->m4 = 0;
        }
    }
    st->m2 = 0;
    st->m4 = 0;
    st->m6 = 0;
    AT_DIX_Unassign(st);
    return 0;
}


/* A driver's entry in the DIX driver table (0x1C bytes; only the init used here). */
typedef struct DixDriver {
    /* 0x00 */ s16 (*mInit)(s16 index);
    /* 0x04 */ s16 (*mOpen)(s16 key, u16 type);  /* a protocol is opened */
    /* 0x08 */ s32 (*mClose)(s16 key, u16 type); /* a protocol is closed */
    /* 0x0C */ s32 (*mJoin)(s16 key, u8 *mac);  /* joins a multicast group */
    /* 0x10 */ s32 (*mLeave)(s16 key, u8 *mac); /* leaves it */
    /* 0x14 */ s16 (*mGetMac)(s16 ifno, u8 *mac);  /* reads the MAC address */
    /* 0x18 */ s32 (*mSend)(s16 dev, u8 *frame, s16 len); /* sends a frame */
} DixDriver;

/* The DIX entry points registered for each driver. */
typedef struct DixOps {
    void *mFuncs[11];
} DixOps;


s16 AT_DIX_Init(void) {
    DixEntry **pent;
    u8 *st;
    DixOps ops;
    s16 first;
    s16 count;
    s16 i;
    DixEntry *ent;
    s16 r;

    st = AT_DixParam;
    if (AT_GC_CheckCfgFlag(2) != 0) {
        return -9;
    }
    AT_DIX_Assign(AT_DixParam);
    pent = &((DixState *)st)->mEntries;
    AT_memset(((DixState *)st)->mEntries, 0, ((DixState *)st)->m2 * 0x10);
    AT_memset(*(u8 **)(st + 0x10), 0, ((DixState *)st)->m4 * 0x10);
    AT_memset(*(u8 **)(st + 0x14), 0, ((DixState *)st)->m6 * 0x5F8);
    ops.mFuncs[0] = (void *)AT_DIX_GetEUI64;
    ops.mFuncs[1] = (void *)AT_DIX_Open;
    ops.mFuncs[2] = (void *)AT_DIX_Close;
    ops.mFuncs[3] = (void *)AT_DIX_GetMTU;
    ops.mFuncs[4] = (void *)AT_DIX_MacAddressLen;
    ops.mFuncs[5] = (void *)AT_DIX_MacAddress;
    ops.mFuncs[6] = (void *)AT_DIX_CtlUni;
    ops.mFuncs[7] = (void *)AT_DIX_CtlMulti;
    ops.mFuncs[8] = (void *)AT_DIX_Free;
    ops.mFuncs[9] = (void *)AT_DIX_Send;
    ops.mFuncs[10] = (void *)AT_DIX_RawSend;
    first = -1;
    i = 0;
    count = ((DixState *)st)->mCount;
    st = ((DixState *)st)->m8;
    ent = *pent;
    while (i < count) {
        if (((DixDriver *)st)->mInit != 0) {
            r = ((DixDriver *)st)->mInit(i);
            if (r < 0) {
                AT_GC_SetCfgFlag(2, 0);
                return r;
            }
        } else {
            AT_GC_SetCfgFlag(2, 0);
            return -0x111;
        }
        r = dl_add(&ops, 0x7C);
        if (r < 0) {
            AT_GC_SetCfgFlag(2, 0);
            return r;
        }
        if (first < 0) {
            first = r;
        }
        ent->mUsed = 1;
        st += sizeof(DixDriver);
        ent->mIf = r;
        ent->m4 = i;
        i++;
        ent++;
    }
    return first;
}


// The receive path's protocol table entries and receive slots.
typedef struct DixProto {
    /* 0x0 */ s16 mUsed;
    /* 0x2 */ s16 mIf;
    /* 0x4 */ s16 mKey;
    /* 0x6 */ u16 mType;
    /* 0x8 */ u8 unk8[4];
    /* 0xC */ struct DixSlot *mSlot;
} DixProto;

typedef struct DixSlot {
    /* 0x0 */ s16 mUsed;
    /* 0x2 */ s16 mKey;
    /* 0x4 */ s16 mProto;
    /* 0x6 */ s16 mIf;
    /* 0x8 */ s16 mLen;
    /* 0xA */ u8 mData[0x5EE];
} DixSlot;

typedef struct DixRecvState {
    /* 0x00 */ u8 unk0[4];
    /* 0x04 */ s16 mProtoCount;
    /* 0x06 */ s16 mSlotCount;
    /* 0x08 */ u8 unk8[8];
    /* 0x10 */ DixProto *mProtos;
    /* 0x14 */ DixSlot *mSlots;
} DixRecvState;

typedef struct DixHdr {
    u8 mDst[6];
    u8 mSrc[6];
    u16 mType;
} DixHdr;

static inline DixProto *DixFindProto(DixRecvState *st, s16 key, u16 type) {
    DixProto *e = st->mProtos;
    s16 n;
    for (n = st->mProtoCount; n > 0; n--, e++) {
        if (e->mUsed != 0 && e->mKey == key && e->mType == type) {
            return e;
        }
    }
    return 0;
}

/* DixFindProto over an explicit table. */
static inline DixProto *DixFindIn(DixProto *e, s16 key, u16 type, s16 n) {
    for (; n > 0; n--, e++) {
        if (e->mUsed != 0 && e->mKey == key && e->mType == type) {
            return e;
        }
    }
    return 0;
}

/* Take a free receive slot for a frame of len bytes. */
static inline DixSlot *DixAllocSlot(DixRecvState *st, s16 key, s16 proto, s16 ifno, s16 len) {
    DixSlot *s;
    s16 n;
    for (n = st->mSlotCount, s = st->mSlots; n > 0; n--, s++) {
        if (s->mUsed == 0) {
            s->mUsed = 1;
            s->mKey = key;
            s->mProto = proto;
            s->mIf = ifno;
            s->mLen = len;
            return s;
        }
    }
    return 0;
}


u8 *AT_DixReceive(s16 arg0, s16 arg1, s16 arg2, s32 arg3) {
    DixHdr h;
    DixRecvState *st = (DixRecvState *)AT_DixParam;
    DixProto *e;
    DixSlot *s;
    DixProto *protos;
    s16 idx;

    AT_memcpy(h.mDst, (u8 *)arg3, 6);
    AT_memcpy(h.mSrc, (u8 *)arg3 + 6, 6);
    AT_memcpy(&h.mType, (u8 *)arg3 + 12, 2);
    if (arg1 == 0) {
        if (arg2 > 0x5EA) {
            return 0;
        }
        protos = st->mProtos;
        e = DixFindProto(st, arg0, h.mType);
        if (e == 0) {
            return 0;
        }
        idx = e - protos;
        e->mSlot = 0;
        s = DixAllocSlot(st, arg0, idx, e->mIf, arg2);
        if (s == 0) {
            return 0;
        }
        e->mSlot = s;
        return s->mData;
    } else if (arg1 == 1) {
        protos = st->mProtos;
        if ((e = DixFindIn(protos, arg0, h.mType, st->mProtoCount)) == 0) {
            return 0;
        }
        s = e->mSlot;
        idx = e - protos;
        if (s == 0) {
            return 0;
        }
        if (s->mKey != arg0 || s->mProto != idx || s->mIf != e->mIf || s->mLen != arg2) {
            OSDisableInterrupts();
            s->mUsed = 0;
            s->mKey = 0;
            s->mProto = 0;
            s->mIf = 0;
            s->mLen = 0;
            OSRestoreInterrupts();
            return 0;
        }
        dl_receiver(s->mData + 0xE, s->mLen - 0xE);
        return 0;
    }
    return 0;
}



/* The device entry with id, or 0. */
static inline u8 *DixFindDev(u8 *st, s16 id) {
    u8 *dev;
    s16 n;

    for (dev = *(u8 **)(st + 0xC), n = *(s16 *)(st + 2); n > 0; n--, dev += 0x10) {
        if (*(s16 *)dev != 0 && *(s16 *)(dev + 2) == id) {
            return dev;
        }
    }
    return 0;
}

/* Sends a packet on a DIX (Ethernet II) protocol entry: builds the header
   for a unicast (0), broadcast (1) or multicast (2) destination.
   NONMATCHING (99%): the original loads the driver's send hook as
   lwz 24(entry); this folds the 0x18 into an indexed lwzx. A DixDriver
   local, array indexing and pointer addition all give the lwzx. */
s32 AT_DIX_RawSend(s16 arg0, s16 arg1, u8 *arg2, s32 arg3) {
    u8 *dev;
    u8 *ent;
    u8 *st;
    s16 id;
    s16 len;
    s32 total;
    s32 (*send)(s16, u8 *, s16);
    u8 hdr[0xE];

    st = AT_DixParam;
    if (arg0 < 0 || arg0 >= *(s16 *)(st + 4)) {
        return -0x111;
    }
    ent = *(u8 **)(st + 0x10);
    ent += arg0 * 0x10;
    if (*(s16 *)ent == 0) {
        return -2;
    }
    id = *(s16 *)(ent + 2);
    dev = DixFindDev(st, id);
    if (dev == 0) {
        return -2;
    }
    switch (arg1) {
    case 0:
        AT_memcpy(hdr, arg2, 6);
        break;
    case 1:
        AT_memset(hdr, 0xFF, 6);
        break;
    case 2:
        if (*(u16 *)(ent + 6) == 0x800) {
            hdr[0] = 1;
            hdr[1] = 0;
            hdr[2] = 5;
            hdr[3] = arg2[1] & 0x7F;
            hdr[4] = arg2[2];
            hdr[5] = arg2[3];
        } else if (*(u16 *)(ent + 6) == 0x86DD) {
            hdr[0] = 0x33;
            hdr[1] = 0x33;
            hdr[2] = arg2[0xC];
            hdr[3] = arg2[0xD];
            hdr[4] = arg2[0xE];
            hdr[5] = arg2[0xF];
        } else {
            return -2;
        }
        break;
    default:
        return -2;
    }
    len = getrevbufflen(arg3);
    if (len > 0x5DC) {
        return -2;
    }
    if (len + 0xE < 0x3C) {
        len = 0x2E;
    }
    total = len + 0xE;
    *(u8 **)(dev + 0xC) = (u8 *)AT_GC_AllocBuffer(total);
    if (*(u8 **)(dev + 0xC) == 0) {
        return 0;
    }
    AT_memcpy(hdr + 6, dev + 6, 6);
    *(u16 *)(hdr + 0xC) = *(u16 *)(ent + 6);
    AT_memcpy(*(u8 **)(dev + 0xC), hdr, 0xE);
    copyrevbufftoflat(*(u8 **)(dev + 0xC) + 0xE, arg3);
    if ((send = ((DixDriver *)(*(u8 **)(st + 8) + *(s16 *)(ent + 4) * 0x1C))->mSend) != 0) {
        send(*(s16 *)(dev + 4), *(u8 **)(dev + 0xC), total);
    } else {
        AT_GC_FreeBuffer(*(u8 **)(dev + 0xC));
        return -0x111;
    }
    return 0;
}



s16 AT_DIX_Send(s16 arg0, u8 *arg1, u8 *arg2) {
    u8 *temp_r6;
    s16 h;

    if ((arg0 < 0) || (arg0 >= (s16) FIELD(AT_DixParam, s16 *, 4))) {
        return -0x111;
    }
    temp_r6 = FIELD(AT_DixParam, u8 **, 0x10);
    temp_r6 += arg0 * 0x10;
    if ((s16) FIELD(temp_r6, s16 *, 0) == 0) {
        return -2;
    }
    switch (FIELD(temp_r6, u16 *, 6)) {
    case 0x800:
        if ((h = FIELD(temp_r6, s16 *, 8)) >= 0) {
            return arp_resolve(h, arg1, arg2);
        }
        return -2;
    default:
        return -2;
    }
}



s32 AT_DIX_Free(s16 arg0, s32 arg1) {
    DixRecvState *st;
    DixSlot *s;
    u8 *data;
    s16 count;
    s16 i;
    s32 level;

    st = (DixRecvState *)AT_DixParam;
    if (arg0 < 0 || arg0 >= st->mProtoCount) {
        return -0x111;
    }
    s = st->mSlots;
    data = (u8 *)(arg1 - 0xE);
    count = st->mSlotCount;
    for (i = 0; i < count; i++, s++) {
        if (s->mData == data) {
            level = OSDisableInterrupts();
            s->mUsed = 0;
            s->mKey = 0;
            s->mProto = 0;
            s->mIf = 0;
            s->mLen = 0;
            OSRestoreInterrupts(level);
            return 0;
        }
    }
    return -2;
}



s32 AT_DIX_CtlMulti(s16 arg0, s16 arg1, u8 *arg2) {
    u8 mac[6];
    DixRecvState *st;
    DixProto *p;
    u16 type;
    DixDriver *d;

    st = (DixRecvState *)AT_DixParam;
    if (arg0 < 0 || arg0 >= st->mProtoCount) {
        return -0x111;
    }
    p = st->mProtos;
    p += arg0;
    if (p->mUsed == 0) {
        return -2;
    }
    type = p->mType;
    if (type == 0x800 || type == 0x86DD) {
        d = *(DixDriver **)((u8 *)st + 8);
        d += p->mKey;
        if (d->mJoin == 0) {
            return -0x111;
        }
        if (type == 0x800) {
            mac[0] = 1;
            mac[1] = 0;
            mac[2] = 5;
            mac[3] = arg2[1] & 0x7F;
            mac[4] = arg2[2];
            mac[5] = arg2[3];
        } else {
            mac[0] = 0x33;
            mac[1] = 0x33;
            mac[2] = arg2[0xC];
            mac[3] = arg2[0xD];
            mac[4] = arg2[0xE];
            mac[5] = arg2[0xF];
        }
        if (arg1 == 1) {
            return d->mJoin(p->mKey, mac);
        }
        if (arg1 == 2) {
            return d->mLeave(p->mKey, mac);
        }
        return -2;
    } else {
        return -2;
    }
}



/* Adds (arg1 1) or removes (2) address arg2 on IPv4 protocol entry
 * arg0's ARP side; IPv6 needs nothing. */
s32 AT_DIX_CtlUni(s16 arg0, s16 arg1, s32 arg2) {
    u8 *p;
    s16 h;

    if (arg0 < 0 || arg0 >= FIELD(AT_DixParam, s16 *, 4)) {
        return -0x111;
    }
    p = FIELD(AT_DixParam, u8 **, 0x10);
    p += arg0 * 0x10;
    if (*(s16 *)p == 0) {
        return -2;
    }
    switch (*(u16 *)(p + 6)) {
    case 0x800:
        h = *(s16 *)(p + 8);
        if (h < 0) {
            return -2;
        }
        if (arg1 == 1) {
            return arp_add_addr(h, arg2);
        } else if (arg1 == 2) {
            return arp_del_addr(h, arg2);
        }
        return -2;
    default:
        return -2;
    case 0x86DD:
        return 0;
    }
}


/* The DIX state block (AT_DixParam) seen whole. */
typedef struct DixAll {
    /* 0x00 */ s16 mDriverCount;
    /* 0x02 */ s16 mEntryCount;
    /* 0x04 */ s16 mProtoCount;
    /* 0x06 */ s16 mSlotCount;
    /* 0x08 */ DixDriver *mDrivers;
    /* 0x0C */ DixEntry *mEntries;
    /* 0x10 */ DixProto *mProtos;
    /* 0x14 */ DixSlot *mSlots;
} DixAll;

/* The interface entry bound to interface ifno (0: none). */
static inline DixEntry *DixFindEntry(DixAll *st, s16 ifno) {
    DixEntry *e;
    s16 n;

    e = st->mEntries;
    for (n = st->mEntryCount; n > 0; n--, e++) {
        if (e->mUsed != 0 && e->mIf == ifno) {
            return e;
        }
    }
    return 0;
}


s32 AT_DIX_MacAddress(s16 arg0, s32 arg1) {
    DixAll *st;
    DixProto *p;
    DixEntry *e;

    st = (DixAll *)AT_DixParam;
    if (arg0 < 0 || arg0 >= st->mProtoCount) {
        return -0x111;
    }
    p = &st->mProtos[arg0];
    if (p->mUsed == 0) {
        return -2;
    }
    e = DixFindEntry(st, p->mIf);
    if (e == 0) {
        return -2;
    }
    if (st->mDrivers[p->mKey].mGetMac != 0) {
        AT_memcpy((u8 *)arg1, (u8 *)e + 6, 6);
    } else {
        return -0x111;
    }
    return 0;
}



s32 AT_DIX_MacAddressLen(s16 arg0) {
    DixAll *st;
    DixProto *p;

    st = (DixAll *)AT_DixParam;
    if (arg0 < 0 || arg0 >= st->mProtoCount) {
        return -0x111;
    }
    p = &st->mProtos[arg0];
    if (p->mUsed == 0) {
        return -2;
    }
    if (DixFindEntry(st, p->mIf) == 0) {
        return -2;
    }
    return 6;
}



s32 AT_DIX_GetMTU(arg0)
s16 arg0;
{
    u8 *e;

    if ((arg0 < 0) || (arg0 >= (s16) FIELD(AT_DixParam, s16 *, 4))) {
        return -0x111;
    }
    e = FIELD(AT_DixParam, u8 **, 0x10);
    e += arg0 * 0x10;
    if (*(s16 *)e == 0) {
        return -2;
    }
    return 0x5DC;
}



s32 AT_DIX_Close(s16 arg0) {
    DixRecvState *st;
    DixProto *p;
    DixDriver *d;

    st = (DixRecvState *)AT_DixParam;
    if (arg0 < 0 || arg0 >= st->mProtoCount) {
        return -0x111;
    }
    p = st->mProtos;
    p += arg0;
    if (p->mUsed == 0) {
        return -2;
    }
    if (*(s16 *)p->unk8 >= 0) {
        arp_close(*(s16 *)p->unk8);
    }
    d = (DixDriver *)(*(u8 **)((u8 *)st + 8) + p->mKey * 0x1C);
    if (d->mClose != 0) {
        d->mClose(p->mKey, p->mType);
    }
    p->mUsed = 0;
    p->mIf = 0;
    p->mKey = 0;
    p->mType = 0;
    *(s16 *)p->unk8 = 0;
    p->mSlot = 0;
    return 0;
}


/* A protocol entry for interface ifno and key with this type (0: none). */
static inline DixProto *DixFindIfProto(DixAll *st, s16 key, u16 type) {
    DixProto *e;
    s16 n;

    e = st->mProtos;
    for (n = st->mProtoCount; n > 0; n--, e++) {
        if (e->mUsed != 0 && e->mKey == key && e->mType == type) {
            return e;
        }
    }
    return 0;
}

/* A free protocol entry (0: none). */
static inline DixProto *DixAllocProto(DixAll *st) {
    DixProto *e;
    s16 n;

    e = st->mProtos;
    for (n = st->mProtoCount; n > 0; n--, e++) {
        if (e->mUsed == 0) {
            return e;
        }
    }
    return 0;
}



/* Opens protocol arg1 (IPv4, IPv6 or ARP) on interface arg0; IPv4 also
 * opens its ARP side. Returns the protocol entry's index.
 * NONMATCHING (96%): the original keeps &st->mProtos in a register from the
 * duplicate check to the index computation, and tests the two call results
 * with bge; b, where this gives blt. FIELD in DixFindIfProto or in the
 * index computation doesn't reproduce the first; nested ifs, an inline for
 * the driver calls and assignment in the test don't give the second. */
s16 AT_DIX_Open(s16 arg0, u16 arg1, s32 arg2, s32 arg3) {
    DixAll *st;
    DixEntry *e;
    DixProto *p;
    DixDriver *d;
    s16 idx;
    s16 r;

    st = (DixAll *)AT_DixParam;
    e = DixFindEntry(st, arg0);
    if (e == 0) {
        return -0x111;
    }
    if (arg1 != 0x800 && arg1 != 0x86DD && arg1 != 0x806) {
        return -2;
    }
    if (DixFindIfProto(st, e->m4, arg1) != 0) {
        return -2;
    }
    p = DixAllocProto(st);
    if (p == 0) {
        return -0x111;
    }
    p->mUsed = 1;
    p->mType = arg1;
    p->mIf = arg0;
    p->mKey = e->m4;
    d = &st->mDrivers[e->m4];
    idx = p - st->mProtos;
    if (d->mOpen != 0) {
        r = d->mOpen(e->m4, arg1);
        if (r < 0) {
            goto fail;
        }
        if (d->mGetMac != 0) {
            r = d->mGetMac(e->m4, e->unk6);
            if (r != 6) {
                goto fail;
            }
        } else {
            r = -0x111;
            goto fail;
        }
    } else {
        r = -0x111;
        goto fail;
    }
    switch (arg1) {
    case 0x800:
        AT_ARP_ProbeCancel(arg0);
        r = arp_open(arg0, idx, 1, arg1, 6, e->unk6, arg2, arg3);
        if (r < 0) {
            goto fail;
        }
        *(s16 *)p->unk8 = r;
        break;
    default:
        *(s16 *)p->unk8 = -1;
        break;
    }
    return idx;
fail:
    p->mUsed = 0;
    p->mType = 0;
    return r;
}



/* The interface identifier (modified EUI-64) for interface ifno, from
   its driver's MAC address. */
s32 AT_DIX_GetEUI64(s16 ifno, u8 *id) {
    DixAll *st;
    DixEntry *e;
    u8 mac[6];

    st = (DixAll *)AT_DixParam;
    e = DixFindEntry(st, ifno);
    if (e == 0) {
        return -0x111;
    }
    if (st->mDrivers[e->m4].mGetMac != 0) {
        if (st->mDrivers[e->m4].mGetMac(e->m4, mac) != 6) {
            return -0x111;
        }
        id[0] = mac[0] | 2;
        id[1] = mac[1];
        id[2] = mac[2];
        id[3] = 0xFF;
        id[4] = 0xFE;
        id[5] = mac[3];
        id[6] = mac[4];
        id[7] = mac[5];
        return 0;
    }
    return -0x111;
}
