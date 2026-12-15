// main.dol 0x800255B4-0x800265A4: the memory card driver. One operation at a
// time (mount, create, write, read, format, error report) runs as a state
// machine in lbl_804D79BC; each step function runs it as far as it can
// without waiting and returns -1 while busy, else the CARD result. Also the
// save file's checksum and the system area's icon and banner. Names are
// guesses; the functions and globals other code uses keep their fn_/lbl_
// names.
// NONMATCHING: fn_80025928 only swaps r30/r31: the frontend CSEs
// &sFileInfo.fileNo at the top of the function (so it is coloured after the
// hoisted jump table address); the original's was hoisted later.
#include "game/main/mpsStream.h"

// From the SDK's dolphin/card.h.
struct CARDFileInfo {
    /* 0x00 */ s32 chan;
    /* 0x04 */ s32 fileNo;
    /* 0x08 */ s32 offset;
    /* 0x0C */ s32 length;
    /* 0x10 */ u16 iBlock;
    /* 0x12 */ u16 __padding;
};

struct CARDStat {
    /* 0x00 */ char fileName[32];
    /* 0x20 */ u32 length;
    /* 0x24 */ u32 time;
    /* 0x28 */ u8 gameName[4];
    /* 0x2C */ u8 company[2];
    /* 0x2E */ u8 bannerFormat;
    /* 0x2F */ u8 __padding;
    /* 0x30 */ u32 iconAddr;
    /* 0x34 */ u16 iconFormat;
    /* 0x36 */ u16 iconSpeed;
    /* 0x38 */ u32 commentAddr;
    /* 0x3C */ u8 _3C[0x6C - 0x3C];
};

typedef void (*CARDCallback)(s32 chan, s32 result);

#define CARD_RESULT_READY 0
#define CARD_RESULT_BUSY -1
#define CARD_RESULT_WRONGDEVICE -2
#define CARD_RESULT_BROKEN -6

#define CARD_STAT_ICON_NONE 0
#define CARD_STAT_ICON_C8 2
#define CARD_STAT_ICON_MASK 3
#define CARD_STAT_BANNER_C8 2
#define CARD_STAT_BANNER_MASK 3
#define CARD_STAT_ANIM_BOUNCE 4
#define CARD_STAT_ANIM_MASK 4
#define CARD_STAT_SPEED_END 0
#define CARD_STAT_SPEED_SLOW 3
#define CARD_STAT_SPEED_MASK 3

#define CARDSetBannerFormat(stat, f) \
    ((stat)->bannerFormat = (u8)(((stat)->bannerFormat & ~CARD_STAT_BANNER_MASK) | (f)))
#define CARDSetIconAddress(stat, addr) ((stat)->iconAddr = (u32)(addr))
#define CARDSetIconAnim(stat, f) \
    ((stat)->bannerFormat = (u8)(((stat)->bannerFormat & ~CARD_STAT_ANIM_MASK) | (f)))
#define CARDSetIconFormat(stat, n, f) \
    ((stat)->iconFormat = (u16)(((stat)->iconFormat & ~(CARD_STAT_ICON_MASK << (2 * (n)))) | ((f) << (2 * (n)))))
#define CARDSetIconSpeed(stat, n, f) \
    ((stat)->iconSpeed = (u16)(((stat)->iconSpeed & ~(CARD_STAT_SPEED_MASK << (2 * (n)))) | ((f) << (2 * (n)))))
#define CARDSetCommentAddress(stat, addr) ((stat)->commentAddr = (u32)(addr))

