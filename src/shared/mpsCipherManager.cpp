// The network library's cipher manager: the session handshake and the
// packet encryption.
// NONMATCHING: draft. PacketChecksum (inlined in six functions): the original
// tests both loop counts with cmplwi x,0 + ble (an unsigned > 0 kept as is);
// `words >= 1` gets closest (cmplwi 1 + blt); > 0, != 0, 0 <, (int) casts and
// counted for-loops give beq or a different loop. Tricks and pragmas: no win.
// Also tried: u8/u16 counts (much worse), int counts, while (n-- > 0),
// rest >= 1, separate down-counting indices.
#define MPSCOMM_STATES_DECL_ONLY
#include "types.h"
#include "game/mtStream.h"
#include "game/NetMessage.h"

extern "C" {
void* memcpy(void* dst, const void* src, u32 n);
void* memset(void* dst, int c, u32 n);
void* memmove(void* dst, const void* src, u32 n);
u32 strlen(const char* s);
struct mtFILE {
    u8 unk0[0x50];
};
extern mtFILE __files[];
int fprintf(mtFILE* f, const char* format, ...);
void abort();
}
#define stderr (&__files[2])
static const u32 npos = (u32)-1;
static inline u32 max_size() { return (u32)-2; }

#pragma readonly_strings on

// The packets' checksum: the words, then the bytes into the first byte,
// folded to 16 bits, byte-swapped.
static inline u16 PacketChecksum(const u8* p, u32 n) {
    union {
        u32 w;
        u8 b[4];
    } sum;
    u32 words = n >> 2;
    sum.w = 0;
    u32 rest = n & 3;
    for (; words >= 1; words--) {
        sum.w ^= *(u32*)p;
        p += 4;
    }
    for (; rest > 0; rest--) {
        sum.b[0] ^= *p;
        p++;
    }
    union {
        u16 h;
        u8 b[2];
    } c;
    c.h = (sum.w >> 16) ^ (u16)sum.w;
    u8 t = c.b[0];
    c.b[0] = c.b[1];
    c.b[1] = t;
    return c.h;
}

static inline u32 Round8(u32 n) {
    if (n & 7) {
        n = ((n >> 3) + 1) * 8;
    }
    return n;
}

mpsCipherManager::mpsCipherManager() {
    mKey = 0;
    mSendKey = 0;
    mRecvKey = 0;
    mBuffer = 0;
    mBufferSize = 0;
    mKeyBuffer = 0;
    mKeyBuffer2 = 0;
    mKeyBufferSize = 0;
    mSendSeq = 0;
    mRekeyPending = 0;
    mRecvSeq = 0;
}

mpsCipherManager::~mpsCipherManager() {
    if (mBuffer) {
        mtHeapFree(mBuffer);
        mBuffer = 0;
    }
    if (mKeyBuffer) {
        mtHeapFree(mKeyBuffer);
        mKeyBuffer = 0;
    }
    if (mKeyBuffer2) {
        mtHeapFree(mKeyBuffer2);
        mKeyBuffer2 = 0;
    }
}

void mpsCipherManager::Reserve(u16 sendLength, u16 recvLength, u32 blockLength) {
    u32 keys = 0xA + sendLength + recvLength;
    keys = Round8(keys);
    u32 block = blockLength + 8;
    block = Round8(block);
    mtHeapReserve(keys >= block ? keys : block);
    mtHeapReserve(sendLength >= recvLength ? sendLength : recvLength);
    mtHeapReserve(sendLength >= recvLength ? sendLength : recvLength);
}

u8 mpsCipherManager::Setup(mtCipherModule* key, mtCipherModule* sendKey, mtCipherModule* recvKey, u16 sendLength, u16 recvLength, u32 blockLength) {
    u32 keys = 0xA + sendLength + recvLength;
    keys = Round8(keys);
    u32 block = blockLength + 8;
    block = Round8(block);
    mBufferSize = keys >= block ? keys : block;
    mBuffer = (u8*)mtHeapAlloc(mBufferSize);
    mKeyBufferSize = sendLength >= recvLength ? sendLength : recvLength;
    mKeyBuffer = (u8*)mtHeapAlloc(mKeyBufferSize);
    mKeyBuffer2 = (u8*)mtHeapAlloc(mKeyBufferSize);
    if (!mBuffer || !mKeyBuffer || !mKeyBuffer2) {
        return 0;
    }
    mKey = key;
    mSendKey = sendKey;
    mRecvKey = recvKey;
    return 1;
}

#pragma push
#pragma opt_common_subs off
u8 mpsCipherManager::MakeHello(u8* out, u32* outSize) {
    u16 keyLength = mKeyBufferSize;
    mSendKey->GetKey(mKeyBuffer, &keyLength);
    if (keyLength == 0) {
        return 0;
    }
    u8* p = mBuffer;
    u32 total = keyLength + 8;
    *(u16*)(p + 2) = keyLength;
    u8* q = p + 4;
    memcpy(q, mKeyBuffer, keyLength);
    if (mSendSeq == 0) {
        mSendSeq = 1;
    }
    *(u32*)(q + keyLength) = mSendSeq;
    *(u16*)mBuffer = PacketChecksum(mBuffer + 2, total - 2);
    return mKey->Encrypt(mBuffer, total, out, outSize);
}
#pragma pop

