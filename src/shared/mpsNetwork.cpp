// The network library's bring-up: DHCP or PPPoE over the main.dol stack,
// reported through the configuration's callback; the socket callback tables.
// NONMATCHING: draft.
#define MPSCOMM_STATES_DECL_ONLY
#include "types.h"
#include "game/mtStream.h"
#include "game/NetMessage.h"

extern "C" {
void* memcpy(void* dst, const void* src, u32 n);
void* memset(void* dst, int c, u32 n);
void* memmove(void* dst, const void* src, u32 n);
u32 strlen(const char* s);
struct mtFILE {
    u8 unk0[0x50];
};
extern mtFILE __files[];
int fprintf(mtFILE* f, const char* format, ...);
void abort();
}
#define stderr (&__files[2])
#define OS_TIMER_CLOCK (*(u32*)0x800000F8 / 4)
extern "C" {
s64 OSGetTime();
void OSYieldThread();
s16 tcp_create();
s16 tcp_connect(s16 socket, void* address, u16 port, int flags);
s16 tcp_send(s16 socket, void* callback, int count, void* buffers);
s16 tcp_receive(s16 socket, void* callback, s16 size, void* buffer);
s16 tcp_cancel(s16 socket, int which);
s16 tcp_close(s16 socket);
s16 tcp_delete(s16 socket);
s16 tcp_set_opt(s16 socket, int option, void* value);   // set an option
s16 tcp_stat(s16 socket, s16* state, int, int, int); // the state
s16 tcp_get_addr(s16 socket, void* local, u16* localPort, void* remote, u16* remotePort);
}
static const u32 npos = (u32)-1;
static inline u32 max_size() { return (u32)-2; }

#pragma readonly_strings on

struct OSMutex;

extern "C" {
int printf(const char* format, ...);
int DHCP_timer();                                   // the DHCP state
int DHCP_release_nb(int, u32 address, int);              // DHCP release
int DHCP_get_gateway(int, u32* out);
int DHCP_get_dns(int, int, u32* dns1, u32* dns2);
void DHCP_terminate();
s16 AT_LinkUpStatus();
s16 ppp_init();
s16 ppp_start(void* config);
s16 ppp_stop(void* how);
void ppp_term();
void AT_ReadDebugBuffer(void* options, int);               // PPP options
void ppp_stat(void* state);                      // the PPP state
int DHCP_get_state();                                   // the DHCP lease state
s16 if_set_opt(s16 handle, int, u16 mtu);
s16 if_config(s16 handle, void* config);
s16 route4_add(int, int, u32 gateway);
s16 dns_init();
s16 dns_set_server(void* server);
void OSLockMutex(OSMutex* m);
void OSUnlockMutex(OSMutex* m);
int sscanf(const char* s, const char* format, ...);
u32 strlen(const char* s);
// As avetcp/dns.c (main.dol), except that this module's header had
// dns_open_addr and dns_get_addr returning a short: the caller sign-extends
// their results itself.
s16 dns_open_addr(const char* name, s16 len, s32 family);
s16 dns_get_addr(s16 n, void* addrs, s16* count, u8* name, s16* namelen, void* cb);
s32 dns_close(s16 n);
s16 arp_init();                                   // Ethernet init
void arp_term();                                  // Ethernet term
void dix_term();                                  // Ethernet down
void dns_term();
void OSInitMutex(OSMutex* m);
void avetcp_term();
s16 avetcp_init();                                     // short in AVE-TCP (api.c)
s16 AT_SetWorkArea(void* heap, u32 size);              // the callers test a short result               // the stack's heap
int EXIGetType(int channel, int device, u32* type);
void AT_GetInitParam(void* settings);                    // the stack's defaults
int AT_SetInitParam(void* settings);                     // the heap the stack needs
s16 if_down(s16 handle, int);
s16 dix_init();                                   // the Ethernet interface
int DHCP_init(s16 handle);
int DHCP_hostname(u32 name);
int DHCP_request_nb(int, int, u32 lease, int, u32* address, u32* netmask, u32* broadcast, int retries);
}

// The library's network settings (mpsClientCipherManager.cpp's
// MpsNetSettings).
struct mpsNetSettings {
    /* 0x00 */ int mMode;
    /* 0x04 */ u8 (*mCallback)(int status, void* ctx);
    /* 0x08 */ void* mContext;
    /* 0x0C */ u16 mC;
    /* 0x10 */ u32 mServiceName;
    /* 0x14 */ u8 mUseAuth;
    /* 0x15 */ u8 mUseChap;
    /* 0x18 */ u32 m18;
    /* 0x1C */ u16 mMtu;
    /* 0x20 */ u32 mUser;
    /* 0x24 */ u32 mPassword;
    /* 0x28 */ u8 mNoAccomp;
    /* 0x29 */ u8 mNoPcomp;
    /* 0x2A */ u8 mNoMagic;
    /* 0x2C */ u32 mHostName;
    /* 0x30 */ u32 mAddress;
    /* 0x34 */ u32 mNetmask;
    /* 0x38 */ u32 mBroadcast;
    /* 0x3C */ u32 mGateway;
    /* 0x40 */ u32 mDns1;
    /* 0x44 */ u32 mDns2;
};

// The stack's settings (AT_GetInitParam's).
struct mpsNetDefaults {
    /* 0x00 */ u8 mOnline;
    /* 0x01 */ u8 mLocal;
    /* 0x02 */ u16 m2;
    /* 0x04 */ u16 mSocketMax;
    /* 0x08 */ u32 m8;
    /* 0x0C */ u32 mC;
    /* 0x10 */ u32 m10;
    /* 0x14 */ u16 m14;
    /* 0x18 */ int mTableMode; // 0: by socket, 1: through mSockets
    /* 0x1C */ u16 mTable2Size;
};


// The library's state: separate statics (functions that use several are
// addressed from the .bss base).
static mpsNetDefaults sDefaults; // 0x000
static u8 sDefaultsSet; // 0x020
static u8 sReady; // 0x021
static u8 sInitialized; // 0x022
static u32 sHeapSize; // 0x024
static void* sHeap; // 0x028
static mpsNetSettings sSettings; // 0x02C
static u32 sDevice; // 0x074
static u32 sAddress; // 0x078
static u32 sNetmask; // 0x07C
static u32 sBroadcast; // 0x080
static u32 sGateway; // 0x084
static u32 sDns1; // 0x088
static u32 sDns2; // 0x08C
static s16* sSockets; // 0x090
static u16 sSocketCount; // 0x094
static void** sSendCallbacks; // 0x098
static void** sSendContexts; // 0x09C
static OSMutex sSendMutex; // 0x0A0
static void** sReceiveCallbacks; // 0x0B8
static void** sReceiveContexts; // 0x0BC
static OSMutex sReceiveMutex; // 0x0C0
static s16* sTable2; // 0x0D8
static u16 sTable2Count; // 0x0DC
static void** sTable2Callbacks; // 0x0E0
static void** sTable2Contexts; // 0x0E4
static OSMutex sTable2Mutex; // 0x0E8
static s64 sDeadline; // 0x100   (static addressing: link-up deadline)
static int sStatus; // 0x108


