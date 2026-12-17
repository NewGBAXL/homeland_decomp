/* AVE-TCP: tcpwin_3 (m2c draft; see docs/avetcp.md).
 * NONMATCHING: m2c draft. */
#include "avetcp/avetcp.h"

/* still largely m2c output: fields are reached by offset */
#define FIELD(expr, type_ptr, offset) (((type_ptr)(expr))[(offset) / sizeof(*(type_ptr)0)])
#define FIELD_B(expr, type_ptr, offset) (*(type_ptr)((s8*)(expr) + (offset)))

s32 AT_VP_SetVptrLocal();
s32 AT_API_SendfNotify();
s32 AT_API_RecvNotify();
s32 AT_API_SendNotify();

s32 AT_TCP_PutRecvWindow(IoList *list, u16 off, Tcb *t);
void AT_TCP_RecvWindowMerge(Tcb *t);
s32 AT_TCP_PutRecvWindowDisorder(IoList *list, u16 off, Tcb *t, struct TcpSeqHdr *seg);
void AT_TCP_InsertDisorder(u8 *arg0, s16 arg1, s32 arg2, s32 arg3);
void AT_TCP_UpdateSackList(u8 *arg0);
void AT_TCP_BuildSack(u8 *arg0);
s32 AT_TCP_FreeSendWindow(u32 n, Tcb *t);
s32 AT_TCP_GetSendWindow(u32 off, u32 len, IoList* out, Tcb* t);
s32 AT_TCP_PutSendWindow(s32 arg0, u8 *arg1, s32 arg2);

/* After the user's buffer was filled: a connection that is closing gets
 * a second callback saying so (-7). */
static inline void TcpUserClosing(Tcb *t, s16 id) {
    switch (t->mState) {
    case 0:
    case 5:
    case 7:
    case 8:
    case 10:
        t->mBusy = 0;
        AT_API_RecvNotify(id, t->mUserArg, -7);
        break;
    }
}

/* Takes in a segment's data (list, from byte off of its second piece on):
 * straight into the user's waiting buffer while there is one, the rest
 * into the receive ring. */
s32 AT_TCP_PutRecvWindow(IoList *list, u16 off, Tcb *t) {
    BufCursor dst;
    BufCursor src;
    s16 id = TCB_INDEX(t);
    u32 skip;
    s16 i;
    u32 n;
    u32 len;
    u32 room;

    if (!((t->mFlags2 >> 6) & 1)) {
        n = list->mCount;
        skip = 0;
        for (i = 1; i < n; i++) {
            if ((u16)list->mVecs[i].mLen > off) {
                skip = off;
                break;
            }
            off -= list->mVecs[i].mLen;
        }
        if (i == n) {
            return 0;
        }
        if (t->mBusy != 0) {
            AT_memcpy(&dst, &t->mUserPos, 8);
            while (i < list->mCount) {
                AT_memcpy(&src, &list->mVecs[i].mCur, 8);
                if (skip != 0) {
                    AT_VP_IncVptr(&src, skip);
                }
                len = list->mVecs[i].mLen - skip;
                if ((room = t->mUserLen - t->mUserGot) >= len) {
                    room = len;
                    AT_VP_Vmemcpy(&dst, &src, room);
                    t->mUserGot += room;
                    t->mRecvRead += room;
                    if (t->mRecvRead >= t->mRecvSize) {
                        t->mRecvRead -= t->mRecvSize;
                    }
                    t->mRecvWrite += room;
                    if (t->mRecvWrite >= t->mRecvSize) {
                        t->mRecvWrite -= t->mRecvSize;
                    }
                    AT_VP_IncVptr(&dst, room);
                    skip = 0;
                    i++;
                } else {
                    AT_VP_Vmemcpy(&dst, &src, room);
                    t->mUserGot += room;
                    t->mRecvRead += room;
                    if (t->mRecvRead >= t->mRecvSize) {
                        t->mRecvRead -= t->mRecvSize;
                    }
                    t->mRecvWrite += room;
                    if (t->mRecvWrite >= t->mRecvSize) {
                        t->mRecvWrite -= t->mRecvSize;
                    }
                    skip += room;
                }
                if (t->mUserLen == t->mUserGot) {
                    t->mBusy = 0;
                    AT_API_RecvNotify(id, t->mUserArg, (s16)t->mUserGot);
                    if (t->mBusy == 0) {
                        goto ring;
                    }
                    AT_memcpy(&dst, &t->mUserPos, 8);
                    if (i >= list->mCount) {
                        TcpUserClosing(t, id);
                        goto done;
                    }
                }
            }
            t->mBusy = 0;
            AT_API_RecvNotify(id, t->mUserArg, (s16)t->mUserGot);
            if (t->mBusy != 0) {
                TcpUserClosing(t, id);
            }
        } else {
        ring:
            AT_memcpy(&dst, &t->mRecvBuf, 8);
            AT_VP_IncVptr(&dst, t->mRecvWrite);
            for (; i < list->mCount; i++) {
                AT_memcpy(&src, &list->mVecs[i].mCur, 8);
                if (skip != 0) {
                    AT_VP_IncVptr(&src, skip);
                }
                len = list->mVecs[i].mLen - skip;
                room = t->mRecvSize - t->mRecvCount;
                if (len > room) {
                    len = room;
                }
                t->mRecvCount += len;
                if (t->mRecvWrite + len >= t->mRecvSize) {
                    AT_VP_Vmemcpy(&dst, &src, t->mRecvSize - t->mRecvWrite);
                    AT_memcpy(&dst, &t->mRecvBuf, 8);
                    AT_VP_IncVptr(&src, t->mRecvSize - t->mRecvWrite);
                    room = t->mRecvSize - t->mRecvWrite;
                    t->mRecvWrite = 0;
                    len -= room;
                }
                if (len != 0) {
                    AT_VP_Vmemcpy(&dst, &src, len);
                    t->mRecvWrite += len;
                    AT_VP_IncVptr(&dst, len);
                }
                skip = 0;
            }
        }
    done:
        AT_TCP_RecvWindowMerge(t);
        return 0;
    }
    return -1;
}



