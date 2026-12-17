// 26 of 28 functions match (including the compiler-generated destructors of
// the three global objects); see the NONMATCHING notes below.
//
// Client network root: owns the sockets and the startup task, configures the
// mps layer (buffer sizes, cipher key, message-ID table) and brings the
// network interface up from the saved network settings.
#include "game/CSocket.h"
#include "game/NetStartupTask.h"

// Saved network settings (main.dol, 0x428 bytes).
struct NetSettings {
    /* 0x000 */ u8 unk0[4];
    /* 0x004 */ int unk4;
    /* 0x008 */ int unk8;
    /* 0x00C */ int unkC;
    /* 0x010 */ char dhcpHostName[0x101];
    /* 0x111 */ char pppUser[0x101];
    /* 0x212 */ char pppPassword[0x206];
    /* 0x418 */ u32 ipAddress;
    /* 0x41C */ u32 netmask;
    /* 0x420 */ u32 gateway;
    /* 0x424 */ u8 unk424[4];
};

// Interface configuration handed to the mps library.
struct NetConfig {
    /* 0x00 */ int unk0;
    /* 0x04 */ int unk4;
    /* 0x08 */ u16 unk8;
    /* 0x0C */ u8 unkC[0xC];
    /* 0x18 */ const char* pppUser;
    /* 0x1C */ const char* pppPassword;
    /* 0x20 */ u8 unk20;
    /* 0x21 */ u8 unk21;
    /* 0x22 */ u8 unk22;
    /* 0x24 */ u16 unk24;
    /* 0x28 */ const char* dhcpHostName;
    /* 0x2C */ u32 ipAddress;
    /* 0x30 */ u32 netmask;
    /* 0x34 */ u32 broadcast;
    /* 0x38 */ u32 gateway;
    /* 0x3C */ int unk3C;
    /* 0x40 */ int unk40;
};

struct MpsBufferConfig {
    /* 0x00 */ int unk0;
    /* 0x04 */ int unk4;
    /* 0x08 */ u16 unk8;
    /* 0x0C */ int unkC;
    /* 0x10 */ int unk10;
    /* 0x14 */ u16 unk14;
};

// Cipher setup (see docs/NETWORK.md): handshake key, key and buffer sizes, and
// the table of registered message IDs.
struct MpsCipherConfig {
    /* 0x00 */ u8 unk0;
    /* 0x04 */ const char* key;
    /* 0x08 */ u16 keyLength;
    /* 0x0A */ u16 clientKeyLength;
    /* 0x0C */ u16 sessionKeyLength;
    /* 0x0E */ u16 unkE;
    /* 0x10 */ u16 unk10;
    /* 0x14 */ const u16* msgIds;
    /* 0x18 */ u16 msgIdCount;
    /* 0x1A */ u8 pad1A[2];
    /* 0x1C */ u8 unk1C;
    /* 0x20 */ const char* key2;
    /* 0x24 */ u16 key2Length;
    /* 0x26 */ u16 unk26;
    /* 0x28 */ u16 unk28;
    /* 0x2A */ u16 unk2A;
    /* 0x2C */ u16 unk2C;
    /* 0x30 */ int unk30;
    /* 0x34 */ u16 unk34;
};

struct MpsConfig {
    /* 0x00 */ int mode;
    /* 0x04 */ int unk4;
    /* 0x08 */ u16 unk8;
    /* 0x0C */ MpsBufferConfig* buffers;
    /* 0x10 */ MpsCipherConfig* cipher;
    /* 0x14 */ u8 unk14;
};

class CNetStartupTask : public NetStartupTask {
public:
    CNetStartupTask() {}
    virtual int Unk08();
    virtual void Unk0C();
    virtual void Unk10();
    virtual void Unk14();
    virtual int Unk18();
    virtual int Unk1C();
    virtual int Unk20();
    virtual void Unk24();
};