// (The defaults are a struct: functions that read them take its address.)
static inline mpsNetDefaults* Defaults() {
    return &sDefaults;
}
static s16 sIfHandle = -1;
static s16 sPppHandle = -1;
static s16 sEtherHandle = -1;

// The PPP state (ppp_stat).
struct mpsPppState {
    /* 0x00 */ s16 mResult;
    /* 0x02 */ s16 unk2;
    /* 0x04 */ s16 mState;
    /* 0x06 */ s16 mError;
    /* 0x08 */ u8 unk8[8];
    /* 0x10 */ u32 mAddress;
    /* 0x14 */ u32 unk14;
    /* 0x18 */ u32 mDns1;
    /* 0x1C */ u32 mDns2;
    /* 0x20 */ u8 unk20[0x18];
};

static inline int Report() {
    mpsNetSettings* s = &sSettings;
    if (s->mCallback && !s->mCallback(sStatus, s->mContext)) {
        return 1;
    }
    return 0;
}

// Gives the DHCP lease back (1 when done).
static inline u8 ReleaseDhcpInline() {
    if (sAddress) {
        if (DHCP_release_nb(0, sAddress, 1) != 0) {
            return 0;
        }
        int state;
        do {
            OSYieldThread();
            state = DHCP_timer();
            switch (state) {
            case 1:
            case 2:
                return 0;
            case 4:
            case 5:
                return 0;
            case -1:
                printf("DHCP_release_nb timeout\n\n");
                return 0;
            case -2:
                printf("DHCP_release_nb failed\n\n");
                return 0;
            case 0:
            case 3:
            case 6:
                break;
            }
        } while (state != 0);
    }
    DHCP_terminate();
    sAddress = 0;
    sNetmask = 0;
    sBroadcast = 0;
    return 1;
}
#define ReleaseDhcp ReleaseDhcpInline

// Stops PPP and waits for it.
// The original has a dead `b .+8` before `waiting = 0` (PollPpp, mpsConnectPpp and
// mpsNetStop, 98.6-99.1%). Tried without effect: default first or last, split cases,
// `break; default: continue;` then `waiting = 0;`, a while loop, bool/int flag.
// NONMATCHING (PollPpp, mpsConnectPpp, mpsNetStop): the original's wait
// loop has an unreachable "b" just before the "waiting = 0" case body.
// Tried without effect: default first or last, default: continue, cases
// split or reordered, int waiting, a while loop.
static inline void StopPpp() {
    s16 how;
    memset(&how, 0, 2);
    how = 0;
    ppp_stop(&how);
    mpsPppState q;
    memset(&q, 0, 0x38);
    u8 waiting = 1;
    do {
        OSYieldThread();
        ppp_stat(&q);
        switch (q.mState) {
        case 0:
        case 5:
            waiting = 0;
            break;
        }
    } while (waiting);
    ppp_term();
    sPppHandle = -1;
}

static inline void StopEther() {
    dix_term();
    sEtherHandle = -1;
    arp_term();
}

// Waits on DHCP.
static inline int WaitDhcp() {
    OSYieldThread();
    int state = DHCP_timer();
    switch (state) {
    case 0:
        sStatus = 1;
        break;
    case 1:
    case 2:
        sStatus = 4;
        break;
    case 3:
        if (DHCP_get_gateway(0, &sGateway) != 0) {
            return 0x14;
        }
        if (DHCP_get_dns(0, 0, &sDns1, &sDns2) != 0) {
            return 0x14;
        }
        sStatus = 6;
        break;
    case 4:
    case 5:
    case 6:
        return 0x14;
    case -1:
        if (AT_LinkUpStatus() == 1) {
            printf("DHCP_request_nb timeout\n\n");
            return 0x13;
        }
        return 0xC;
    case -2:
        printf("DHCP_request_nb wait failed. error state (state:%d)\n\n", state);
        return 0x13;
    }
    mpsNetSettings* s = &sSettings;
    if (s->mCallback && !s->mCallback(sStatus, s->mContext)) {
        ReleaseDhcp();
        return 4;
    }
    return 0;
}

static int PollDhcp();

static inline void TakePppAddress(mpsPppState* p) {
    mpsNetSettings* s = &sSettings;
    sNetmask = 0;
    sAddress = p->mAddress;
    sBroadcast = 0;
    u32 dns1 = s->mDns1;
    if (!dns1) {
        dns1 = p->mDns1;
    }
    sDns1 = dns1;
    if (!sSettings.mDns2) {
        sDns2 = p->mDns2;
    } else {
        sDns2 = sSettings.mDns2;
    }
}

static int PollPpp();

// Starts PPPoE with the settings.
static inline int StartPppWith(mpsNetSettings* settings) {
    s16 handle = ppp_init();
    if (handle < 0) {
        return 0x14;
    }
    sPppHandle = handle;
    struct {
        s16 mFlags;
        s16 m2;
        s16 m4;
        u32 mUser;
        u32 mPassword;
        u32 mServiceName;
        u32 m14;
        u8 unk18[0xC];
        s16 mNoAuth;
        s16 mChap;
        s16 mMtu;
        u8 unk2A[0xA];
        s16 m34;
        s16 m36;
        u8 unk38[4];
        s16 mAccomp;
        s16 mPcomp;
        s16 mMagic;
        u8 unk42[0x2A];
    } config;
    struct {
        s16 m0;
        s16 m2;
        s16 m4;
        s16 m6;
        u8 unk8[0x40];
        u32 m48;
        u32 m4C;
        u32 m50;
        u32 m54;
        u8 unk58[8];
    } options;
    memset(&options, 0, 0x60);
    options.m0 = 1;
    options.m2 = 1;
    options.m4 = 1;
    options.m6 = 0;
    options.m48 = 0;
    options.m4C = 0;
    options.m50 = 0;
    options.m54 = 0;
    AT_ReadDebugBuffer(&options, 1);
    memset(&config, 0, 0x6C);
    u32 device = sDevice;
    config.mFlags = 1;
    if (device - 0x04020000 == 0x200) {
        config.mFlags |= 4;
    }
    mpsNetSettings* s = settings;
    config.m2 = 4;
    config.m4 = 0;
    config.m14 = 0;
    config.mUser = s->mUser;
    config.mPassword = s->mPassword;
    if (device - 0x02020000 == 0) {
        config.mServiceName = s->mServiceName;
    }
    s = settings;
    config.m34 = 4;
    config.mMtu = s->mMtu;
    config.mNoAuth = s->mUseAuth ? 0 : 1;
    config.mChap = s->mUseChap != 0;
    if (device - 0x02020000 == 0) {
        config.m36 = 0x5DC;
    }
    s = settings;
    config.mAccomp = s->mNoAccomp ? 0 : 1;
    config.mPcomp = s->mNoPcomp ? 0 : 1;
    config.mMagic = s->mNoMagic ? 0 : 1;
    if (ppp_start(&config) < 0) {
        return 0x14;
    }
    mpsPppState p;
    memset(&p, 0, 0x38);
    sStatus = 0;
    return 0;
}