extern "C" {
char* strcpy(char* dst, const char* src);
char* strncpy(char* dst, const char* src, unsigned long n);
int strcmp(const char* a, const char* b);
int strncmp(const char* a, const char* b, unsigned long n);
unsigned long strlen(const char* s);
void* memcpy(void* dst, const void* src, unsigned long n);

s32 CARDProbeEx(s32 chan, s32* memSize, s32* sectorSize);
s32 CARDMountAsync(s32 chan, void* workArea, CARDCallback detachCallback, CARDCallback attachCallback);
s32 CARDCheckAsync(s32 chan, CARDCallback callback);
s32 CARDGetSerialNo(s32 chan, u64* serialNo);
s32 CARDFreeBlocks(s32 chan, s32* bytesNotUsed, s32* filesNotUsed);
s32 CARDUnmount(s32 chan);
s32 CARDGetStatus(s32 chan, s32 fileNo, CARDStat* stat);
s32 CARDSetStatusAsync(s32 chan, s32 fileNo, CARDStat* stat, CARDCallback callback);
s32 CARDGetSectorSize(s32 chan, u32* size);
s32 CARDCreateAsync(s32 chan, const char* fileName, u32 size, CARDFileInfo* fileInfo, CARDCallback callback);
s32 CARDOpen(s32 chan, const char* fileName, CARDFileInfo* fileInfo);
s32 CARDFastOpen(s32 chan, s32 fileNo, CARDFileInfo* fileInfo);
s32 CARDClose(CARDFileInfo* fileInfo);
s32 CARDSetAttributesAsync(s32 chan, s32 fileNo, u8 attr, CARDCallback callback);
s32 CARDGetAttributes(s32 chan, s32 fileNo, u8* attr);
s32 CARDWriteAsync(CARDFileInfo* fileInfo, const void* addr, s32 length, s32 offset, CARDCallback callback);
s32 CARDReadAsync(CARDFileInfo* fileInfo, void* addr, s32 length, s32 offset, CARDCallback callback);
s32 CARDFormatAsync(s32 chan, CARDCallback callback);
s32 CARDGetResultCode(s32 chan);

typedef void (*MessageCallback)(void* arg);
// The system message box (system_message_box.cpp).
void fn_8000D6F4(const char* text, int priority, void* arg, MessageCallback cb);
void fn_8000D730(const char* text, int priority, s16 timer, void* arg, MessageCallback cb);
void fn_8000D984(int priority, u8 runCallback);
// disc_system.cpp: whether a file belongs to this game.
u8 fn_80023E78(const u8* company, const u8* gameName);
// Save data (save_buffer.cpp, play_time.cpp).
void fn_80028358(mpsStream* s);
void fn_8002835C(mpsStream* s);
void fn_80028360(mpsStream* s);
void fn_80028364(mpsStream* s);
// textures_2d.cpp.
void fn_8002EDD4(void* pal);
// Whether a file is one of ours (REL-side helper in main.dol).
int NETCFGIsConfigFile(u8 attr, CARDStat* stat);

// The error messages (unk_800215D0's .sdata2).
extern const char* const lbl_804D95F0;
extern const char* const lbl_804D9604;
extern const char* const lbl_804D9614;
extern const char* const lbl_804D961C;
extern const char* const lbl_804D9620;
extern const char* const lbl_804D9624;
extern const char* const lbl_804D9628;
extern const char* const lbl_804D962C;
extern const char* const lbl_804D9634;
extern const char* const lbl_804D9640;

extern u8 lbl_800F9CC0[]; // the icon TPL
extern u8 lbl_800FB500[]; // the banner TPL
extern const u8 lbl_800F4340[0x10];

s32 fn_80025834(const char* fileName);
s32 fn_80025EB8(u8 async, s32 result);
void fn_80025EA4(s32 chan, s32 result);
void fn_80026020();
void fn_800262A4(void* arg);
void fn_80026414(u8* data, u32 size);
u32 fn_80026484(const u8* data, u32 size);
}

void SaveClear();

// The card work area: CARDMount DMAs the card's directory and block tables
// into it, so it must be 32-byte aligned (the original is only by placement).
static u8 sWorkArea[0xA000] __attribute__((aligned(32)));
static char sFileName[0x20];
static CARDFileInfo sFileInfo;
static CARDStat sStat;