/* Takes the out-of-order ranges the expected sequence number has reached
 * into the ring, and drops them from the list. */
void AT_TCP_RecvWindowMerge(Tcb *t) {
    s16 last = t->mOooCount;
    s16 i;
    s16 n;
    s16 k;
    s32 d;
    s32 unused; /* the original left one: it sizes the frame */

    if (last != -1) {
        for (i = 0; i <= last; i++) {
            if ((s32)(t->mRcvNext - t->mOoo[i].mEnd) < 0) {
                break;
            }
        }
        if (i <= last && (s32)(t->mRcvNext - t->mOoo[i].mStart) >= 0) {
            d = t->mOoo[i].mEnd - t->mRcvNext;
            t->mRecvWrite += d;
            if (t->mRecvWrite >= t->mRecvSize) {
                t->mRecvWrite -= t->mRecvSize;
            }
            n = i + 1;
            t->mRecvCount += d;
            t->mRcvNext = t->mOoo[i].mEnd;
        } else {
            n = i;
        }
        AT_TCP_UpdateSackList((u8 *)t);
        if (n > 0) {
            t->mOooCount -= n;
            for (k = 0; k < n; k++) {
                t->mOooBytes -= t->mOoo[k].mEnd - t->mOoo[k].mStart;
            }
            for (k = 0; k <= t->mOooCount; k++) {
                t->mOoo[k] = t->mOoo[k + n];
            }
            if (t->mOooCount == -1) {
                t->mOooLast = -1;
                return;
            }
            t->mOooLast = 0;
        }
    }
}


/* The start of a TCP header, as the receive path passes it. */
typedef struct TcpSeqHdr {
    u16 mSrcPort;
    u16 mDstPort;
    s32 mSeq;
} TcpSeqHdr;

/* Drops out-of-order range k. */
static inline void TcpOooRemove(Tcb *t, s16 k) {
    s16 j;

    if (k >= 0 && t->mOooCount >= 0 && k <= t->mOooCount) {
        t->mOooBytes -= t->mOoo[k].mEnd - t->mOoo[k].mStart;
        for (j = k; j < t->mOooCount; j++) {
            t->mOoo[j] = t->mOoo[j + 1];
        }
        t->mOooCount--;
    }
}


/* Takes in a segment that arrived ahead of the expected sequence number:
 * its data goes into the ring at its place, and its range into the
 * out-of-order list (merged with its neighbours). */