static int StartPpp();

// Whether the link is up.
static inline int LinkUpInline() {
    if (sIfHandle == -1) {
        return 0;
    }
    switch (sSettings.mMode) {
    case 0:
    case 1: {
        mpsPppState p;
        memset(&p, 0, 0x38);
        ppp_stat(&p);
        if (p.mState == 4) {
            return 1;
        }
        return 0;
    }
    case 2:
        if (AT_LinkUpStatus() != 1) {
            return 0;
        }
        if (DHCP_get_state() == 3) {
            return 1;
        }
        return 0;
    case 3:
        if (AT_LinkUpStatus() == 1) {
            return 1;
        }
        return 0;
    }
    return 0;
}

// Waits for the link with a static address.
static inline int PollStatic() {
    OSYieldThread();
    if (!LinkUpInline()) {
        if (OSGetTime() >= sDeadline) {
            return 0xC;
        }
        mpsNetSettings* s = &sSettings;
        if (s->mCallback && !s->mCallback(5, s->mContext)) {
            return 4;
        }
        return 0;
    }
    if (LinkUpInline() != 1) {
        return 0x14;
    }
    mpsNetSettings* s = &sSettings;
    sStatus = 6;
    if (s->mCallback && !s->mCallback(6, s->mContext)) {
        return 4;
    }
    return 0;
}

static inline int ConfigureInterface() {
    if (sIfHandle == -1) {
        return 0x14;
    }
    struct {
        u32 mLength;
        u32 mAddress;
        u32 mNetmask;
        u32 mBroadcast;
        u8 unk10[0xC];
    } config;
    memset(&config, 0, 0x1C);
    config.mLength = 4;
    config.mAddress = sAddress;
    config.mNetmask = sNetmask;
    config.mBroadcast = sBroadcast;
    if (if_config(sIfHandle, &config)) {
        return 6;
    }
    if (sGateway && route4_add(0, 0, sGateway)) {
        return 6;
    }
    return 0;
}

static inline int ConfigureDns() {
    if (dns_init()) {
        return 0x14;
    }
    struct {
        u32 mLength;
        u32 mAddress;
        u8 unk8[0xC]; // the rest of a 16-byte (IPv6) address
    } dns;
    dns.mLength = 4;
    dns.mAddress = sDns1;
    if (dns_set_server(&dns)) {
        return 7;
    }
    if (sDns1 != sDns2 && sDns2) {
        struct {
            u32 mLength;
            u32 mAddress;
            u8 unk8[0xC]; // the rest of a 16-byte (IPv6) address
        } dns2;
        dns2.mLength = 4;
        dns2.mAddress = sDns2;
        dns_set_server(&dns2);
    }
    return 0;
}

int mpsNetPoll();

#define OS_TICKS_PER_MS (OS_TIMER_CLOCK / 1000)

// Waits a moment for the interface.
static inline void WaitMs(u32 ms) {
    s64 deadline = (OSGetTime() / OS_TICKS_PER_MS + ms) * OS_TICKS_PER_MS;
    do {
        OSYieldThread();
    } while (OSGetTime() < deadline);
}

static inline int StartEther() {
    if (arp_init() < 0) {
        return 0x14;
    }
    s16 handle = dix_init();
    if (handle < 0) {
        return 0x14;
    }
    sEtherHandle = handle;
    return 0;
}

static inline int StartDhcp(mpsNetSettings* s) {
    if (DHCP_init(sEtherHandle)) {
        return 0x14;
    }
    if (s->mHostName && DHCP_hostname(s->mHostName)) {
        return 0x14;
    }
    if (DHCP_request_nb(0, 0, 86400, 0, &sAddress, &sNetmask, &sBroadcast, 10)) {
        return 0x14;
    }
    sStatus = 0;
    return 0;
}

int mpsNetStart(mpsNetSettings* settings);

#ifdef MODULE_SERVER
u8 mpsRemoveListenCallback(s16 socket);

u8 mpsSetListenCallback(s16 socket, void* cb, void* ctx);
#endif

// ---- the sockets' completion callbacks -----------------------------------

static inline int FindSocket(s16 socket) {
    u16 i;
    for (i = 0; i < sSocketCount; i++) {
        if (socket == sSockets[i]) {
            break;
        }
    }
    return i;
}

u8 mpsRemoveReceiveCallback(s16 socket);

u8 mpsSetReceiveCallback(s16 socket, void* cb, void* ctx);

u8 mpsRemoveSendCallback(s16 socket);

u8 mpsSetSendCallback(s16 socket, void* cb, void* ctx);

u8 mpsResolve(const char* host, void* out);

u8 mpsReleaseDhcp();

int mpsConnectDhcp(mpsNetSettings* s);

int mpsConnectPpp(mpsNetSettings* s);

#ifdef MODULE_SERVER
extern "C" int sprintf(char* out, const char* format, ...);

void mpsGetAddressString(char* out);

void mpsGetAddress(u32* out);
#endif

int mpsIsLinkUp();

u8 mpsNetStop();

int mpsNetStartBlocking(mpsNetSettings* settings);

#ifdef MODULE_SERVER
typedef void (*mpsListenCallback)(int result, s16 socket, int a, int b, void* ctx);
void mpsListenDispatch(int result, s16 socket, int a, int b);

void* mpsGetListenDispatcher();