extern "C" {
s32 lbl_804D79B8; // the channel
s32 lbl_804D79BC; // the state
s32 lbl_804D79C0; // the file number
u64 lbl_804D79C8; // the card's serial number
void* lbl_804D79D0; // the banner
void* lbl_804D79D4; // the icon
s32 lbl_804D79D8; // the last asynchronous result
s8 lbl_804D79DC;
s8 lbl_804D79DD;
s32 lbl_804D79E0; // free bytes
s32 lbl_804D79E4; // free files
u8* lbl_804D79E8; // the buffer
s32 lbl_804D79EC; // the offset
s32 lbl_804D79F0; // the length
s8 lbl_804D79F4;  // the system area changed
}

extern "C" void fn_800255B4() {
    lbl_804D79B8 = -1;
    SaveClear();
    lbl_804D79D0 = lbl_800FB500;
    lbl_804D79D4 = lbl_800F9CC0;
    fn_8002EDD4(lbl_804D79D0);
    fn_8002EDD4(lbl_804D79D4);
    lbl_804D79DC = 0;
    lbl_804D79C0 = -1;
    lbl_804D79E0 = -1;
    lbl_804D79E4 = -1;
    lbl_804D79F4 = 0;
    lbl_804D79DD = 0;
}

extern "C" u8 fn_80025620(s32 chan) {
    return CARDProbeEx(chan, 0, 0) == 0;
}

extern "C" void fn_80025650(s32 chan) {
    lbl_804D79B8 = chan;
    lbl_804D79BC = 9;
}

// Mounts the card.
extern "C" s32 fn_80025660() {
    s32 result = CARD_RESULT_BUSY;
    s32 r;
    s32 memSize;
    s32 sectorSize;
    do {
        switch (lbl_804D79BC) {
        case 9:
            r = CARDProbeEx(lbl_804D79B8, &memSize, &sectorSize);
            if (r == CARD_RESULT_BUSY) {
                break;
            }
            lbl_804D79BC++;
        case 10:
            result = fn_80025EB8(0, r);
            break;
        case 11:
            CARDMountAsync(lbl_804D79B8, sWorkArea, 0, 0);
            lbl_804D79BC++;
        case 12:
        {
            s32 r2 = fn_80025EB8(1, 0);
            result = r2;
            if (r2 == CARD_RESULT_BROKEN) {
                lbl_804D79BC++;
                result = 0;
            }
            break;
        }
        case 13:
            CARDCheckAsync(lbl_804D79B8, 0);
            lbl_804D79BC++;
        case 14:
            result = fn_80025EB8(1, 0);
            break;
        case 15:
            r = CARDGetSerialNo(lbl_804D79B8, &lbl_804D79C8);
            lbl_804D79BC++;
        case 16:
            result = fn_80025EB8(0, r);
            break;
        case 17:
            CARDFreeBlocks(lbl_804D79B8, &lbl_804D79E0, &lbl_804D79E4);
            lbl_804D79BC++;
        case 18:
            return 0;
        default:
            return -1;
        }
    } while (result == 0);
    return result;
}

extern "C" void fn_800257D8() {
    CARDUnmount(lbl_804D79B8);
}

extern "C" int fn_800257FC(s32 fileNo, CARDStat* stat) {
    return CARDGetStatus(lbl_804D79B8, fileNo, stat) == 0 ? 1 : 0;
}

// The number of this game's file named fileName (-1 if none).
extern "C" s32 fn_80025834(const char* fileName) {
    CARDStat stat;
    for (s32 i = 0; i < 127; i++) {
        if (CARDGetStatus(lbl_804D79B8, i, &stat) == 0 && fn_80023E78(stat.company, stat.gameName) &&
            strcmp(fileName, stat.fileName) == 0) {
            return i;
        }
    }
    return -1;
}

extern "C" void fn_800258C8(const char* fileName, s32 offset, s32 length, u8* buffer) {
    lbl_804D79BC = 19;
    strcpy(sFileName, fileName);
    lbl_804D79EC = offset;
    lbl_804D79F0 = length;
    lbl_804D79E8 = buffer;
}

