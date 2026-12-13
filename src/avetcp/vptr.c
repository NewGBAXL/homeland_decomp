/* AVE-TCP: buffer cursors (moving, resolving and copying between them) and
 * a small table of 0x138-byte work slots. */
#include "avetcp/avetcp.h"

typedef struct Slot {
    /* 0x00 */ s16 mUsed;
    /* 0x02 */ u8 unk2[0x9C - 0x2];
} Slot;

typedef struct SlotTable {
    /* 0x0 */ s16 mCount;
    /* 0x4 */ Slot* mSlots;
} SlotTable;

extern SlotTable AT_BuffsParam;

void AT_VP_Unassign(SlotTable* t);
void AT_VP_Assign(SlotTable* t);
s16 AT_MP_Free(BufCursor* c);

/* A packet handle's address (0 if the buffer number is out of range). */
#define PKT_OK(h) (gPktTable.mCount >= (s16)((h) >> 24))
#define PKT_ADDR(h, e)                                                            \
    ((e) = (PktBuf*)(gPktTable.mBufs + (s16)((h) >> 24) * 0x3C),                  \
     (e)->mSegs[(s16)(u8)((h) >> 16)].mOffset + ((u16)(h) + (e)->mBase))

s32 AT_VP_Term(void) {
    AT_VP_Unassign(&AT_BuffsParam);
    AT_BuffsParam.mCount = 0;
    return 0;
}



s32 AT_VP_Init(void) {
    s16 i;
    Slot* slot;

    AT_VP_Assign(&AT_BuffsParam);
    slot = AT_BuffsParam.mSlots;
    for (i = 0; i < AT_BuffsParam.mCount; i++, slot++) {
        slot->mUsed = 0;
    }
    return 0;
}



s32 AT_VP_FreeMempool(BufCursor* c) {
    if (c != 0) {
        switch (c->mKind) {
        case 1:
            break;
        case 2:
        case 4:
            if (AT_MP_Free(c) < 0) {
                return -1;
            }
            return 0;
        case 3:
            break;
        }
    }
    return -1;
}


#define PKT_ENTRY(h) ((PktBuf*)(gPktTable.mBufs + (s16)((h) >> 24) * 0x3C))
#define PKT_ADDR2(h) (PKT_ENTRY(h)->mSegs[(s16)(u8)((h) >> 16)].mOffset + ((u16)(h) + PKT_ENTRY(h)->mBase))

/* IoVec/IoList: include/avetcp/avetcp.h. */

u16 AT_sum(); /* the ones' complement sum of words */


/* The ones' complement checksum over a list's pieces (from the last when
 * reverse is 1, else from the second); an odd byte carries to the next. */
u16 AT_VP_ChksumBuffs(IoList* list, s16 reverse) {
    IoVec* v;
    BufCursor* c;
    u32 sum;
    const u8* data;
    s32 n;
    s32 i;
    s16 odd;
    s16 len;
    union {
        u16 w;
        u8 b[2];
    } pair;

    sum = 0;
    odd = 0;
    n = list->mCount;
    pair.w = 0;
    if (reverse == 1) {
        v = (IoVec*)list + n;
        while (n != 0) {
            c = &v->mCur;
            n--;
            v--;
            switch (c->mKind) {
            case 1:
            case 4:
                data = (const u8*)c->mAddr;
                break;
            case 2:
                if (!PKT_OK(c->mAddr)) {
                    return 0;
                }
                data = (const u8*)PKT_ADDR2(c->mAddr);
                break;
            case 3:
                data = (const u8*)v[1].mCur.mAddr;
                break;
            }
            len = v[1].mLen;
            if (odd) {
                pair.b[1] = *data++;
                len--;
                sum += pair.w;
            }
            if (len & 1) {
                pair.b[0] = data[len - 1];
                odd = 1;
                len--;
                pair.b[1] = 0;
            } else {
                pair.w = 0;
                odd = 0;
            }
            sum += AT_sum(data, (s16)(len >> 1));
        }
        if (odd) {
            sum += pair.w;
        }
    } else {
        for (i = 1; i < n; i++) {
            c = &list->mVecs[i].mCur;
            switch (c->mKind) {
            case 1:
            case 4:
                data = (const u8*)c->mAddr;
                break;
            case 2:
                if (!PKT_OK(c->mAddr)) {
                    return 0;
                }
                data = (const u8*)PKT_ADDR2(c->mAddr);
                break;
            case 3:
                data = (const u8*)list->mVecs[i].mCur.mAddr;
                break;
            }
            len = list->mVecs[i].mLen;
            if (odd) {
                pair.b[1] = *data++;
                len--;
                sum += pair.w;
            }
            if (len & 1) {
                pair.b[0] = data[len - 1];
                odd = 1;
                len--;
                pair.b[1] = 0;
            } else {
                pair.w = 0;
                odd = 0;
            }
            sum += AT_sum(data, (s16)(len >> 1));
        }
        if (odd) {
            sum += pair.w;
        }
    }
    if (sum & 0xFFFF0000) {
        sum = (sum >> 16) + (u16)sum;
        sum += sum >> 16;
    }
    return sum;
}