void mpsListenDispatch(int result, s16 socket, int a, int b);
#endif

// ---- the completion dispatchers -------------------------------------------

typedef void (*mpsSocketCallback)(int result, s16 socket, void* ctx);

void mpsReceiveByTable(int result, s16 socket);
void mpsReceiveDirect(int result, s16 socket);
void mpsSendByTable(int result, s16 socket);
void mpsSendDirect(int result, s16 socket);

void* mpsGetReceiveDispatcher();

void* mpsGetSendDispatcher();

void mpsReceiveByTable(int result, s16 socket);

void mpsReceiveDirect(int result, s16 socket);

void mpsSendByTable(int result, s16 socket);

void mpsSendDirect(int result, s16 socket);

// ---- the library's setup ---------------------------------------------------

u8 mpsNetTerm();

u8 mpsNetInit();

u8 mpsNetConfigure(mpsNetDefaults* d);

void mpsNetGetDefaults(mpsNetDefaults* out);

#ifdef MODULE_SERVER
u8 mpsWriteData(NetMessage* msg, const void* data, u16 size);
#endif

u8 mpsWriteKind(NetMessage* msg, u16 kind);

// Writes a message's kind.
u8 mpsWriteKind(NetMessage* msg, u16 kind) {
    *(u16*)msg->mCur = kind;
    msg->mCur += 2;
    return 1;
}

#if defined(MODULE_SERVER)
// Writes raw data into a message.
u8 mpsWriteData(NetMessage* msg, const void* data, u16 size) {
    memcpy(msg->mCur, data, size);
    msg->mCur += size;
    return 1;
}
#endif

// The stack's settings (its defaults until set).
void mpsNetGetDefaults(mpsNetDefaults* out) {
    if (!sDefaultsSet) {
        memset(&sDefaults, 0, 0x20);
        sDefaults.mTableMode = 0;
        sDefaultsSet = 1;
        sDefaults.mTable2Size = 0;
    }
    struct {
        s16 mOnline;
        s16 mLocal;
        u16 m4;
        u16 m6;
        u32 m8;
        u32 mC;
        u32 m10;
        u8 unk14[8];
        u16 m1C;
        u8 unk1E[2];
    } settings;
    AT_GetInitParam(&settings);
    sDefaults.mOnline = settings.mOnline != 0;
    sDefaults.mLocal = settings.mLocal != 0;
    sDefaults.m2 = settings.m4;
    sDefaults.mSocketMax = settings.m6;
    sDefaults.m8 = settings.m8;
    sDefaults.mC = settings.mC;
    sDefaults.m10 = settings.m10;
    sDefaults.m14 = settings.m1C;
    out->mOnline = sDefaults.mOnline;
    out->mLocal = sDefaults.mLocal;
    out->m2 = sDefaults.m2;
    out->mSocketMax = sDefaults.mSocketMax;
    out->m8 = sDefaults.m8;
    out->mC = sDefaults.mC;
    out->m10 = sDefaults.m10;
    out->m14 = sDefaults.m14;
    out->mTableMode = sDefaults.mTableMode;
    out->mTable2Size = sDefaults.mTable2Size;
}

// Sets the stack's settings (counting the heap they need).
u8 mpsNetConfigure(mpsNetDefaults* d) {
    sDefaults.mOnline = d->mOnline;
    sDefaults.mLocal = d->mLocal;
    sDefaults.m2 = d->m2;
    sDefaults.mSocketMax = d->mSocketMax;
    sDefaults.m8 = d->m8;
    sDefaults.mC = d->mC;
    sDefaults.m10 = d->m10;
    sDefaults.m14 = d->m14;
    sDefaults.mTableMode = d->mTableMode;
    sDefaults.mTable2Size = d->mTable2Size;
    if (sReady) {
        mtHeapUnreserve(sHeapSize);
        u32 count;
        switch (sDefaults.mTableMode) {
        case 0:
            count = 0x8000;
            break;
        case 1:
            count = sDefaults.mSocketMax;
            if (count) {
                mtHeapUnreserve(count * 2);
            }
            break;
        default:
            return 0;
        }
        if (count) {
            u32 bytes = count * 4;
            mtHeapUnreserve(bytes);
            mtHeapUnreserve(bytes);
            mtHeapUnreserve(bytes);
            mtHeapUnreserve(bytes);
        }
        u32 count2 = sDefaults.mTable2Size;
        if (count2) {
            mtHeapUnreserve(count2 * 2);
            mtHeapUnreserve(count2 * 4);
            mtHeapUnreserve(count2 * 4);
        }
    }
    if (!sDefaults.mOnline && !sDefaults.mLocal) {
        return 0;
    }
    if (sDefaults.m2 > 0x200) {
        return 0;
    }
    if (sDefaults.mSocketMax > 0x2000) {
        return 0;
    }
    if ((int)sDefaults.m8 >= 0xFFFF) {
        return 0;
    }
    if ((int)sDefaults.mC < 0x1000) {
        return 0;
    }
    struct {
        s16 mOnline;
        s16 mLocal;
        u16 m4;
        u16 m6;
        u32 m8;
        u32 mC;
        u32 m10;
        u8 unk14[8];
        u16 m1C;
        u8 unk1E[2];
    } settings;
    memset(&settings, 0, 0x20);
    settings.mOnline = sDefaults.mOnline;
    settings.mLocal = sDefaults.mLocal;
    settings.m4 = sDefaults.m2;
    settings.m6 = sDefaults.mSocketMax;
    settings.m8 = sDefaults.m8;
    settings.mC = sDefaults.mC;
    settings.m10 = sDefaults.m10;
    settings.m1C = sDefaults.m14;
    int size = AT_SetInitParam(&settings);
    if (size < 0) {
        return 0;
    }
    sHeapSize = size;
    mtHeapReserve(size);
    u32 count;
    switch (sDefaults.mTableMode) {
    case 0:
        count = 0x8000;
        break;
    case 1:
        count = sDefaults.mSocketMax;
        if (count) {
            mtHeapReserve(count * 2);
        }
        break;
    default:
        return 0;
    }
    if (count) {
        u32 bytes = count * 4;
        mtHeapReserve(bytes);
        mtHeapReserve(bytes);
        mtHeapReserve(bytes);
        mtHeapReserve(bytes);
    }
    u32 count2 = sDefaults.mTable2Size;
    if (count2) {
        mtHeapReserve(count2 * 2);
        mtHeapReserve(count2 * 4);
        mtHeapReserve(count2 * 4);
    }
    sReady = 1;
    sDefaultsSet = 1;
    return 1;
}

