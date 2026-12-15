// main.dol 0x80005C5C-0x80005D38. Two constant getters called once from the
// game init (mode_loop.cpp), which stores the first result in .sbss. Their
// meaning is unknown, so they keep their address names.

extern "C" int fn_80005C5C() {
    return 0x3C0F;
}

extern "C" int fn_80005C64() {
    return 0;
}