// Creates the file and writes its system area.
extern "C" s32 fn_80025928() {
    s32 result;
    u32 sectorSize;
    do {
        switch (lbl_804D79BC) {
        case 19:
            result = CARDGetSectorSize(lbl_804D79B8, &sectorSize);
            if (result != 0) {
                break;
            }
            if (sectorSize != 0x2000) {
                result = CARD_RESULT_WRONGDEVICE;
                break;
            }
            CARDCreateAsync(lbl_804D79B8, sFileName, 0x3A000, &sFileInfo, 0);
            lbl_804D79BC++;
        case 20:
            result = fn_80025EB8(1, 0);
            break;
        case 21:
            result = CARDOpen(lbl_804D79B8, sFileName, &sFileInfo);
            if (result != 0) {
                break;
            }
            CARDSetAttributesAsync(lbl_804D79B8, sFileInfo.fileNo, 0xC, 0);
            lbl_804D79BC++;
            break;
        case 22:
            result = fn_80025EB8(1, 0);
            break;
        case 23:
            result = CARDGetStatus(lbl_804D79B8, sFileInfo.fileNo, &sStat);
            if (result != 0) {
                break;
            }
            lbl_804D79BC++;
        case 24:
            fn_80026414(lbl_804D79E8, 0x6000);
            CARDWriteAsync(&sFileInfo, lbl_804D79E8, lbl_804D79F0, lbl_804D79EC, 0);
            lbl_804D79BC++;
        case 25:
            result = fn_80025EB8(1, 0);
            break;
        case 26:
            fn_80026020();
            CARDSetStatusAsync(lbl_804D79B8, sFileInfo.fileNo, &sStat, 0);
            lbl_804D79BC++;
        case 27:
            result = fn_80025EB8(1, 0);
            break;
        case 28:
            CARDClose(&sFileInfo);
            lbl_804D79BC++;
        case 29:
            return 0;
        default:
            return -1;
        }
    } while (result == 0);
    return result;
}

extern "C" void fn_80025B28(const char* fileName, s32 offset, s32 length, u8* buffer) {
    lbl_804D79BC = 30;
    strcpy(sFileName, fileName);
    lbl_804D79EC = offset;
    lbl_804D79F0 = length;
    lbl_804D79E8 = buffer;
}

// Writes to the file.
extern "C" s32 fn_80025B88() {
    s32 result;
    do {
        switch (lbl_804D79BC) {
        case 30:
            result = CARDOpen(lbl_804D79B8, sFileName, &sFileInfo);
            if (result != 0) {
                break;
            }
            lbl_804D79BC++;
        case 31:
            result = fn_80025EB8(1, 0);
            break;
        case 32:
            CARDWriteAsync(&sFileInfo, lbl_804D79E8, lbl_804D79F0, lbl_804D79EC, 0);
            lbl_804D79BC++;
        case 33:
            result = fn_80025EB8(1, 0);
            break;
        case 34:
            CARDClose(&sFileInfo);
            return 0;
        default:
            return -1;
        }
    } while (result == 0);
    return result;
}

extern "C" void fn_80025C6C(const char* fileName, s32 offset, s32 length, u8* buffer) {
    lbl_804D79C0 = fn_80025834(fileName);
    lbl_804D79BC = 35;
    lbl_804D79EC = offset;
    lbl_804D79F0 = length;
    lbl_804D79E8 = buffer;
    lbl_804D79D8 = 0;
}

extern "C" void fn_80025CC8(u16 fileNo, s32 offset, s32 length, u8* buffer) {
    lbl_804D79C0 = fileNo;
    lbl_804D79BC = 35;
    lbl_804D79EC = offset;
    lbl_804D79F0 = length;
    lbl_804D79E8 = buffer;
}

// Reads from the file.
extern "C" s32 fn_80025CE8() {
    s32 result;
    do {
        switch (lbl_804D79BC) {
        case 35:
            result = CARDFastOpen(lbl_804D79B8, lbl_804D79C0, &sFileInfo);
            if (result != 0) {
                break;
            }
            lbl_804D79BC++;
        case 36:
            result = CARDGetStatus(lbl_804D79B8, sFileInfo.fileNo, &sStat);
            if (result != 0) {
                break;
            }
            lbl_804D79BC++;
        case 37:
            CARDReadAsync(&sFileInfo, lbl_804D79E8, lbl_804D79F0, lbl_804D79EC, 0);
            lbl_804D79BC++;
        case 38:
            result = fn_80025EB8(1, 0);
            break;
        case 39:
            CARDClose(&sFileInfo);
        case 40:
        default:
            return 0;
        }
    } while (result == 0);
    return result;
}

