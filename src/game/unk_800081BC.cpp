// main.dol 0x800081BC-0x800082B4. Two helpers for a 0x80-byte settings block
// (settings_block.cpp embeds one at offset 0 and serializes all 0x80 bytes). The
// server REL resets one with fn_800081BC (SModeStateServerWorldCreate) and
// reads fn_800081DC on the global copy at 0x8017C690 (SModeGame).

struct UnkSettings800081BC {
    u16 m00;
    u8 m02;
    u8 _03[0x13 - 0x03];
    u8 m13;
    u8 _14[0x78 - 0x14];
    s32 m78;
    u8 m7C;
    u8 _7D[0x80 - 0x7D];
};

extern "C" void fn_800081BC(UnkSettings800081BC* s) {
    s->m00 = 5000;
    s->m02 = 0;
    s->m13 = 0;
    s->m78 = 0;
    s->m7C = 0;
}

extern "C" s32 fn_800081DC(UnkSettings800081BC* s) {
    return s->m78 * 18000;
}
