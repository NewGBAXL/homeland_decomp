// main.dol 0x80007390-0x80007520: a pending master-server request (id plus a
// 16-bit value; src/shared/MsConnect.inc calls it Pending2007), with set,
// clear, write and read. The REL sources call these by their address names.
#include "game/main/mpsStream.h"

struct PendingRequest {
    /* 0x0 */ s32 mId;
    /* 0x4 */ u16 mValue;
};

// The source object's layout is unknown beyond these two fields.
struct PendingRequestSource {
    /* 0x00 */ u8 _00[0x10];
    /* 0x10 */ s32 mId;
    /* 0x14 */ u8 _14[0x2C - 0x14];
    /* 0x2C */ u16 mValue;
};

extern "C" {

void fn_80007390(PendingRequest* p, PendingRequestSource* src) {
    p->mId = src->mId;
    p->mValue = src->mValue;
}

void fn_800073A4(PendingRequest* p) {
    p->mId = -1;
    p->mValue = 0;
}

void fn_800073B8(PendingRequest* p, mpsStream* stream) {
    stream->WriteU32(p->mId);
    stream->WriteS16(p->mValue);
}

void fn_80007408(PendingRequest* p, mpsStream* stream) {
    stream->ReadU32((u32*)&p->mId);
    stream->ReadU16(&p->mValue);
}
}