void AT_VP_IncVptr(BufCursor* c, u32 n) {
    switch (c->mKind) {
    case 1:
        c->mAddr += n;
        break;
    case 2:
        c->mAddr += n;
        break;
    case 3:
        c->mAddr += n;
        break;
    case 4:
        break;
    }
}



u32 AT_VP_GetVptrLocal(BufCursor* c) {
    PktBuf* e;
    u32 h;
    s16 idx;

    switch (c->mKind) {
    case 4:
    case 1:
        return c->mAddr;
    case 2:
        h = c->mAddr;
        idx = h >> 24;
        if (gPktTable.mCount < idx) {
            return 0;
        }
        e = (PktBuf*)(gPktTable.mBufs + idx * 0x3C);
        return e->mSegs[(s16)(u8)(h >> 16)].mOffset + ((u16)h + e->mBase);
    case 3:
        return c->mAddr;
    default:
        return 0;
    }
}



void AT_VP_SetVptrExpool(BufCursor* c, u32 addr) {
    c->mAddr = addr;
    c->mKind = 4;
}



void AT_VP_SetVptrExternal(BufCursor* c, u32 addr) {
    c->mAddr = addr;
    c->mKind = 3;
}



void AT_VP_SetVptrLocal(BufCursor* c, u32 addr) {
    c->mAddr = addr;
    c->mKind = 1;
}


#define PKT_RESOLVE(h, out)                                                 \
    e = (PktBuf*)(gPktTable.mBufs + idx * 0x3C);                            \
    out = e->mSegs[(s16)(u8)((h) >> 16)].mOffset + ((u16)(h) + e->mBase)


void AT_VP_Vmemcpy(dst, src, n)
BufCursor* dst;
BufCursor* src;
u32 n;
{
    PktBuf* e;
    u32 h;
    u32 a;
    s16 idx;

    switch (src->mKind) {
    case 4:
    case 1:
        switch (dst->mKind) {
        case 4:
        case 1:
            AT_memcpy((void*)dst->mAddr, (void*)src->mAddr, n);
            return;
        case 2:
            h = dst->mAddr;
            idx = h >> 24;
            if (gPktTable.mCount >= idx) {
                PKT_RESOLVE(h, a);
                AT_memcpy((void*)a, (void*)src->mAddr, n);
                return;
            }
            return;
        case 3:
            AT_memcpy((void*)dst->mAddr, (void*)src->mAddr, n);
            return;
        }
        break;
    case 2:
        switch (dst->mKind) {
        case 4:
        case 1:
            h = src->mAddr;
            idx = h >> 24;
            if (gPktTable.mCount >= idx) {
                PKT_RESOLVE(h, a);
                AT_memcpy((void*)dst->mAddr, (void*)a, n);
                return;
            }
            break;
        case 2:
            h = src->mAddr;
            idx = h >> 24;
            if (gPktTable.mCount >= idx) {
                u32 b;
                PKT_RESOLVE(h, b);
                h = dst->mAddr;
                idx = h >> 24;
                if (gPktTable.mCount >= idx) {
                    PKT_RESOLVE(h, a);
                    AT_memcpy((void*)a, (void*)b, n);
                    return;
                }
            }
            break;
        case 3:
            h = src->mAddr;
            idx = h >> 24;
            if (gPktTable.mCount >= idx) {
                PKT_RESOLVE(h, a);
                AT_memcpy((void*)dst->mAddr, (void*)a, n);
                return;
            }
            break;
        }
        break;
    case 3:
        switch (dst->mKind) {
        case 4:
        case 1:
            AT_memcpy((void*)dst->mAddr, (void*)src->mAddr, n);
            return;
        case 2:
            h = dst->mAddr;
            idx = h >> 24;
            if (gPktTable.mCount >= idx) {
                PKT_RESOLVE(h, a);
                AT_memcpy((void*)a, (void*)src->mAddr, n);
                return;
            }
            break;
        case 3:
            AT_memcpy((void*)dst->mAddr, (void*)src->mAddr, n);
            break;
        }
        break;
    }
}



void AT_VP_FreeBuffs(Slot* p) {
    s16 i;
    Slot* slot = AT_BuffsParam.mSlots;

    for (i = 0; i < AT_BuffsParam.mCount; i++, slot++) {
        if (slot->mUsed == 1 && slot == p) {
            slot->mUsed = 0;
            return;
        }
    }
}



Slot* AT_VP_AllocBuffs(void) {
    Slot* slot = AT_BuffsParam.mSlots;
    s16 i;

    for (i = 0; i < AT_BuffsParam.mCount; i++, slot++) {
        if (slot->mUsed == 0) {
            slot->mUsed = 1;
            return slot;
        }
    }
    return 0;
}
