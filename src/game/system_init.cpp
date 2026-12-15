// main.dol 0x8001AD78-0x8001AEA8: early system setup. Resets the interrupt
// lock depth (interrupt_lock.cpp), initializes the memory card library, calls
// fn_8001AEA8(2) and sets up the paired-single quantization registers GQR2-5
// for u8/u16/s8/s16 fast casts (the SDK's OSInitFastCast). The function keeps
// its address name until its caller is known.

extern "C" {
void CARDInit(void);
void fn_8001AEA8(int arg);
extern u32 gInterruptLockDepth;

int fn_8001AD78() {
    gInterruptLockDepth = 0;
    CARDInit();
    fn_8001AEA8(2);
    asm {
        li r3, 4
        oris r3, r3, 4
        mtspr GQR2, r3
        li r3, 5
        oris r3, r3, 5
        mtspr GQR3, r3
        li r3, 6
        oris r3, r3, 6
        mtspr GQR4, r3
        li r3, 7
        oris r3, r3, 7
        mtspr GQR5, r3
    }
    return 0;
}
}