u8 mpsNetInit() {
    int i;
    if (!sReady) {
        return 0;
    }
    if (sInitialized) {
        return 0;
    }
    u16 count;
    switch (sDefaults.mTableMode) {
    case 0:
        count = 0x8000;
        break;
    case 1:
        count = sDefaults.mSocketMax;
        if (count) {
            if (!(sSockets = (s16*)mtHeapAlloc(count * 2))) {
                return 0;
            }
            for (i = 0; i < (int)count; i++) {
                sSockets[i] = -1;
            }
            sSocketCount = count;
        }
        break;
    default:
        return 0;
    }
    if (count) {
        sSendCallbacks = (void**)mtHeapAlloc(count * 4);
        sSendContexts = (void**)mtHeapAlloc(count * 4);
        OSInitMutex(&sSendMutex);
        sReceiveCallbacks = (void**)mtHeapAlloc(count * 4);
        sReceiveContexts = (void**)mtHeapAlloc(count * 4);
        OSInitMutex(&sReceiveMutex);
        if (!sSendCallbacks || !sSendContexts || !sReceiveCallbacks || !sReceiveContexts) {
            return 0;
        }
    }
    u32 count2 = sDefaults.mTable2Size;
    if (count2) {
        if (!(sTable2 = (s16*)mtHeapAlloc(count2 * 2))) {
            return 0;
        }
        for (i = 0; i < (int)count2; i++) {
            sTable2[i] = -1;
        }
        sTable2Count = count2;
        sTable2Callbacks = (void**)mtHeapAlloc(count2 * 4);
        sTable2Contexts = (void**)mtHeapAlloc(count2 * 4);
        OSInitMutex(&sTable2Mutex);
        if (!sTable2Callbacks || !sTable2Contexts) {
            return 0;
        }
    }
    if (!(sHeap = mtHeapAlloc(sHeapSize))) {
        return 0;
    }
    if (AT_SetWorkArea(sHeap, sHeapSize)) {
        return 0;
    }
    if (EXIGetType(0, 2, &sDevice) == 0) {
        return 0;
    }
    if (avetcp_init()) {
        return 0;
    }
    sInitialized = 1;
    return 1;
}

u8 mpsNetTerm() {
    if (sInitialized) {
        avetcp_term();
        sInitialized = 0;
    }
    if (sHeap) {
        mtHeapFree(sHeap);
        sHeap = 0;
    }
    if (sSockets) {
        mtHeapFree(sSockets);
        sSockets = 0;
        sSocketCount = 0;
    }
    if (sSendCallbacks) {
        mtHeapFree(sSendCallbacks);
        sSendCallbacks = 0;
    }
    if (sSendContexts) {
        mtHeapFree(sSendContexts);
        sSendContexts = 0;
    }
    if (sReceiveCallbacks) {
        mtHeapFree(sReceiveCallbacks);
        sReceiveCallbacks = 0;
    }
    if (sReceiveContexts) {
        mtHeapFree(sReceiveContexts);
        sReceiveContexts = 0;
    }
    if (sTable2) {
        mtHeapFree(sTable2);
        sTable2 = 0;
        sTable2Count = 0;
    }
    if (sTable2Callbacks) {
        mtHeapFree(sTable2Callbacks);
        sTable2Callbacks = 0;
    }
    if (sTable2Contexts) {
        mtHeapFree(sTable2Contexts);
        sTable2Contexts = 0;
    }
    sDefaultsSet = 0;
    sReady = 0;
    return 1;
}

void mpsSendDirect(int result, s16 socket) {
    OSLockMutex(&sSendMutex);
    mpsSocketCallback cb = (mpsSocketCallback)sSendCallbacks[socket];
    if (cb) {
        cb(result, socket, sSendContexts[socket]);
    }
    OSUnlockMutex(&sSendMutex);
}

void mpsSendByTable(int result, s16 socket) {
    OSLockMutex(&sSendMutex);
    for (u16 i = 0; i < sSocketCount; i++) {
        if (socket == sSockets[i]) {
            ((mpsSocketCallback)sSendCallbacks[i])(result, socket, sSendContexts[i]);
            break;
        }
    }
    OSUnlockMutex(&sSendMutex);
}

void mpsReceiveDirect(int result, s16 socket) {
    OSLockMutex(&sReceiveMutex);
    mpsSocketCallback cb = (mpsSocketCallback)sReceiveCallbacks[socket];
    if (cb) {
        cb(result, socket, sReceiveContexts[socket]);
    }
    OSUnlockMutex(&sReceiveMutex);
}

void mpsReceiveByTable(int result, s16 socket) {
    OSLockMutex(&sReceiveMutex);
    for (u16 i = 0; i < sSocketCount; i++) {
        if (socket == sSockets[i]) {
            ((mpsSocketCallback)sReceiveCallbacks[i])(result, socket, sReceiveContexts[i]);
            break;
        }
    }
    OSUnlockMutex(&sReceiveMutex);
}

void* mpsGetSendDispatcher() {
    switch (sDefaults.mTableMode) {
    case 0:
        return (void*)mpsSendDirect;
    case 1:
        return (void*)mpsSendByTable;
    }
    return 0;
}

void* mpsGetReceiveDispatcher() {
    switch (sDefaults.mTableMode) {
    case 0:
        return (void*)mpsReceiveDirect;
    case 1:
        return (void*)mpsReceiveByTable;
    }
    return 0;
}

#if defined(MODULE_SERVER)
void mpsListenDispatch(int result, s16 socket, int a, int b) {
    OSLockMutex(&sTable2Mutex);
    for (u16 i = 0; i < sTable2Count; i++) {
        if (socket == sTable2[i]) {
            ((mpsListenCallback)sTable2Callbacks[i])(result, socket, a, b, sTable2Contexts[i]);
            break;
        }
    }
    OSUnlockMutex(&sTable2Mutex);
}
#endif

#if defined(MODULE_SERVER)
void* mpsGetListenDispatcher() {
    return (void*)mpsListenDispatch;
}
#endif