struct NetCallback {
    void* ctx;
    void (*fn)(void* ctx, bool ok);
};

extern "C" {
extern NetSettings lbl_8017C848;
extern int lbl_804D9550;
extern int lbl_804D9554;
extern int lbl_804D9558;
extern int lbl_804D955C;
extern int lbl_804D9560;
extern u8 lbl_804D9564;
extern u8 lbl_804D956C;
extern u16 lbl_804D9586;
extern int lbl_804D9588;
extern int lbl_804D958C;
extern int lbl_804D9590;
extern int lbl_804D9594;
extern int lbl_804D9598;
extern const Color lbl_804D9948;
extern const Color lbl_804D994C;
extern const char lbl_800E2E10[]; // "abcdefgh"
extern const char lbl_800E2E1C[]; // "abcdefgh"
extern u8 lbl_800F4BE8[];
extern const u16 lbl_3_rodata_4A7A0[];

void* memset(void* p, int c, u32 n);
u32 strlen(const char* s);
int fn_80021388(NetSettings* settings);
void* fn_800182A8(int heap, void* p);
void fn_80018378(void* p);
void OSYieldThread(void);
void fn_8002D210(int);
void fn_8002F108(void);
void fn_8002FAA4(int, int, Color);
void fn_8002FC38(void);
void fn_8002FC3C(u8* p, s16 x, s16 y, s16 w, s16 h, int);
u8 fn_3_8BCD0(u16);

void fn_3_A05A0(MpsConfig* config);
u8 fn_3_A036C(MpsConfig* config);
void fn_3_A1B8C(int);
void* fn_3_A034C(void);
u8 fn_3_A02B4(void* heap, void* p);
u8 fn_3_A0030(void);
u8 fn_3_A1B04(void);
void fn_3_A1AA0(void);
void fn_3_9FEA8(void);
int fn_3_9FBE4(NetConfig* config);
void fn_3_9FD60(NetConfig* config);
void fn_3_9FB40(void);
void fn_3_9FD34(void);
int fn_3_9FB6C(void);
int fn_3_9FD14(void);
}

// (Other units call these by their address names.)
#define NetInit fn_3_74310
#define NetTerm fn_3_74360
#define NetStart fn_3_74644
#define NetIsBusy fn_3_746C8
#define NetIsUp fn_3_746E0
#define NetLinkStart fn_3_74820
#define NetLinkStop fn_3_74868
#define NetUpdate fn_3_74918
#define NetDrawStatus fn_3_74964
extern "C" {
void NetInit();
void NetTerm();
void NetStart(int a, int b, int c);
bool NetIsBusy();
bool NetIsUp();
void NetLinkStart(void* ctx, void (*callback)(void* ctx, bool ok));
void NetLinkStop();
void NetUpdate();
void NetDrawStatus();
}

#define HANG() while (true) {}

static s8 sStarted;
// The sockets and the mps configurations are globals: the login, world and
// zone states, NetMsg, ManualMsgSender, CMyPlayer_2 and CSocket use them too.
CSocketPS lbl_3_bss_54BE0; // the game socket
static NetConfig sNetConfig;
static CNetStartupTask sNetStartupTask;
static NetLinkTask sNetLinkTask;
static NetCallback sCallback;
CSocketMS lbl_3_bss_55E28; // the master-server socket
static MpsConfig sMpsConfig;
MpsBufferConfig lbl_3_bss_57F40; // buffer sizes
MpsCipherConfig lbl_3_bss_57F58; // cipher setup
static void* sHeap;

static u8 NetSetup();
void NetShutdown();
static void LoadConfig();
static void LoadPPP(NetSettings* settings);
static void LoadDHCP(NetSettings* settings);
static void LoadStatic(NetSettings* settings);
static void OnLinkDone(void* ctx, bool ok);

void NetInit() {
    sStarted = NetSetup();
    if (sStarted) {
        lbl_3_bss_54BE0.Init();
        lbl_3_bss_55E28.Init();
    }
}

