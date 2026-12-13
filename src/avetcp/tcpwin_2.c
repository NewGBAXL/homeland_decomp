/* AVE-TCP: handing received TCP data to the user. A receive request copies
 * from the connection's receive ring into the user's buffer, in up to two
 * pieces when it wraps, and calls back; a connection in a closing state
 * reports the end (-7) or a reset (-11) instead. */
#include "avetcp/avetcp.h"

void AT_API_RecvNotify(s16 tcb, s32 arg, s16 result); /* the receive callback */
void AT_API_ASRCall(s16 tcb, s32 a, int b, int c);
void AT_TCP_Rawsend(Tcb* t);

s32 AT_TCP_SetRecvReq(Tcb* t, const void* buf, u32 len, s32 arg) {
    BufCursor src;
    BufCursor dst;
    s32 n;
    u32 first;
    s16 id = TCB_INDEX(t);

    if (t->mBusy) {
        return -4;
    }
    if ((t->mFlags2 >> 6) & 1) {
        return -4;
    }
    t->mUserArg = arg;
    AT_memcpy(&t->mUserPos, buf, 8);
    t->mUserLen = len;
    n = 0;
    t->mUserGot = n;
    if (t->mRecvCount == 0) {
        switch (t->mState) {
        case 0:
        case 5:
        case 7:
        case 8:
        case 10:
            t->mBusy = n;
            AT_API_RecvNotify(id, t->mUserArg, -7);
            while (t->mBusy) {
                t->mBusy = n;
                AT_API_RecvNotify(id, t->mUserArg, -7);
            }
            return 0;
        case -1:
            t->mBusy = n;
            AT_API_RecvNotify(id, t->mUserArg, -11);
            while (t->mBusy) {
                t->mBusy = n;
                AT_API_RecvNotify(id, t->mUserArg, -11);
            }
            return 0;
        default:
            return 0;
        }
    }
    do {
        {
            u32 count = t->mRecvCount;
            u32 len = t->mUserLen;
            n = count > len ? len : count;
        }
        t->mUserGot = n;
        AT_memcpy(&src, &t->mRecvBuf, 8);
        AT_VP_IncVptr(&src, t->mRecvRead);
        AT_memcpy(&dst, &t->mUserPos, 8);
        if (t->mRecvRead + n > t->mRecvSize) {
            first = t->mRecvSize - t->mRecvRead;
            AT_VP_Vmemcpy(&dst, &src, first);
            AT_VP_IncVptr(&dst, first);
            n -= first;
            t->mRecvCount -= first;
            t->mRecvRead = 0;
            AT_memcpy(&src, &t->mRecvBuf, 8);
        }
        AT_VP_Vmemcpy(&dst, &src, n);
        t->mRecvCount -= n;
        t->mRecvRead += n;
        if (t->mRecvRead >= t->mRecvSize) {
            t->mRecvRead -= t->mRecvSize;
        }
        t->mBusy = 0;
        AT_API_RecvNotify(id, t->mUserArg, (s16)t->mUserGot);
    } while (t->mBusy && t->mRecvCount);
    if (t->m53C == 0) {
        t->mFlags &= ~1;
    }
    if (t->mState != -1 && t->mState != 0) {
        AT_TCP_Rawsend(t);
    }
    if (t->mBusy) {
        switch (t->mState) {
        case 0:
        case 5:
        case 7:
        case 8:
        case 10:
            AT_API_RecvNotify(id, t->mUserArg, -7);
            break;
        case -1:
            AT_API_RecvNotify(id, t->mUserArg, -11);
            break;
        default:
            return 0;
        }
    }
    if (t->mRecvCount == 0 && (t->mFlags & 8) && !(t->mFlags & 0x20)) {
        AT_API_ASRCall(TCB_INDEX(t), t->m2D0, 3, 3);
        t->mFlags |= 0x20;
    }
    return 0;
}



s32 AT_TCP_FinNotify(Tcb* t) {
    s16 id = TCB_INDEX(t);

    while (t->mBusy) {
        t->mBusy = 0;
        AT_API_RecvNotify(id, t->mUserArg, -7);
    }
    if (t->mRecvCount == 0 && !(t->mFlags & 0x20)) {
        AT_API_ASRCall(TCB_INDEX(t), t->m2D0, 3, 3);
        t->mFlags |= 0x20;
    }
    return 0;
}