s32 AT_TCP_PutRecvWindowDisorder(IoList *list, u16 off, Tcb *t, TcpSeqHdr *seg) {
    BufCursor dst;
    BufCursor src;
    u32 skip;
    s32 total;
    s32 gap;
    u32 size;
    u32 n;
    u32 i;
    u32 pos;
    u32 room;
    s16 last;
    s32 start;
    s32 end;
    s32 d;
    s16 k;
    TcbRange *r;

    if (!((t->mFlags2 >> 6) & 1)) {
        skip = 0;
        total = 0;
        gap = seg->mSeq - t->mRcvNext;
        if (gap <= 0) {
            return 0;
        }
        size = t->mRecvSize;
        if (gap + (list->unk8 - off) > size - t->mRecvCount) {
            return 0;
        }
        n = list->mCount;
        for (i = 0; i < n; i++) {
            if ((u16)list->mVecs[i].mLen > off) {
                skip = off;
                break;
            }
            off -= list->mVecs[i].mLen;
        }
        if (i == n) {
            return 0;
        }
        pos = t->mRecvWrite + gap;
        if (pos > size) {
            pos -= size;
        }
        AT_memcpy(&dst, &t->mRecvBuf, 8);
        AT_VP_IncVptr(&dst, pos);
        for (; i < list->mCount; i++) {
            AT_memcpy(&src, &list->mVecs[i].mCur, 8);
            if (skip != 0) {
                AT_VP_IncVptr(&src, skip);
            }
            skip = list->mVecs[i].mLen - skip;
            room = t->mRecvSize - t->mRecvCount;
            if (skip > room) {
                skip = room;
            }
            total += skip;
            if (pos + skip >= t->mRecvSize) {
                AT_VP_Vmemcpy(&dst, &src, t->mRecvSize - pos);
                AT_memcpy(&dst, &t->mRecvBuf, 8);
                AT_VP_IncVptr(&src, t->mRecvSize - pos);
                skip -= t->mRecvSize - pos;
            }
            if (skip != 0) {
                AT_VP_Vmemcpy(&dst, &src, skip);
                AT_VP_IncVptr(&dst, (s16)skip);
            }
            skip = 0;
        }
        last = t->mOooCount;
        start = seg->mSeq;
        end = start + total;
        if (last == -1) {
            AT_TCP_InsertDisorder((u8 *)t, 0, start, end);
            t->mOooLast = 0;
        } else {
            if ((s32)(start - t->mOoo[0].mStart) <= 0) {
                AT_TCP_InsertDisorder((u8 *)t, 0, start, end);
                k = 0;
                goto merge;
            }
            for (k = 1; k <= last; k++) {
                if ((s32)(start - t->mOoo[k].mStart) <= 0) {
                    r = t->mOoo;
                    r += k - 1;
                    if ((s32)(start - r->mEnd) <= 0) {
                        d = end - r->mEnd;
                        if (d < 0) {
                            goto done;
                        }
                        k--;
                        t->mOooBytes += d;
                        r->mEnd = end;
                    } else {
                        AT_TCP_InsertDisorder((u8 *)t, k, start, end);
                    }
                    break;
                }
            }
            if (k == t->mOooCount + 1) {
                r = t->mOoo;
                r += k - 1;
                if ((s32)(start - r->mEnd) <= 0) {
                    d = end - r->mEnd;
                    if (d < 0) {
                        goto done;
                    }
                    k--;
                    t->mOooBytes += d;
                    r->mEnd = end;
                } else {
                    AT_TCP_InsertDisorder((u8 *)t, k, start, end);
                }
            }
        merge:
            t->mOooLast = k;
            while (k + 1 <= t->mOooCount) {
                if ((s32)(t->mOoo[k].mEnd - t->mOoo[k + 1].mStart) < 0) {
                    break;
                }
                if ((s32)(t->mOoo[k].mEnd - t->mOoo[k + 1].mEnd) >= 0) {
                    TcpOooRemove(t, k + 1);
                } else {
                    t->mOooBytes += t->mOoo[k + 1].mEnd - t->mOoo[k].mEnd;
                    t->mOoo[k].mEnd = t->mOoo[k + 1].mEnd;
                    TcpOooRemove(t, k + 1);
                }
            }
        }
    done:
        AT_TCP_BuildSack((u8 *)t);
        return 0;
    }
    return -1;
}