void NetTerm() {
    NetShutdown();
}

// NONMATCHING: same instructions, but the static-block base lands in r31
// instead of r30 (register allocation), and some stores are ordered differently.
static u8 NetSetup() {
    sCallback.ctx = NULL;
    sCallback.fn = NULL;
    sHeap = NULL;
    memset(&sMpsConfig, 0, sizeof(sMpsConfig));
    fn_3_A05A0(&sMpsConfig);
    sMpsConfig.mode = fn_80021388(&lbl_8017C848);
    sMpsConfig.unk4 = lbl_804D9558;
    sMpsConfig.buffers = &lbl_3_bss_57F40;
    sMpsConfig.cipher = &lbl_3_bss_57F58;
    sMpsConfig.unk14 = 2;
    sMpsConfig.unk8 = lbl_804D9586;
    memset(&lbl_3_bss_57F40, 0, sizeof(lbl_3_bss_57F40));
    memset(&lbl_3_bss_57F58, 0, sizeof(lbl_3_bss_57F58));
    lbl_3_bss_57F40.unk0 = lbl_804D9550;
    lbl_3_bss_57F40.unk4 = lbl_804D9554;
    lbl_3_bss_57F40.unk8 = 0x200;
    lbl_3_bss_57F58.unk0 = lbl_804D9564;
    lbl_3_bss_57F58.key = lbl_800E2E10;
    lbl_3_bss_57F58.keyLength = strlen(lbl_800E2E10);
    lbl_3_bss_57F58.clientKeyLength = 0x10;
    lbl_3_bss_57F58.sessionKeyLength = 0x10;
    lbl_3_bss_57F58.unkE = 0x200;
    lbl_3_bss_57F58.unk10 = 2;
    lbl_3_bss_57F58.msgIds = lbl_3_rodata_4A7A0;
    lbl_3_bss_57F58.msgIdCount = 0x1E6;
    lbl_3_bss_57F40.unkC = lbl_804D955C;
    lbl_3_bss_57F40.unk10 = lbl_804D9560;
    lbl_3_bss_57F40.unk14 = 0x400;
    lbl_3_bss_57F58.unk1C = lbl_804D956C;
    lbl_3_bss_57F58.key2 = lbl_800E2E1C;
    lbl_3_bss_57F58.key2Length = strlen(lbl_800E2E1C);
    lbl_3_bss_57F58.unk26 = 0x10;
    lbl_3_bss_57F58.unk28 = 0x10;
    lbl_3_bss_57F58.unk2A = 0x400;
    lbl_3_bss_57F58.unk2C = 0;
    lbl_3_bss_57F58.unk30 = 0;
    lbl_3_bss_57F58.unk34 = 0;
    if (!fn_3_A036C(&sMpsConfig)) {
        return 0;
    }
    fn_3_A1B8C(0x32);
    void* p = fn_3_A034C();
    if (p == NULL) {
        return 0;
    }
    sHeap = fn_800182A8(2, p);
    if (sHeap == NULL) {
        HANG();
    }
    if (!fn_3_A02B4(sHeap, p)) {
        HANG();
    }
    if (!fn_3_A0030()) {
        HANG();
    }
    if (!fn_3_A1B04()) {
        HANG();
    }
    return 1;
}

void NetShutdown() {
    if (sStarted) {
        sNetStartupTask.Stop();
        fn_3_A1AA0();
        fn_3_9FEA8();
        sStarted = 0;
    }
    for (int i = 0; i < 100; i++) {
        OSYieldThread();
    }
    if (sHeap != NULL) {
        fn_80018378(sHeap);
        sHeap = NULL;
    }
}

void NetStart(int a, int b, int c) {
    if (sNetStartupTask.mState != 0) {
        HANG();
    }
    if (!sStarted) {
        HANG();
    }
    LoadConfig();
    fn_8002D210(2);
    sNetStartupTask.Start((void*)a, (NetStartupTask::Callback)b, c);
}

