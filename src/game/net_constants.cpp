// main.dol 0x800214A8-0x800215D0: network constants and two small lookups.
// The RELs read the host name and the two cipher keys (see docs/NETWORK.md);
// src/client/CNetStartupTask.cpp refers to the keys by these lbl_ names.

extern "C" {
extern u8 lbl_804D6D59; // set to 2 by the game init (mode_loop.cpp), so the retail game sends 6
int fn_800214A8(int code);
int fn_800214EC();
}

// Master server host name, in a fixed 0x100-byte buffer.
extern const char lbl_800E2D10[0x100] = "njzbnpup.chunsoft.co.jp";
extern const char lbl_800E2E10[] = "abcdefgh";
extern const char lbl_800E2E1C[] = "abcdefgh";

struct CodeMap {
    int code;
    int value;
};

// Master-server result code -> network error (shown as 20000 + error). The
// meanings are from the error texts (src/shared/ErrorTexts.inc):
//   0x01 request failed (21049)          0x0B can't become a god: check the
//   0x02 server maintenance (21052)           router/firewall (21042)
//   0x03 no such account (21034)         0x0C this Homeland is stopped (21040)
//   0x04 accounts full (21035)           0x0D the Homeland you were in is gone
//   0x06 service not started yet (21053)      (21041)
//   0x07 publishing failed: destroy and  0x0E updated an unpublished Homeland
//        create again (21036)                 (21043)
//   0x08 publishing failed: check the    0x0F updated an unpublished lobby
//        router/firewall (21037)              (21044)
//   0x09 as 0x07 (21038)                 0x10 destroyed an unpublished Homeland
//   0x0A publishing failed: wait an           (21045)
//        hour after destroying (21039)   0x11 destroyed a published one (21046)
//   0x12 no matching server (21047)      0x16 wait for the beta test (21048)
// Anything else is "unknown matching-server error" (21054).
static const CodeMap sCodeMap[19] = {
    {0x00, 0x000}, {0x01, 0x419}, {0x02, 0x41C}, {0x03, 0x40A}, {0x04, 0x40B},
    {0x06, 0x41D}, {0x07, 0x40C}, {0x08, 0x40D}, {0x09, 0x40E}, {0x0A, 0x40F},
    {0x0B, 0x412}, {0x0C, 0x410}, {0x0D, 0x411}, {0x0E, 0x413}, {0x0F, 0x414},
    {0x10, 0x415}, {0x11, 0x416}, {0x12, 0x417}, {0x16, 0x418},
};

// Maps a master-server result code to its network error (0x41E if it is not
// in the table). Callers: client unk_089E14, server unk_0706EC, MsConnect.
int fn_800214A8(int code) {
    for (int i = 0; i < 19; i++) {
        if (sCodeMap[i].code == code) {
            return sCodeMap[i].value;
        }
    }
    return 0x41E;
}

// The version byte sent with login, world registration and search: 6 for
// the retail game, 2 otherwise (a test disc, per HomeLandServer).
int fn_800214EC() {
    return lbl_804D6D59 != 2 ? 2 : 6;
}