void AT_TCP_InsertDisorder(u8 *arg0, s16 arg1, s32 arg2, s32 arg3) {
    Tcb *t;
    s16 i;

    t = (Tcb *) arg0;
    if (arg1 < 0) {
        return;
    }
    if (arg1 > t->mOooCount + 1) {
        return;
    }
    if (arg1 > 0x1F) {
        return;
    }
    if (t->mOooCount >= 0x1F) {
        t->mOooCount = 0x1E;
    }
    for (i = t->mOooCount; i >= arg1; i--) {
        t->mOoo[i + 1] = t->mOoo[i];
    }
    t->mOoo[arg1].mStart = arg2;
    t->mOoo[arg1].mEnd = arg3;
    t->mOooCount++;
    t->mOooBytes += arg3 - arg2;
}



void AT_TCP_UpdateSackList(u8 *arg0) {
    Tcb *t;
    s16 i;
    s16 j;

    t = (Tcb *) arg0;
    i = 0;
    while (i < 5) {
        if (t->mSack[i].mStart == t->mSack[i].mEnd) {
            return;
        }
        if ((s32) (t->mSack[i].mEnd - t->mRcvNext) <= 0) {
            for (j = i; j < 4; j++) {
                t->mSack[j] = t->mSack[j + 1];
            }
            t->mSack[4].mStart = 0;
            t->mSack[4].mEnd = 0;
        } else {
            i++;
        }
    }
}



void AT_TCP_BuildSack(u8 *arg0) {
    Tcb *t;
    u32 start;
    u32 end;
    s16 i;
    s16 j;
    s16 k;

    t = (Tcb *) arg0;
    if (t->mOooLast == -1) {
        return;
    }
    start = t->mOoo[t->mOooLast].mStart;
    end = t->mOoo[t->mOooLast].mEnd;
    for (i = 4; i > 0; i--) {
        t->mSack[i] = t->mSack[i - 1];
    }
    t->mSack[0].mStart = start;
    t->mSack[0].mEnd = end;
    for (i = 4; i > 0; i--) {
        if (t->mSack[i].mStart == t->mSack[i].mEnd) {
            continue;
        }
        for (j = i - 1; j >= 0; j--) {
            if ((s32) (t->mSack[i].mStart - t->mSack[j].mStart) >= 0 &&
                (s32) (t->mSack[i].mEnd - t->mSack[j].mEnd) <= 0) {
                for (k = i; k < 5; k++) {
                    t->mSack[k] = t->mSack[k + 1];
                }
                t->mSack[4].mStart = 0;
                t->mSack[4].mEnd = 0;
                break;
            }
        }
    }
}


/* mFlags2 as bits: record mode is the top one. */
typedef struct TcbFlags2 {
    u8 mRecord : 1;
    u8 mRest : 7;
} TcbFlags2;

/* A record in the send ring of a record-mode connection (0x10 bytes): a
 * user's buffer, the bytes left in it and its callback. */
typedef struct TcpSendRec {
    /* 0x0 */ BufCursor mCur;
    /* 0x8 */ s16 mLen;
    /* 0xA */ s16 mOff;
    /* 0xC */ u32 mCb; /* the callback */
} TcpSendRec;


/* Drops n acknowledged bytes from the send side: whole records (each one
 * called back) in record mode, else the ring and then the queued user
 * segments; then moves what fits of the segments into the ring. */