bool NetIsBusy() {
    return sNetStartupTask.mState != 0;
}

bool NetIsUp() {
    return sNetStartupTask.mState == 2;
}

static void LoadConfig() {
    memset(&sNetConfig, 0, sizeof(sNetConfig));
    sNetConfig.unk0 = 0;
    NetSettings* settings = &lbl_8017C848;
    sNetConfig.unk4 = 0;
    sNetConfig.unk8 = settings->unkC;
    sNetConfig.unk3C = settings->unk4;
    sNetConfig.unk40 = settings->unk8;
    switch (sMpsConfig.mode) {
    case 1:
        LoadPPP(settings);
        break;
    case 2:
        LoadDHCP(settings);
        break;
    case 3:
        LoadStatic(settings);
        break;
    }
}

static void LoadPPP(NetSettings* settings) {
    sNetConfig.pppUser = settings->pppUser;
    sNetConfig.pppPassword = settings->pppPassword;
    sNetConfig.unk20 = 1;
    sNetConfig.unk21 = 1;
    sNetConfig.unk22 = 1;
    sNetConfig.unk24 = lbl_804D9588;
}

static void LoadDHCP(NetSettings* settings) {
    if (settings->dhcpHostName[0]) {
        sNetConfig.dhcpHostName = settings->dhcpHostName;
    }
}

static void LoadStatic(NetSettings* settings) {
    sNetConfig.ipAddress = settings->ipAddress;
    sNetConfig.netmask = settings->netmask;
    sNetConfig.broadcast = settings->ipAddress | ~settings->netmask;
    sNetConfig.gateway = settings->gateway;
}

void NetLinkStart(void* ctx, void (*callback)(void* ctx, bool ok)) {
    sCallback.ctx = ctx;
    sCallback.fn = callback;
    sNetLinkTask.Start(ctx, OnLinkDone);
}

void NetLinkStop() {
    sNetLinkTask.Stop();
    sCallback.ctx = NULL;
    sCallback.fn = NULL;
}

static void OnLinkDone(void* ctx, bool ok) {
    if (ok) {
        lbl_3_bss_54BE0.OnError(0);
        lbl_3_bss_55E28.OnError(0);
        sNetStartupTask.Stop();
    }
    sCallback.fn(sCallback.ctx, ok);
}

void NetUpdate() {
    sNetLinkTask.Update();
    sNetStartupTask.Update();
    lbl_3_bss_54BE0.Update();
    lbl_3_bss_55E28.Update();
}

// NONMATCHING: one load (lbl_3_bss_54BE0.mState) is scheduled before the color copy
// in ours, after its first byte in the original.
void NetDrawStatus() {
    Color color = lbl_804D994C;
    if (lbl_3_bss_54BE0.mState == 5 && fn_3_8BCD0((u32)lbl_3_bss_54BE0.mRtt)) {
        color = lbl_804D9948;
    }
    fn_8002F108();
    fn_8002FAA4(1, 3, color);
    fn_8002FC3C(lbl_800F4BE8, lbl_804D958C, lbl_804D9590, lbl_804D9594, lbl_804D9598, 0);
    fn_8002FC38();
}

int CNetStartupTask::Unk08() {
    return fn_3_9FBE4(&sNetConfig);
}

void CNetStartupTask::Unk0C() {
    fn_3_9FD60(&sNetConfig);
}

void CNetStartupTask::Unk10() {
    fn_3_9FB40();
}

void CNetStartupTask::Unk14() {
    fn_3_9FD34();
}

int CNetStartupTask::Unk18() {
    return fn_3_9FB6C();
}

int CNetStartupTask::Unk1C() {
    return fn_3_9FD14();
}

int CNetStartupTask::Unk20() {
    return 0;
}

void CNetStartupTask::Unk24() {}
