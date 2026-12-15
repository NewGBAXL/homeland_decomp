#ifndef GAME_MAIN_PAD_H
#define GAME_MAIN_PAD_H

// The controllers as main.dol's own code sees them (pad.cpp and
// neighbours). The REL code's copy of these helpers is in
// include/game/StateCCP.h; the address names are kept for it.

// Controller button state (0x28 bytes per port).
struct PadStatus {
    /* 0x00 */ u8 unk0[2];
    /* 0x02 */ s8 mStickX;
    /* 0x03 */ s8 mStickY;
    /* 0x04 */ u8 unk4[8];
    /* 0x0C */ u32 mPressed; // went down this frame
    /* 0x10 */ u32 mButtons; // held
    /* 0x14 */ u32 mRepeat;  // auto-repeating
    /* 0x18 */ u8 unk18[0x10];
};

// A player's controller.
struct PlayerPad {
    /* 0x0 */ u8 mPort;
    /* 0x1 */ u8 unk1[7];
};

extern "C" {
extern PadStatus lbl_8030A138[];
extern PadStatus lbl_8030A1E8; // all zero, for an unusable pad
u8 fn_80022DE0(PlayerPad* pad); // pad usable
void fn_80029D18(int sound);    // plays a system sound
}

inline u8 PadCancelHeld(PlayerPad* pad) {
    return fn_80022DE0(pad) ? (lbl_8030A138[pad->mPort].mButtons >> 9) & 1 : 0;
}

inline u8 PadConfirmHeld(PlayerPad* pad) {
    return fn_80022DE0(pad) ? (lbl_8030A138[pad->mPort].mButtons >> 8) & 1 : 0;
}

// The pad's state, or an empty one when it is unusable.
inline PadStatus* PadGetStatus(PlayerPad* pad) {
    return fn_80022DE0(pad) ? &lbl_8030A138[pad->mPort] : &lbl_8030A1E8;
}

// Whether any of the buttons in mask is held.
inline u8 PadButtonsHeld(PlayerPad* pad, u32 mask) {
    return fn_80022DE0(pad) ? (mask & lbl_8030A138[pad->mPort].mButtons) != 0 : 0;
}

// Whether any of the buttons in mask was pressed this frame.
inline u8 PadButtonsPressed(PlayerPad* pad, u32 mask) {
    return fn_80022DE0(pad) ? (mask & lbl_8030A138[pad->mPort].mPressed) != 0 : 0;
}

#endif