// Brings the link up with the settings, waiting until it is done.
int mpsNetStartBlocking(mpsNetSettings* settings) {
    if (!sInitialized) {
        return 1;
    }
    if (sIfHandle != -1) {
        return 2;
    }
    sSettings = *settings;
    int error;
    if (sDevice == 0x02020000) {
        if (settings->mMode != 0) {
            return 3;
        }
        error = mpsConnectPpp(settings);
        if (error != 0) {
            return error;
        }
        sIfHandle = sPppHandle;
    } else if (sDevice == 0x04020200) {
        switch (settings->mMode) {
        case 1:
            error = mpsConnectPpp(settings);
            if (error != 0) {
                if (AT_LinkUpStatus() != 1) {
                    return 0xC;
                }
                return error;
            }
            sIfHandle = sPppHandle;
            break;
        case 2:
            error = StartEther();
            if (error != 0) {
                return error;
            }
            error = mpsConnectDhcp(settings);
            if (error != 0) {
                if (AT_LinkUpStatus() != 1) {
                    return 0xC;
                }
                return error;
            }
            sIfHandle = sEtherHandle;
            break;
        case 3: {
            error = StartEther();
            if (error != 0) {
                return error;
            }
            WaitMs(10);
            sAddress = settings->mAddress;
            sNetmask = settings->mNetmask;
            sBroadcast = settings->mBroadcast;
            sGateway = settings->mGateway;
            sDns1 = settings->mDns1;
            sDns2 = settings->mDns2;
            sIfHandle = sEtherHandle;
            s64 deadline = (OSGetTime() / OS_TICKS_PER_MS + 5000) * OS_TICKS_PER_MS;
            do {
                OSYieldThread();
                if (settings->mCallback && !settings->mCallback(5, settings->mContext)) {
                    return 4;
                }
                if (OSGetTime() >= deadline) {
                    return 0xC;
                }
            } while (!LinkUpInline());
            if (LinkUpInline() != 1) {
                return 0x14;
            }
            if (settings->mCallback && !settings->mCallback(6, settings->mContext)) {
                return 4;
            }
            break;
        }
        default:
            return 3;
        }
    } else {
        return 0x14;
    }
    if (settings->mC && if_set_opt(sIfHandle, 1, settings->mC)) {
        return 5;
    }
    error = ConfigureInterface();
    if (error != 0) {
        return error;
    }
    error = ConfigureDns();
    if (error) {
        return error;
    }
    return error;
}

// Takes the link down.
u8 mpsNetStop() {
    dns_term();
    if (sIfHandle != -1 && if_down(sIfHandle, 4) == 0) {
        sIfHandle = -1;
    }
    if (sDevice == 0x02020000) {
        StopPpp();
    } else if (sDevice == 0x04020200) {
        switch (sSettings.mMode) {
        case 1:
            StopPpp();
            break;
        case 2:
            ReleaseDhcp();
            StopEther();
            break;
        case 3:
            StopEther();
            break;
        }
    }
    sStatus = 0;
    return 1;
}

// Whether the link is up.
// The same test as LinkUpInline, written with boolean results.
int mpsIsLinkUp() {
    if (sIfHandle == -1) {
        return 0;
    }
    switch (sSettings.mMode) {
    case 0:
    case 1: {
        mpsPppState p;
        memset(&p, 0, 0x38);
        ppp_stat(&p);
        if (p.mState == 4) {
            return 1;
        }
        return 0;
    }
    case 2:
        if (AT_LinkUpStatus() != 1) {
            return 0;
        }
        return DHCP_get_state() == 3 ? 1 : 0;
    case 3:
        return AT_LinkUpStatus() == 1 ? 1 : 0;
    }
    return 0;
}

#if defined(MODULE_SERVER)
void mpsGetAddress(u32* out) {
    *out = sAddress;
}
#endif

#if defined(MODULE_SERVER)
// Our address, dotted.
void mpsGetAddressString(char* out) {
    u32 a = sAddress;
    sprintf(out, "%d.%d.%d.%d", (u8)(a >> 24), (u8)(a >> 16), (u8)(a >> 8), (u8)a);
}
#endif

// Connects with PPPoE, waiting until it is done. It starts PPP itself (as
// StartPppWith does, but storing the options in another order) rather
// than through the inline: a failure returns straight away.
int mpsConnectPpp(mpsNetSettings* s) {
    s16 handle = ppp_init();
    if (handle < 0) {
        return 0x14;
    }
    sPppHandle = handle;
    struct {
        s16 m0;
        s16 m2;
        s16 m4;
        s16 m6;
        u8 unk8[0x40];
        u32 m48;
        u32 m4C;
        u32 m50;
        u32 m54;
        u8 unk58[8];
    } options;
    struct {
        s16 mFlags;
        s16 m2;
        s16 m4;
        u32 mUser;
        u32 mPassword;
        u32 mServiceName;
        u32 m14;
        u8 unk18[0xC];
        s16 mNoAuth;
        s16 mChap;
        s16 mMtu;
        u8 unk2A[0xA];
        s16 m34;
        s16 m36;
        u8 unk38[4];
        s16 mAccomp;
        s16 mPcomp;
        s16 mMagic;
        u8 unk42[0x2A];
    } config;
    memset(&options, 0, 0x60);
    options.m0 = 1;
    options.m2 = 1;
    options.m4 = 1;
    options.m6 = 0;
    options.m48 = 0;
    options.m4C = 0;
    options.m50 = 0;
    options.m54 = 0;
    AT_ReadDebugBuffer(&options, 1);
    memset(&config, 0, 0x6C);
    u32 device = sDevice;
    config.mFlags = 1;
    if (device - 0x04020000 == 0x200) {
        config.mFlags |= 4;
    }
    config.m2 = 4;
    config.m4 = 0;
    config.m14 = 0;
    config.mUser = s->mUser;
    config.mPassword = s->mPassword;
    if (device - 0x02020000 == 0) {
        config.mServiceName = s->mServiceName;
    }
    config.mNoAuth = s->mUseAuth ? 0 : 1;
    config.mChap = s->mUseChap != 0;
    config.mMtu = s->mMtu;
    config.m34 = 4;
    if (device - 0x02020000 == 0) {
        config.m36 = 0x5DC;
    }
    config.mAccomp = s->mNoAccomp ? 0 : 1;
    config.mPcomp = s->mNoPcomp ? 0 : 1;
    config.mMagic = s->mNoMagic ? 0 : 1;
    if (ppp_start(&config) < 0) {
        return 0x14;
    }
    mpsPppState p;
    memset(&p, 0, 0x38);
    u8 waiting = 1;
    int status = 0;
    do {
        OSYieldThread();
        ppp_stat(&p);
        switch (p.mState) {
        case 1:
            status = 1;
            break;
        case 2:
            status = 2;
            break;
        case 3:
            status = 3;
            break;
        case 4:
            status = 6;
            if (p.mResult != 1) {
                return 0x14;
            }
            waiting = 0;
            break;
        case 5:
            return 0x14;
        case 8:
            switch (p.mError) {
            case 0:
                return 0x14;
            case 1:
                return 0x14;
            case 2:
                return 0xB;
            case 3:
                return 0x9;
            case 4:
                return 0x14;
            case 5:
                return 0xD;
            case 6:
                return 0xF;
            case 7:
                return 0xE;
            case 8:
                return 0x8;
            case 9:
                return 0x14;
            case 10:
                return 0xA;
            case 11:
                return 0x14;
            case 12:
                return 0x10;
            case 13:
                return 0x14;
            case 14:
                return 0x11;
            case 15:
            case 16:
            case 17:
            case 18:
                return 0x12;
            default:
                return 0x14;
            }
        case 9:
        case 10:
            break;
        }
        if (s->mCallback && !s->mCallback(status, s->mContext)) {
            StopPpp();
            return 4;
        }
    } while (waiting);
    sAddress = p.mAddress;
    sNetmask = 0;
    sBroadcast = 0;
    u32 dns1 = s->mDns1;
    if (!dns1) {
        dns1 = p.mDns1;
    }
    sDns1 = dns1;
    u32 dns2 = s->mDns2;
    if (!dns2) {
        dns2 = p.mDns2;
    }
    sDns2 = dns2;
    return 0;
}