extern "C" void fn_80025DF0() {
    lbl_804D79BC = 41;
}

// Formats the card.
extern "C" s32 fn_80025DFC() {
    s32 result = CARD_RESULT_BUSY;
    do {
        switch (lbl_804D79BC) {
        case 41:
            result = CARDFormatAsync(lbl_804D79B8, fn_80025EA4);
            lbl_804D79BC++;
            break;
        case 42:
            break;
        case 43:
            lbl_804D79BC = 0;
            return 0;
        case 44:
            lbl_804D79BC = 0;
            return CARD_RESULT_BROKEN;
        default:
            return 0;
        }
    } while (result == 0);
    return result;
}

extern "C" void fn_80025EA4(s32 chan, s32 result) {
    lbl_804D79BC = result == 0 ? 43 : 44;
}

// The result of a step: with async, the result of the pending operation.
// Moves to the next state on success.
extern "C" s32 fn_80025EB8(u8 async, s32 result) {
    if (async == 1) {
        result = CARDGetResultCode(lbl_804D79B8);
    }
    if (result == 0) {
        lbl_804D79BC++;
    }
    return result;
}

// Whether there is room for a new file of the given size.
extern "C" int fn_80025F04(s32 bytes) {
    if (lbl_804D79E0 < bytes) {
        return 0;
    }
    return lbl_804D79E4 >= 1 ? 1 : 0;
}

struct TEXHeader {
    u16 height;
    u16 width;
    u32 format;
    void* data;
};

struct TEXDescriptor {
    TEXHeader* textureHeader;
    void* clutHeader;
};

struct TEXPalette {
    u32 versionNumber;
    u32 numDescriptors;
    TEXDescriptor* descriptorArray;
};

// The system area at the start of the save file.
struct SaveHeader {
    /* 0x0000 */ char mTitle[0x20];
    /* 0x0020 */ char mComment[0x20];
    /* 0x0040 */ u8 mIcon[0x1800];
    /* 0x1840 */ u8 mBanner[0x800];
    /* 0x2040 */ u8 _2040[0x5840 - 0x2040];
    /* 0x5840 */ u8 mVersion[0x10];
    /* 0x5850 */ char mComment2[0x20];
};

// Fills in the save file's system area: the titles, icon and banner.
extern "C" void fn_80025F34(const char* title, const char* comment, SaveHeader* data) {
    char buf[0x30];
    strncpy(data->mTitle, title, 0x1F);
    data->mTitle[0x1F] = 0;
    strcpy(buf, comment);
    lbl_804D79F4 = strncmp(data->mComment, buf, strlen(buf) + 1) != 0;
    strcpy(data->mComment, buf);
    strncpy(data->mComment2, data->mComment, 0x20);
    memcpy(data->mIcon, ((TEXPalette*)lbl_804D79D4)->descriptorArray->textureHeader->data, 0x1800);
    memcpy(data->mBanner, ((TEXPalette*)lbl_804D79D0)->descriptorArray->textureHeader->data, 0x800);
    memcpy(data->mVersion, lbl_800F4340, 0x10);
}

extern "C" void fn_80026020() {
    int i;
    CARDSetCommentAddress(&sStat, 0);
    CARDSetBannerFormat(&sStat, CARD_STAT_BANNER_C8);
    CARDSetIconAddress(&sStat, 0x40);
    CARDSetIconAnim(&sStat, CARD_STAT_ANIM_BOUNCE);
    for (i = 0; i < 1; i++) {
        CARDSetIconFormat(&sStat, i, CARD_STAT_ICON_C8);
        CARDSetIconSpeed(&sStat, i, CARD_STAT_SPEED_SLOW);
    }
    CARDSetIconFormat(&sStat, i, CARD_STAT_ICON_NONE);
    CARDSetIconSpeed(&sStat, i, CARD_STAT_SPEED_END);
}

