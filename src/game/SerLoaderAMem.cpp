// main.dol 0x8001A1A4-0x8001A354: SerLoaderAMem, a buffered loader whose
// buffer is filled from ARAM.
#include "game/main/SerLoader.h"

// AMemManager.cpp.
class AMemManager {
public:
    static int Load(void* dst, u32 aramAddr, u32 size);
};

SerLoaderAMem::SerLoaderAMem(u32 aramAddr, u32 size, void* buffer, u32 arg) : SerLoaderBuffered(size, arg) {
    if (buffer == 0) {
        while (true) {}
    }
    AMemManager::Load(buffer, aramAddr, size);
    mBuffer = (u8*)buffer;
}

SerLoaderAMem::~SerLoaderAMem() {}