// Connects with DHCP, waiting until it is done.
int mpsConnectDhcp(mpsNetSettings* s) {
    if (DHCP_init(sEtherHandle)) {
        return 0x14;
    }
    if (s->mHostName && DHCP_hostname(s->mHostName)) {
        return 0x14;
    }
    if (DHCP_request_nb(0, 0, 86400, 0, &sAddress, &sNetmask, &sBroadcast, 10)) {
        return 0x14;
    }
    int status = 0;
    for (;;) {
        OSYieldThread();
        int state = DHCP_timer();
        switch (state) {
        case 0:
            status = 1;
            break;
        case 1:
        case 2:
            status = 4;
            break;
        case 3:
            if (DHCP_get_gateway(0, &sGateway) != 0) {
                return 0x14;
            }
            if (DHCP_get_dns(0, 0, &sDns1, &sDns2) != 0) {
                return 0x14;
            }
            status = 6;
            break;
        case 4:
        case 5:
        case 6:
            return 0x14;
        case -1:
            return 0x13;
        case -2:
            return 0x13;
        }
        if (s->mCallback && !s->mCallback(status, s->mContext)) {
            ReleaseDhcp();
            return 4;
        }
        if (status == 6) {
            return 0;
        }
    }
}

// (Kept out of line.)
u8 mpsReleaseDhcp() {
    return ReleaseDhcpInline();
}

// Resolves a dotted address or a host name.
u8 mpsResolve(const char* host, void* out) {
    struct Address {
        u32 mLength;
        u32 mAddress;
    };
    if (!host) {
        return 0;
    }
    u32 length = strlen(host);
    int a, b, c, d;
    if (length >= 7 && length <= 15 && sscanf(host, "%d.%d.%d.%d", &a, &b, &c, &d) == 4 && a >= 0 && a <= 255 &&
        b >= 0 && b <= 255 && c >= 0 && c <= 255 && d >= 0 && d <= 255) {
        ((Address*)out)->mLength = 4;
        ((Address*)out)->mAddress = (a << 24) | (b << 16) | (c << 8) | d;
        return 1;
    }
    s16 handle = dns_open_addr(host, strlen(host), 4);
    if (handle < 0) {
        return 0;
    }
    s16 count = 1;
    s16 namelen = 0;
    s16 result;
    do {
        OSYieldThread();
        result = dns_get_addr(handle, out, &count, 0, &namelen, (void*)-1);
    } while (result == -1);
    if (result != 0) {
        dns_close(handle);
        return 0;
    }
    dns_close(handle);
    return 1;
}

u8 mpsSetSendCallback(s16 socket, void* cb, void* ctx) {
    OSLockMutex(&sSendMutex);
    switch (sDefaults.mTableMode) {
    case 0:
        sSendCallbacks[socket] = cb;
        sSendContexts[socket] = ctx;
        break;
    case 1: {
        s16* sockets = sSockets;
        u16 i;
        for (i = 0; i < sSocketCount; i++) {
            if (socket == sockets[i]) {
                break;
            }
        }
        if (i == sSocketCount) {
            for (i = 0; i < sSocketCount; i++) {
                if (sockets[i] == -1) {
                    break;
                }
            }
            if (i != sSocketCount) {
                sockets[i] = socket;
            } else {
                OSUnlockMutex(&sSendMutex);
                return 0;
            }
        }
        sSendCallbacks[i] = cb;
        sSendContexts[i] = ctx;
        break;
    }
    }
    OSUnlockMutex(&sSendMutex);
    return 1;
}

u8 mpsRemoveSendCallback(s16 socket) {
    OSLockMutex(&sSendMutex);
    switch (sDefaults.mTableMode) {
    case 0:
        sSendCallbacks[socket] = 0;
        sSendContexts[socket] = 0;
        break;
    case 1: {
        u16 i;
        s16* sockets = sSockets;
        for (i = 0; i < sSocketCount; i++) {
            if (socket == sockets[i]) {
                break;
            }
        }
        if (i == sSocketCount) {
            OSUnlockMutex(&sSendMutex);
            return 0;
        }
        sSendCallbacks[i] = 0;
        sSendContexts[i] = 0;
        if (!sReceiveCallbacks[i] && !sReceiveContexts[i]) {
            sSockets[i] = -1;
        }
        break;
    }
    }
    OSUnlockMutex(&sSendMutex);
    return 1;
}

u8 mpsSetReceiveCallback(s16 socket, void* cb, void* ctx) {
    OSLockMutex(&sReceiveMutex);
    switch (sDefaults.mTableMode) {
    case 0:
        sReceiveCallbacks[socket] = cb;
        sReceiveContexts[socket] = ctx;
        break;
    case 1: {
        s16* sockets = sSockets;
        u16 i;
        for (i = 0; i < sSocketCount; i++) {
            if (socket == sockets[i]) {
                break;
            }
        }
        if (i == sSocketCount) {
            for (i = 0; i < sSocketCount; i++) {
                if (sockets[i] == -1) {
                    break;
                }
            }
            if (i != sSocketCount) {
                sockets[i] = socket;
            } else {
                OSUnlockMutex(&sReceiveMutex);
                return 0;
            }
        }
        sReceiveCallbacks[i] = cb;
        sReceiveContexts[i] = ctx;
        break;
    }
    }
    OSUnlockMutex(&sReceiveMutex);
    return 1;
}