s32 AT_TCP_FreeSendWindow(u32 n, Tcb *t) {
    TcpSendRec rec;
    BufCursor ring;
    BufCursor src;
    BufCursor dst;
    s16 id;
    u32 left;
    s16 i;
    s32 k;
    u32 room;
    s16 len;
    u32 cnt;
    IoVec *v;

    id = TCB_INDEX(t);
    if ((u32)((t->mFlags2 >> 7) & 1) == 1) {
        ring.mKind = 1;
        left = n;
        src.mKind = 1;
        if (n != 0 && t->mSendCount != 0) {
            AT_VP_SetVptrLocal(&src, (u32)&rec);
            AT_memcpy(&ring, &t->mSendBuf, 8);
            if ((s32)t->mSendRead != 0) {
                AT_VP_IncVptr(&ring, t->mSendRead * 0x10);
            }
            AT_VP_Vmemcpy(&src, &ring, 0x10);
            while ((u32)rec.mLen <= left && t->mSendCount != 0) {
                t->mSendCount--;
                left -= rec.mLen;
                t->mSegBytes -= rec.mLen;
                if (t->mSendRead < 0x40) {
                    t->mSendRead++;
                } else {
                    t->mSendRead = 0;
                }
                if (t->mSendCount == 0) {
                    t->mSendWrite = 0;
                    t->mSendRead = 0;
                    ((TcbFlags2 *)&t->mFlags2)->mRecord = 0;
                }
                AT_API_SendfNotify(id, rec.mCb, 0, &rec);
                k = t->mSendRead;
                AT_memcpy(&ring, &t->mSendBuf, 8);
                if (k != 0) {
                    AT_VP_IncVptr(&ring, k * 0x10);
                }
                AT_VP_Vmemcpy(&src, &ring, 0x10);
            }
            if (left != 0 && t->mSendCount != 0) {
                t->mSegBytes -= left;
                rec.mLen -= (s16)left;
                rec.mOff += (s16)left;
                AT_VP_Vmemcpy(&ring, &src, 0x10);
            }
        }
        return 0;
    }
    if (n != 0) {
        cnt = t->mSendCount;
        if (n <= cnt) {
            t->mSendCount = cnt - n;
            t->mSendRead += n;
            if (t->mSendRead >= t->mSendSize) {
                t->mSendRead -= t->mSendSize;
            }
        } else {
            t->mSendCount = 0;
            n -= cnt;
            v = t->mSegs;
            t->mSendRead = t->mSendWrite;
            t->mSegBytes -= n;
            for (i = 0; (u32)i < t->mSegCount && n != 0; i++, v++) {
                len = v->mLen;
                if (n >= (u32)len) {
                    v->mLen = 0;
                    n -= len;
                } else {
                    v->mLen = len - n;
                    AT_VP_IncVptr(&v->mCur, n);
                    n = 0;
                }
            }
        }
    }
    if (t->mSegBytes != 0 && t->mSegBytes <= t->mSendSize - t->mSendCount) {
        AT_memcpy(&dst, &t->mSendBuf, 8);
        AT_VP_IncVptr(&dst, t->mSendWrite);
        v = t->mSegs;
        for (i = 0; (u32)i < t->mSegCount; v++, i++) {
            if (v->mLen > 0) {
                t->mSendCount += v->mLen;
                room = t->mSendSize - t->mSendWrite;
                if ((u32)v->mLen > room) {
                    AT_VP_Vmemcpy(&dst, &v->mCur, room);
                    AT_VP_IncVptr(&v->mCur, room);
                    v->mLen -= room;
                    t->mSegBytes -= room;
                    t->mSendWrite = 0;
                    AT_memcpy(&dst, &t->mSendBuf, 8);
                }
                len = v->mLen;
                AT_VP_Vmemcpy(&dst, &v->mCur, len);
                t->mSendWrite += len;
                AT_VP_IncVptr(&dst, len);
                t->mSegBytes -= len;
                v->mLen = 0;
            }
        }
        if (t->mSegBytes != 0) {
            return 0;
        }
        t->mSegBytes = 0;
        t->mSegCount = 0;
        AT_API_SendNotify(id, t->m1FC, 0);
    } else if (t->mSegBytes == 0) {
        AT_API_SendNotify(id, t->m1FC, 0);
    }
    return 0;
}


/* A record of a record-mode send ring (0x10 bytes). */
typedef struct SendRec {
    /* 0x0 */ BufCursor mCur;
    /* 0x8 */ s16 mLen;
    /* 0xA */ s16 mOff;
    /* 0xC */ u8 unkC[4];
} SendRec;


/* Gathers len bytes of t's send data from off on into out's pieces: from
 * the record ring (record mode), or from the byte ring and then the user
 * segments queued after it. */