#pragma push
#pragma opt_common_subs off
u8 mpsCipherManager::Accept(const u8* in, u32 size, u8* out, u32* outSize) {
    u32 n = mBufferSize;
    if (!mKey->Decrypt(in, size, mBuffer, &n)) {
        return 0;
    }
    u8* p = mBuffer;
    if (n < 2) {
        return 0;
    }
    if (n - 2 < 2) {
        return 0;
    }
    u16 length = *(u16*)(p + 2);
    u8* q = p + 4;
    u32 rest = n - 4;
    if (rest < length) {
        return 0;
    }
    if (*(u16*)p != PacketChecksum(p + 2, length + 6)) {
        return 0;
    }
    if (mKeyBufferSize < length) {
        return 0;
    }
    memcpy(mKeyBuffer, q, length);
    if (!mRecvKey->SetKey(mKeyBuffer, length) || rest - length < 4) {
        return 0;
    }
    mRecvSeq = *(u32*)(q + length);
    mRecvSeq--;
    u16 keyLength = mKeyBufferSize;
    mSendKey->GetKey(mKeyBuffer2, &keyLength);
    p = mBuffer;
    *(u16*)(p + 2) = length;
    q = p + 4;
    u32 total = length + keyLength + 0xA;
    memcpy(q, mKeyBuffer, length);
    q += length;
    *(u16*)q = keyLength;
    q += 2;
    memcpy(q, mKeyBuffer2, keyLength);
    if (mSendSeq == 0) {
        mSendSeq = 1;
    }
    *(u32*)(q + keyLength) = mSendSeq;
    *(u16*)mBuffer = PacketChecksum(mBuffer + 2, total - 2);
    return mKey->Encrypt(mBuffer, total, out, outSize);
}
#pragma pop

#pragma push
#pragma opt_common_subs off
u8 mpsCipherManager::Respond(const u8* in, u32 size, u8* out, u32* outSize) {
    u32 n = mBufferSize;
    if (!mKey->Decrypt(in, size, mBuffer, &n)) {
        return 0;
    }
    u8* p = mBuffer;
    if (n < 2) {
        return 0;
    }
    u16 checksum = *(u16*)p;
    if (n - 2 < 2) {
        return 0;
    }
    u16 length = *(u16*)(p + 2);
    u32 rest = n - 4;
    u8* q = p + 4;
    if (rest < length) {
        return 0;
    }
    u8* echo = q;
    q += length;
    rest -= length;
    u16 keyLength = mKeyBufferSize;
    mSendKey->GetKey(mKeyBuffer, &keyLength);
    if (length != keyLength) {
        return 0;
    }
    u8* key = mKeyBuffer;
    for (int i = 0; i < length; i++) {
        if (*echo++ != *key++) {
            return 0;
        }
    }
    if (rest < 2) {
        return 0;
    }
    u16 length2 = *(u16*)q;
    rest -= 2;
    q += 2;
    if (rest < length2) {
        return 0;
    }
    if (checksum != PacketChecksum(mBuffer + 2, length + 8 + length2)) {
        return 0;
    }
    if (mKeyBufferSize < length2) {
        return 0;
    }
    memcpy(mKeyBuffer, q, length2);
    if (!mRecvKey->SetKey(mKeyBuffer, length2) || rest - length2 < 2) {
        return 0;
    }
    u32 total = length2 + 4;
    mRecvSeq = *(u32*)(q + length2);
    mRecvSeq--;
    p = mBuffer;
    *(u16*)(p + 2) = length2;
    memcpy(p + 4, mKeyBuffer, length2);
    *(u16*)mBuffer = PacketChecksum(mBuffer + 2, total - 2);
    return mKey->Encrypt(mBuffer, total, out, outSize);
}
#pragma pop

u8 mpsCipherManager::CheckEcho(const u8* in, u32 size) {
    u32 n = mBufferSize;
    if (!mKey->Decrypt(in, size, mBuffer, &n)) {
        return 0;
    }
    u8* p = mBuffer;
    if (n < 2) {
        return 0;
    }
    if (n - 2 < 2) {
        return 0;
    }
    u16 length = *(u16*)(p + 2);
    if (n - 4 < length) {
        return 0;
    }
    if (*(u16*)p != PacketChecksum(p + 2, length + 2)) {
        return 0;
    }
    u8* echo = p + 4;
    u16 keyLength = mKeyBufferSize;
    mSendKey->GetKey(mKeyBuffer, &keyLength);
    if (length != keyLength) {
        return 0;
    }
    u8* key = mKeyBuffer;
    for (int i = 0; i < length; i++) {
        if (*echo++ != *key++) {
            return 0;
        }
    }
    return 1;
}

#pragma push
#pragma opt_common_subs off
u8 mpsCipherManager::Encrypt(const u8* in, u32 size, u8* out, u32* outSize) {
    u32 total = size + 8;
    u8* p = mBuffer;
    *(u32*)(p + 2) = mSendSeq;
    if (mSendSeq < 0x80000000) {
        mSendSeq++;
    } else {
        mSendSeq++;
        mRekeyPending = 1;
    }
    *(u16*)(p + 6) = size;
    memcpy(p + 8, in, size);
    *(u16*)mBuffer = PacketChecksum(mBuffer + 2, size + 6);
    return mSendKey->Encrypt(mBuffer, total, out, outSize);
}
#pragma pop

u8 mpsCipherManager::Decrypt(const u8* in, u32 size, u8* out, u32* outSize) {
    u32 n = mBufferSize;
    u8 ok = mRecvKey->Decrypt(in, size, mBuffer, &n);
    if (ok) {
        if (n < 8) {
            return 0;
        }
        u8* p = mBuffer;
        u16 length = *(u16*)(p + 6);
        u16 checksum = *(u16*)p;
        u32 seq = *(u32*)(p + 2);
        if (n - 8 < length) {
            return 0;
        }
        if (checksum != PacketChecksum(p + 2, length + 6)) {
            return 0;
        }
        if (seq <= mRecvSeq) {
            return 0;
        }
        mRecvSeq = seq;
        if (*outSize < length) {
            return 0;
        }
        *outSize = length;
        if (length) {
            memcpy(out, p + 8, length);
        }
    }
    return ok;
}

