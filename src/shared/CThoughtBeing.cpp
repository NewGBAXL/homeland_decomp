// A creature that notices the players (alone and client): it tells the
// server when either player comes within reach, and waits five frames
// after one leaves before reporting it again. Names are placeholders.
#include "game/CCreature.h"
#include "game/NetMsg.h"

f32 ReachDistance(CCreature* a, CCreature* b);
extern CCreature* gLocalPlayer;
extern CCreature* gSubPlayer; // the second local player (placeholder)

// Tells the server that a player came within reach of the creature. The
// IDs are declared before they are read (player's first) to match the
// original's register choice and load order.
static inline void SendNear(CCreature* self, CCreature* player) {
    u16 id;
    u16 playerId;
    playerId = player->mId;
    id = self->mId;
    if (NetMsgBegin(0x162)) {
        NetMsgWriteU16(id);
        NetMsgWriteU16(playerId);
        NetMsgEnd();
    }
}

class CThoughtBeing : public CCreature {
public:
    CThoughtBeing(u16 id, int a, int b, int c, int d);
    virtual ~CThoughtBeing();
    virtual bool V60();
    virtual int VD0();
    virtual void VDC();

    /* 0x3B8 */ s8 mNear[2];     // each player within reach
    /* 0x3BA */ u8 mCooldown[2]; // frames before a player can be reported again
};

CThoughtBeing::CThoughtBeing(u16 id, int a, int b, int c, int d) : CCreature(id, 0x4100, a, b, c, d, 999, 0) {
    mModel = new AppearanceCNpc(this);
    InitModel(unk2, 0);
    for (int i = 0; i < 2; i++) {
        mNear[i] = 0;
        mCooldown[i] = 0;
    }
}

void CThoughtBeing::VDC() {
    CCreature::VDC();
    CCreature* players[2] = {gLocalPlayer, gSubPlayer};
    for (int i = 0; i < 2; i++) {
        if (mCooldown[i] != 0) {
            mCooldown[i]--;
        }
        CCreature* player = players[i];
        if (ReachDistance(this, player) <= 0.0f) {
            if (!mNear[i]) {
                mNear[i] = 1;
                if (mCooldown[i] == 0) {
                    SendNear(this, player);
                }
            }
        } else if (mNear[i]) {
            mNear[i] = 0;
            mCooldown[i] = 5;
        }
    }
    UpdateModel();
}

CThoughtBeing::~CThoughtBeing() {}

int CThoughtBeing::VD0() {
    return 0;
}

bool CThoughtBeing::V60() {
    return 0;
}
