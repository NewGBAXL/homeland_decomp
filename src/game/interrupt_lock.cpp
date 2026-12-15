// main.dol 0x8001B364-0x8001B4AC: a nesting interrupt lock. The first Lock
// disables interrupts and the matching last Unlock restores them. The names
// are guesses; the functions keep their address names.

extern "C" int OSDisableInterrupts(void);
extern "C" int OSRestoreInterrupts(int level);

static bool sInterruptsWereEnabled;
u32 gInterruptLockDepth; // also reset by system_init.cpp

extern "C" void fn_8001B364() {
    if (gInterruptLockDepth++ == 0) {
        sInterruptsWereEnabled = OSDisableInterrupts();
    }
}

extern "C" void fn_8001B3A4() {
    if (gInterruptLockDepth != 0) {
        if (--gInterruptLockDepth == 0) {
            OSRestoreInterrupts(sInterruptsWereEnabled);
        }
    }
}
