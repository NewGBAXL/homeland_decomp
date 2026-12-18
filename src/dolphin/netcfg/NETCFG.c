/* Dolphin SDK NETCFG, the network settings library ("<< Dolphin SDK - NETCFG
 * release build: Aug  2 2004 09:58:44 (0x2301) >>"). No public source:
 * written from the asm. The game reads the "__NETCONFIG.INF" memory card file
 * itself and hands it to NETCFGSetConfigData, which picks the newer of the file's two
 * copies whose MD5 digest checks out. The getters are in NETCFGBba.c, the
 * digest, descrambling and file check in NETCFGEtc.c. The names are
 * descriptive (the library has no public header). */
#include <string.h>

#include <dolphin/os.h>
#include <dolphin/netcfg/netcfg.h>

const char* __NETCFGVersion = "<< Dolphin SDK - NETCFG\trelease build: Aug  2 2004 09:58:44 (0x2301) >>";

static NETCFGWork Work;
BOOL __NETCFGInitialized;
NETCFGWork* __NETCFGWork;

void NETCFGInit(void) {
    if (!__NETCFGInitialized) {
        memset(&Work, 0, sizeof(NETCFGWork));
        __NETCFGWork = &Work;
        __NETCFGInitialized = TRUE;
    }
    OSRegisterVersion(__NETCFGVersion);
}

s32 NETCFGSetConfigData(const u8* file) {
    /* The digest covers the card header, the copy's data and the first copy's
     * header start, read into these consecutive buffers (the stack keeps them
     * in reverse declaration order). */
    BOOL ok[2];
    u8 unused[0x200];
    u8 headerB[0x20];
    u8 headerA[0x20];
    u8 body[NETCFG_DATA_SIZE];
    u64 card[NETCFG_CARD_HEADER_SIZE / sizeof(u64)];
    NETCFGHeader* header[2];
    NETCFGData* data[2];
    s32 i;
    s32 sel;

    if (__NETCFGWork == NULL) {
        return NETCFG_RESULT_NOT_INIT;
    }

    memcpy(card, file, NETCFG_CARD_HEADER_SIZE);
    header[0] = (NETCFGHeader*)(file + 0x2000);
    data[0] = (NETCFGData*)(file + 0x2200);
    header[1] = (NETCFGHeader*)(file + 0x4000);
    data[1] = (NETCFGData*)(file + 0x4200);
    for (i = 0; i < 2; i++) {
        memcpy(body, data[i], NETCFG_DATA_SIZE);
        memcpy(headerA, header[0]->unk0, sizeof(headerA));
        memcpy(headerB, header[0]->unk20, sizeof(headerB));
        ok[i] = NETCFGCheckData(card, NETCFG_CARD_HEADER_SIZE + NETCFG_DATA_SIZE + 0x40, header[i]->digest);
    }

    if (!ok[0] && !ok[1]) {
        return NETCFG_RESULT_CORRUPT;
    }
    if (!ok[0]) {
        sel = 1;
    } else if (!ok[1]) {
        sel = 0;
    } else if (header[0]->serial - header[1]->serial > 0) {
        sel = 0;
    } else {
        sel = 1;
    }
    __NETCFGWork->header = header[sel];
    __NETCFGWork->data = data[sel];

    if (__NETCFGWork->data->flags & NETCFG_FLAG_PASSWORD) {
        memcpy(__NETCFGWork->password, __NETCFGWork->data->password, sizeof(__NETCFGWork->password));
        NETCFGDecode(__NETCFGWork->password);
    }

    if (__NETCFGWork->data->flags & NETCFG_FLAG_JOIN) {
        strcpy(__NETCFGWork->str8, "");
        if (__NETCFGWork->data->unk1A != 0) {
            strcat(__NETCFGWork->str8, ",,");
        }
        if (__NETCFGWork->data->parts & 0x80) {
            strcat(__NETCFGWork->str8, __NETCFGWork->data->str39C);
        }
        if (__NETCFGWork->data->parts & 0x40) {
            strcat(__NETCFGWork->str8, __NETCFGWork->data->str468);
        }

        strcpy(__NETCFGWork->str48, "");
        if ((__NETCFGWork->data->parts & 0x02) && (__NETCFGWork->data->parts & 0x08)) {
            strcat(__NETCFGWork->str48, "1");
            strcat(__NETCFGWork->str48, "-");
        }
        if ((__NETCFGWork->data->parts & 0x01) && (__NETCFGWork->data->parts & 0x04)) {
            strcat(__NETCFGWork->str48, __NETCFGWork->data->str460);
            strcat(__NETCFGWork->str48, "-");
        }
        strcat(__NETCFGWork->str48, __NETCFGWork->data->str3DC);

        strcpy(__NETCFGWork->str88, "");
        if ((__NETCFGWork->data->parts & 0x20) && (__NETCFGWork->data->parts & 0x08)) {
            strcat(__NETCFGWork->str88, "1");
            strcat(__NETCFGWork->str88, "-");
        }
        if ((__NETCFGWork->data->parts & 0x10) && (__NETCFGWork->data->parts & 0x04)) {
            strcat(__NETCFGWork->str88, __NETCFGWork->data->str464);
            strcat(__NETCFGWork->str88, "-");
        }
        strcat(__NETCFGWork->str88, __NETCFGWork->data->str41C);
    } else {
        memcpy(__NETCFGWork->str8, __NETCFGWork->data->str39C, sizeof(__NETCFGWork->str8));
        memcpy(__NETCFGWork->str48, __NETCFGWork->data->str3DC, sizeof(__NETCFGWork->str48));
        memcpy(__NETCFGWork->str88, __NETCFGWork->data->str41C, sizeof(__NETCFGWork->str88));
    }

    if (__NETCFGWork->header->valid < 1) {
        return NETCFG_RESULT_UNUSABLE;
    }
    return NETCFG_RESULT_READY;
}
