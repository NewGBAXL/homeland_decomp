// main.dol 0x80022FAC-0x800231B0: thin wrappers over the SDK's DVD library
// (reads go at priority 2). Names are guesses.

struct DVDFileInfo;
struct DVDCommandBlock;
struct DVDDiskID;
typedef void (*DVDCallback)(s32 result, DVDFileInfo* fileInfo);

extern "C" {
void DVDInit(void);
int DVDOpen(const char* fileName, DVDFileInfo* fileInfo);
int DVDClose(DVDFileInfo* fileInfo);
int DVDReadAsyncPrio(DVDFileInfo* fileInfo, void* addr, s32 length, s32 offset, DVDCallback callback, s32 prio);
s32 DVDGetCommandBlockStatus(const DVDCommandBlock* block);
int DVDCancelAll(void);
s32 DVDGetDriveStatus(void);
int DVDCheckDisk(void);
DVDDiskID* DVDGetCurrentDiskID(void);
}

void DiscInit() {
    DVDInit();
}

int DiscOpen(const char* fileName, DVDFileInfo* fileInfo) {
    return DVDOpen(fileName, fileInfo);
}

int DiscClose(DVDFileInfo* fileInfo) {
    return DVDClose(fileInfo);
}

u32 DiscGetLength(DVDFileInfo* fileInfo) {
    return *(u32*)((u8*)fileInfo + 0x34);
}

int DiscReadAsync(DVDFileInfo* fileInfo, void* addr, s32 length, s32 offset, DVDCallback callback) {
    return DVDReadAsyncPrio(fileInfo, addr, length, offset, callback, 2);
}

s32 DiscGetStatus(const DVDCommandBlock* block) {
    return DVDGetCommandBlockStatus(block);
}

int DiscCancelAll() {
    return DVDCancelAll();
}

s32 DiscGetDriveStatus() {
    return DVDGetDriveStatus();
}

u8 DiscCheck() {
    return DVDCheckDisk() != 0;
}

DVDDiskID* DiscGetID() {
    return DVDGetCurrentDiskID();
}