extern "C" void fn_800260B8(s32 result) {
    lbl_804D79D8 = result;
    lbl_804D79BC = 53;
}

// Reports the result of an operation in the message box.
extern "C" s32 fn_800260C8(u8 saving) {
    s32 result = -1;
    u8 wait = 1;
    u8 failed = lbl_804D79DC != 0;
    const char* text;
    switch (lbl_804D79BC) {
    case 53:
        switch (lbl_804D79D8) {
        case -3:
            text = lbl_804D95F0;
            break;
        case -4:
            if (saving) {
                text = lbl_804D961C;
            } else {
                text = lbl_804D9620;
            }
            break;
        case -13:
        case -6:
            if (lbl_804D79DD) {
                lbl_804D79D8 = -4;
                text = lbl_804D961C;
            } else {
                text = lbl_804D9604;
            }
            break;
        case -5:
            text = lbl_804D9614;
            break;
        case -2:
            text = lbl_804D9624;
            break;
        case 0:
            if (failed && saving) {
                text = lbl_804D9634;
                wait = 0;
                break;
            }
            fn_8000D984(2, 1);
            lbl_804D79BC = 55;
            return 0;
        case -127:
            text = 0;
            result = -127;
            break;
        case -126:
            text = 0;
            result = -126;
            break;
        case -124:
            text = lbl_804D9640;
            break;
        default:
            if (saving) {
                text = lbl_804D9628;
            } else {
                text = lbl_804D962C;
            }
            break;
        }
        if (text) {
            if (wait) {
                fn_8000D6F4(text, 2, 0, fn_800262A4);
            } else {
                fn_8000D730(text, 2, 30, 0, fn_800262A4);
            }
        }
        lbl_804D79BC = 54;
        break;
    case 54:
        break;
    default:
        return 0;
    }
    return result;
}

extern "C" void fn_800262A4(void* arg) {
    lbl_804D79BC = 55;
}

// The first file that NETCFGIsConfigFile accepts (-1 if none).
extern "C" s32 fn_800262B0() {
    s32 result = -1;
    for (s32 i = 0; i < 127; i++) {
        CARDStat stat;
        u8 attr;
        CARDGetStatus(lbl_804D79B8, i, &stat);
        CARDGetAttributes(lbl_804D79B8, i, &attr);
        if (NETCFGIsConfigFile(attr, &stat)) {
            result = i;
            break;
        }
    }
    return result;
}

extern "C" void fn_80026330(mpsStream* s) {
    fn_80028358(s);
}

extern "C" void fn_80026350(mpsStream* s) {
    s->WriteU32(s->mCur - s->mBegin);
    fn_8002835C(s);
}

extern "C" void fn_80026390(mpsStream* s) {
    fn_80028360(s);
}

extern "C" u8 fn_800263B0(mpsStream* s) {
    u32 size = s->mCur - s->mBegin;
    u32 stored;
    s->ReadU32(&stored);
    if (stored != size) {
        return 0;
    }
    fn_80028364(s);
    return 1;
}

// Stores the checksum in the last two bytes of data.
extern "C" void fn_80026414(u8* data, u32 size) {
    u8* end = data + size;
    end[-2] = 0;
    end[-1] = 0;
    u32 sum = fn_80026484(data, size);
    end[-2] = sum >> 8;
    end[-1] = sum;
}

extern "C" u8 fn_80026458(const u8* data, u32 size) {
    return (u16)fn_80026484(data, size) == 0;
}

// A 16-bit CRC (polynomial 0x1021).
extern "C" u32 fn_80026484(const u8* data, u32 size) {
    u32 crc = 0;
    for (u32 i = 0; i < size; i++) {
        crc |= *data++;
        for (s8 bit = 0; bit < 8; bit++) {
            crc <<= 1;
            if (crc & 0x1000000) {
                crc ^= 0x102100;
            }
        }
    }
    return (crc >> 8) & 0xFFFF;
}