u8 mpsRemoveReceiveCallback(s16 socket) {
    OSLockMutex(&sReceiveMutex);
    switch (sDefaults.mTableMode) {
    case 0:
        sReceiveCallbacks[socket] = 0;
        sReceiveContexts[socket] = 0;
        break;
    case 1: {
        u16 i;
        s16* sockets = sSockets;
        for (i = 0; i < sSocketCount; i++) {
            if (socket == sockets[i]) {
                break;
            }
        }
        if (i == sSocketCount) {
            OSUnlockMutex(&sReceiveMutex);
            return 0;
        }
        sReceiveCallbacks[i] = 0;
        sReceiveContexts[i] = 0;
        if (!sSendCallbacks[i] && !sSendContexts[i]) {
            sSockets[i] = -1;
        }
        break;
    }
    }
    OSUnlockMutex(&sReceiveMutex);
    return 1;
}

#if defined(MODULE_SERVER)
u8 mpsSetListenCallback(s16 socket, void* cb, void* ctx) {
    OSLockMutex(&sTable2Mutex);
    u16 i;
    for (i = 0; i < sTable2Count; i++) {
        if (socket == sTable2[i]) {
            break;
        }
    }
    if (i == sTable2Count) {
        for (i = 0; i < sTable2Count; i++) {
            if (sTable2[i] == -1) {
                break;
            }
        }
        if (i != sTable2Count) {
            sTable2[i] = socket;
        } else {
            OSUnlockMutex(&sTable2Mutex);
            return 0;
        }
    }
    sTable2Callbacks[i] = cb;
    sTable2Contexts[i] = ctx;
    OSUnlockMutex(&sTable2Mutex);
    return 1;
}
#endif

#if defined(MODULE_SERVER)
// The listening sockets' callbacks (the third table).
u8 mpsRemoveListenCallback(s16 socket) {
    OSLockMutex(&sTable2Mutex);
    u16 i;
    for (i = 0; i < sTable2Count; i++) {
        if (socket == sTable2[i]) {
            break;
        }
    }
    if (i == sTable2Count) {
        OSUnlockMutex(&sTable2Mutex);
        return 0;
    }
    sTable2Callbacks[i] = 0;
    sTable2Contexts[i] = 0;
    sTable2[i] = -1;
    OSUnlockMutex(&sTable2Mutex);
    return 1;
}
#endif

// Starts bringing the link up with the settings.
int mpsNetStart(mpsNetSettings* settings) {
    if (!sInitialized) {
        return 1;
    }
    if (sIfHandle != -1) {
        return 2;
    }
    sSettings = *settings;
    int error;
    if (sDevice == 0x02020000) {
        if (settings->mMode != 0) {
            return 3;
        }
        error = StartPpp();
        if (error != 0) {
            return error;
        }
        sIfHandle = sPppHandle;
    } else if (sDevice == 0x04020200) {
        switch (settings->mMode) {
        case 1:
            error = StartPpp();
            if (error != 0) {
                return error;
            }
            sIfHandle = sPppHandle;
            break;
        case 2:
            error = StartEther();
            if (error != 0) {
                return error;
            }
            WaitMs(10);
            error = StartDhcp(&sSettings);
            if (error != 0) {
                return error;
            }
            sIfHandle = sEtherHandle;
            break;
        case 3:
            error = StartEther();
            if (error != 0) {
                return error;
            }
            WaitMs(10);
            sAddress = settings->mAddress;
            sNetmask = settings->mNetmask;
            sBroadcast = settings->mBroadcast;
            sGateway = settings->mGateway;
            sDns1 = settings->mDns1;
            sDns2 = settings->mDns2;
            sIfHandle = sEtherHandle;
            sDeadline = (OSGetTime() / OS_TICKS_PER_MS + 5000) * OS_TICKS_PER_MS;
            break;
        default:
            return 3;
        }
    } else {
        return 0x14;
    }
    return 0;
}

// Polls the link coming up (0 fine so far, else the error).
int mpsNetPoll() {
    int error = 0;
    switch (sSettings.mMode) {
    case 0:
        error = PollPpp();
        break;
    case 1:
        error = PollPpp();
        break;
    case 2:
        error = WaitDhcp();
        break;
    case 3:
        error = PollStatic();
        break;
    }
    if (sStatus == 6) {
        mpsNetSettings* s = &sSettings;
        if (s->mC && if_set_opt(sIfHandle, 1, s->mC)) {
            return 5;
        }
        error = ConfigureInterface();
        if (error != 0) {
            return error;
        }
        error = ConfigureDns();
    }
    return error;
}

static int StartPpp() {
    return StartPppWith(&sSettings);
}

// Waits on PPP.
#pragma push
#pragma opt_dead_assignments off
static int PollPpp() {
    OSYieldThread();
    mpsPppState p;
    ppp_stat(&p);
    switch (p.mState) {
    case 1:
        sStatus = 1;
        break;
    case 2:
        sStatus = 2;
        break;
    case 3:
        sStatus = 3;
        break;
    case 4:
        sStatus = 6;
        if (p.mResult != 1) {
            return 0x14;
        }
        TakePppAddress(&p);
        break;
    case 5:
        sStatus = 0;
        return 0x14;
    case 8:
        sStatus = 0;
        switch (p.mError) {
        case 0:
            return 0x14;
        case 1:
            return 0x14;
        case 2:
            return 0xB;
        case 3:
            return 0x9;
        case 4:
            return 0x14;
        case 5:
            return 0xD;
        case 6:
            return 0xF;
        case 7:
            return 0xE;
        case 8:
            return 0x8;
        case 9:
            return 0x14;
        case 10:
            return 0xA;
        case 11:
            return 0x14;
        case 12:
            return 0x10;
        case 13:
            return 0x14;
        case 14:
            return 0x11;
        case 15:
        case 16:
        case 17:
        case 18:
            return 0x12;
        default:
            return 0x14;
        }
    case 9:
    case 10:
        break;
    }
    mpsNetSettings* s = &sSettings;
    if (s->mCallback && !s->mCallback(sStatus, s->mContext)) {
        StopPpp();
        return 4;
    }
    if (sStatus == 6) {
        TakePppAddress(&p);
    }
    return 0;
}
#pragma pop

// (Kept out of line, unused.)
static int PollDhcp() {
    return WaitDhcp();
}