s32 AT_TCP_GetSendWindow(u32 off, u32 len, IoList* out, Tcb* t) {
    s32 idx;
    SendRec rec;
    BufCursor c30;
    BufCursor c28;
    BufCursor c20;
    u32 left;
    u32 pos;
    s32 start;
    s32 n;
    s32 i;
    s32 j;
    IoVec* dst;
    IoVec* src;
    s16 tmp;
    s32 seg;
    BufCursor c18;
    s32 k;
    u32 uoff;
    u32 cnt;
    IoVec* v;
    s32 first;
    IoVec* p;
    u32 got;
    s16 l;

    if ((u32)((t->mFlags2 >> 7) & 1) == 1) {
        c30.mKind = 1;
        left = len;
        c28.mKind = 1;
        c20.mKind = 1;
        if (len != 0 && t->mSendCount != 0) {
        AT_VP_SetVptrLocal(&c20, &rec);
        idx = t->mSendRead;
        AT_memcpy(&c30, &t->mSendBuf, 8);
        if (idx != 0) {
            AT_VP_IncVptr(&c30, idx << 4);
        }
        AT_VP_Vmemcpy(&c20, &c30, 0x10);
        if (off != 0) {
            while (rec.mLen <= off) {
                off -= rec.mLen;
                if (idx < 0x40) {
                    idx++;
                } else {
                    idx = 0;
                }
                AT_memcpy(&c30, &t->mSendBuf, 8);
                if (idx != 0) {
                    AT_VP_IncVptr(&c30, idx << 4);
                }
                AT_VP_Vmemcpy(&c20, &c30, 0x10);
            }
            AT_memcpy(&c28, &rec, 8);
            rec.mLen -= (s16)off;
            AT_VP_IncVptr(&c28, rec.mOff);
            AT_VP_IncVptr(&c28, off);
        } else {
            AT_memcpy(&c28, &rec, 8);
            AT_VP_IncVptr(&c28, rec.mOff);
        }
        start = out->mCount;
        while (left != 0) {
            v = &out->mVecs[out->mCount];
            if (left >= (l = rec.mLen)) {
                out->unk8 += (v->mLen = l);
                left -= rec.mLen;
            } else {
                v->mLen = left;
                out->unk8 += left;
                left = 0;
            }
            AT_memcpy(&v->mCur, &c28, 8);
            out->mCount++;
            if (left != 0) {
                if (idx < 0x40) {
                    idx++;
                } else {
                    idx = 0;
                }
                AT_memcpy(&c30, &t->mSendBuf, 8);
                if (idx != 0) {
                    AT_VP_IncVptr(&c30, idx << 4);
                }
                AT_VP_Vmemcpy(&c20, &c30, 0x10);
                AT_memcpy(&c28, &rec, 8);
            }
        }
        n = out->mCount - start;
        i = (n - 2) / 2;
        j = (n + 1) / 2;
        while (i >= 0 && j < n) {
            AT_memcpy(&c18, &out->mVecs[j].mCur, 8);
            AT_memcpy(&out->mVecs[j].mCur, &out->mVecs[i].mCur, 8);
            AT_memcpy(&out->mVecs[i].mCur, &c18, 4);
            tmp = out->mVecs[j].mLen;
            out->mVecs[j].mLen = out->mVecs[i].mLen;
            out->mVecs[i].mLen = tmp;
            i--;
            j++;
        }
        return 0;
        }
        return -1;
    }

    cnt = t->mSendCount;
    uoff = (u16)off;
    seg = -1;
    pos = uoff + t->mSendRead;
    k = 0;
    if (off >= cnt + t->mSegBytes) {
        return -1;
    }
    if (off < cnt) {
        if (len + off <= cnt) {
            if (t->mSendRead + off < t->mSendSize) {
                if (len + (t->mSendRead + off) <= t->mSendSize) {
                    out->mCount = 1;
                    AT_memcpy(&out->mVecs[0].mCur, &t->mSendBuf, 8);
                    AT_VP_IncVptr(&out->mVecs[0].mCur, pos);
                    out->mVecs[0].mLen = len;
                } else {
                    out->mCount = 2;
                    AT_memcpy(&out->mVecs[0].mCur, &t->mSendBuf, 8);
                    AT_memcpy(&out->mVecs[1].mCur, &t->mSendBuf, 8);
                    AT_VP_IncVptr(&out->mVecs[1].mCur, pos);
                    got = t->mSendSize - pos;
                    out->mVecs[1].mLen = got;
                    out->mVecs[0].mLen = len - got;
                }
            } else {
                out->mCount = 1;
                AT_memcpy(&out->mVecs[0].mCur, &t->mSendBuf, 8);
                AT_VP_IncVptr(&out->mVecs[0].mCur, pos - t->mSendSize);
                out->mVecs[0].mLen = len;
            }
            out->unk8 = len;
            return 0;
        }
        len -= cnt - uoff;
    } else {
        off -= cnt;
        p = t->mSegs;
        for (k = 0; k < t->mSegCount; p++, k++) {
            if (off < p->mLen) {
                out->mCount = 1;
                first = k;
                uoff = (u16)off;
                AT_memcpy(&out->mVecs[0].mCur, &p->mCur, 8);
                AT_VP_IncVptr(&out->mVecs[0].mCur, uoff);
                out->unk8 = len;
                out->mVecs[0].mLen = len;
                if (len + off <= p->mLen) {
                    out->unk8 = len;
                    out->mVecs[0].mLen = len;
                    return 0;
                }
                got = p->mLen - uoff;
                out->unk8 = got;
                out->mVecs[0].mLen = got;
                k++;
                while (k < t->mSegCount) {
                    i = k - first;
                    src = out->mVecs;
                    src += i - 1;
                    dst = &out->mVecs[i];
                    for (; i > 0; i--) {
                        AT_memcpy(&dst->mCur, &src->mCur, 8);
                        dst->mLen = src->mLen;
                        src--;
                        dst--;
                    }
                    len -= got;
                    out->mCount++;
                    AT_memcpy(&out->mVecs[0].mCur, &(++p)->mCur, 8);
                    if ((s32)len <= p->mLen) {
                        out->mVecs[0].mLen = len;
                        out->unk8 += len;
                        return 0;
                    }
                    out->mVecs[0].mLen = p->mLen;
                    k++;
                    out->unk8 += p->mLen;
                    got = p->mLen;
                }
                out->unk8 = 0;
                out->mVecs[0].mLen = 0;
                out->mVecs[1].mLen = 0;
                return 0;
            }
            off -= p->mLen;
        }
        return 0;
    }

    p = &t->mSegs[i = 0];
    for (; i < t->mSegCount; p++, i++) {
        if (len <= p->mLen) {
            out->mCount = 1;
            AT_memcpy(&out->mVecs[0].mCur, &p->mCur, 8);
            out->unk8 = len;
            out->mVecs[0].mLen = len;
            k = 1;
            break;
        }
        len -= p->mLen;
    }
    v = out->mVecs;
    v += k;
    p--;
    i--;
    while (i > -1) {
        out->mCount++;
        AT_memcpy(&v->mCur, &p->mCur, 8);
        k++;
        v->mLen = p->mLen;
        out->unk8 += p->mLen;
        p--;
        i--;
        v++;
    }
    v = &out->mVecs[k];
    if (seg < 0) {
        pos = uoff;
        pos += t->mSendRead;
        if (pos < t->mSendSize) {
            if (t->mSendRead + t->mSendCount <= t->mSendSize) {
                out->mCount++;
                AT_memcpy(&v->mCur, &t->mSendBuf, 8);
                AT_VP_IncVptr(&v->mCur, pos);
                v->mLen = t->mSendCount - uoff;
            } else {
                out->mCount += 2;
                AT_memcpy(&v->mCur, &t->mSendBuf, 8);
                AT_memcpy(&v[1].mCur, &t->mSendBuf, 8);
                AT_VP_IncVptr(&v[1].mCur, pos);
                l = t->mSendSize - pos;
                v[1].mLen = l;
                v->mLen = (t->mSendCount - uoff) - l;
            }
        } else {
            out->mCount++;
            AT_memcpy(&v->mCur, &t->mSendBuf, 8);
            AT_VP_IncVptr(&v->mCur, pos - t->mSendSize);
            v->mLen = t->mSendCount - uoff;
        }
        out->unk8 += t->mSendCount - uoff;
    } else {
        out->mCount++;
        AT_memcpy(&v->mCur, &t->mSegs[seg].mCur, 4);
        AT_VP_IncVptr(&v->mCur, uoff);
        l = t->mSegFirstLen - uoff;
        v->mLen = l;
        out->unk8 += l;
    }
    return 0;
}


typedef struct SendPend {
    u8 pad0[0x20];
    s32 m20;
    u8 pad24[0x10];
    u32 m34;
    u8 pad38[0x1FC - 0x38];
    s32 m1FC;
    u8 pad200[4];
    u8 mFlag : 1;
    u8 mRest : 7;
} SendPend;

static inline u32 SendPendBytes(SendPend *t) {
    return t->mFlag ? t->m34 : t->m20 + t->m34;
}


s32 AT_TCP_PutSendWindow(s32 arg0, u8 *arg1, s32 arg2) {
    SendPend *t = (SendPend *) arg1;

    if (t->mFlag == 1 && SendPendBytes(t) != 0) {
        return -1;
    }
    t->m1FC = arg2;
    AT_memcpy((void*)(arg1 + 0x2C), (const void*)(arg0), (u32)(0x9C));
    t->mFlag = 0;
    return 0;
}
