// main.dol 0x80005794-0x80005C5C: game initialization and the mode loop.
// Each mode is a REL module (0x3C0F + n) loaded from disc, linked, run
// through its prolog and epilog, and unlinked; fn_8000586C picks the next
// mode from a scene number. main.cpp calls fn_80005794 and fn_8000598C, the
// REL sources fn_8000586C and the scene and flag globals, so those keep
// their address names. Other names are guesses.
#include "game/main/Sheet.h"

struct OSModuleHeader {
    /* 0x00 */ u8 _00[0x20];
    /* 0x20 */ u32 bssSize;
    /* 0x24 */ u8 _24[0x34 - 0x24];
    /* 0x34 */ void (*prolog)();
    /* 0x38 */ void (*epilog)();
};

class AMemManager {
public:
    static void Init();
};

extern "C" {
extern int __float_max[];
int OSLink(OSModuleHeader* module, void* bss);
int OSUnlink(OSModuleHeader* module);
void OSExecv(const char* dolfile, char** argv);
extern f32 lbl_804D6F08;
extern u8 lbl_801ACAA4[];
extern u8 lbl_804D78C2;
void fn_8001A678(void* p);
void fn_80005D38(void);
void fn_80021900(void);
void fn_8002327C(void);
void fn_8002CBA0(void);
void fn_80024F80(void);
void fn_8001C0D4(void);
void fn_8002D31C(void);
void fn_8002E8E8(void);
void fn_8002EFF4(void);
void fn_80009E6C(void);
void fn_80009558(void);
void fn_800308CC(void);
void fn_80015418(void);
int fn_80005C5C(void);
int fn_80005C64(void);
void fn_80030964(int a);
void fn_800288B4(void);
void fn_8001818C(int heap, u8 flag);
void fn_80005F84(void);
void fn_80005F90(void);
void fn_80016DDC(SysMsgSheet* sheet);
void fn_80029E70(int a);
void fn_80017F5C(int mode);
void fn_800232C8(void);
OSModuleHeader* fn_8002350C(int file, int a, int b, int c, int d);
void fn_80023A14(void);
void* fn_800182A8(int heap, u32 size);
void fn_80018378(void* p);
void fn_80028AA8(void);
void fn_8001B09C(void);

void fn_80005794(void);
void fn_8000586C(int scene, s8 flag);
int fn_8000598C(void);
}

int lbl_804D5320 = 1;
static int sMode;
int gNextMode; // also read by the REL code
extern "C" {
int lbl_804D6D48; // the scene
}
static int sPrevScene;
static OSModuleHeader* sModule;
static void* sModuleBss;
extern "C" {
u8 lbl_804D6D58;
u8 lbl_804D6D59;
}
s8 gSceneFlag; // also read by the REL code
static char* sArgv[1];

extern "C" void fn_80005794(void) {
    lbl_804D6F08 = *(f32*)__float_max;
    fn_8001A678(lbl_801ACAA4);
    AMemManager::Init();
    fn_80005D38();
    fn_80021900();
    fn_8002327C();
    fn_8002CBA0();
    fn_80024F80();
    fn_8001C0D4();
    fn_8002D31C();
    fn_8002E8E8();
    fn_8002EFF4();
    fn_80009E6C();
    fn_80009558();
    fn_800308CC();
    fn_80015418();
    fn_80005C64();
    fn_80030964(0);
    fn_800288B4();
    lbl_804D5320 = 0;
    sMode = fn_80005C5C();
    gNextMode = -1;
    sPrevScene = 0;
    lbl_804D6D48 = 3;
    lbl_804D6D58 = 0;
    lbl_804D6D59 = 2;
    gSceneFlag = 0;
    fn_8001818C(4, 0);
    fn_8001818C(3, 0);
    fn_8001818C(2, 0);
}

extern "C" void fn_8000586C(int scene, s8 flag) {
    gSceneFlag = flag;
    sPrevScene = lbl_804D6D48;
    lbl_804D6D48 = scene;
    if (scene >= 1 && scene <= 6) {
        gNextMode = 0x3C0F;
    } else if (scene <= 13) {
        gNextMode = 0x3C10;
    } else if (scene <= 16) {
        gNextMode = 0x3C11;
    } else if (scene <= 21) {
        gNextMode = 0x3C12;
    } else {
        while (true) {
        }
    }
    lbl_804D6D58 = 0;
}

void LoadScene() {
    switch (lbl_804D6D48) {
    case 9:
    case 10:
        fn_80005F90();
        break;
    default:
        fn_80005F84();
        break;
    }
}

void SetScene17() {
    fn_8000586C(0x11, 0);
    lbl_804D6D58 = 1;
}

void ResetSysMsg() {
    fn_80016DDC(&gSysMsgSheet);
    gSceneFlag = 0;
    lbl_804D78C2 = 1;
}

extern "C" int fn_8000598C(void) {
    fn_80029E70(1);
    ResetSysMsg();
    switch (lbl_804D5320) {
    case 0: {
        LoadScene();
        fn_80017F5C(sMode);
        fn_800232C8();
        sModule = fn_8002350C(sMode, 0, 0, 0, 0);
        fn_80023A14();
        u32 bssSize = sModule->bssSize;
        if (bssSize == 0) {
            bssSize = 0x20;
        }
        sModuleBss = fn_800182A8(2, bssSize);
        if (!OSLink(sModule, sModuleBss)) {
            while (true) {
            }
        }
        sModule->prolog();
        sModule->epilog();
        if (!OSUnlink(sModule)) {
            return 0;
        }
        fn_80018378(sModuleBss);
        fn_80018378(sModule);
        fn_8001818C(4, gSceneFlag != 0);
        fn_8001818C(3, gSceneFlag != 0);
        fn_8001818C(2, gSceneFlag != 0);
        sMode = gNextMode;
        gNextMode = -1;
        lbl_804D5320 = 0;
        return 1;
    }
    }
    return 0;
}

int GetModeIndex() {
    switch (sMode) {
    case 0x3C0F:
        return 0;
    case 0x3C10:
        return 1;
    case 0x3C11:
        return 2;
    case 0x3C12:
        return 3;
    case 0x3C14:
        return 4;
    case 0x3C15:
        return 5;
    case 0x3C16:
        return 6;
    default:
        while (true) {
        }
    }
}

void Reboot() {
    fn_80028AA8();
    fn_8001B09C();
    sArgv[0] = 0;
    OSExecv("netcfg.dol", sArgv);
}
