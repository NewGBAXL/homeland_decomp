// main.dol 0x80021170-0x800214A8: the network settings read from the
// system's network configuration (NETCFG, src/netcfg): connection type,
// DHCP host name, PPPoE user and password, or a static address. The client's
// CNetStartupTask reads the global copy (lbl_8017C848) field by field. Names
// are guesses.

extern "C" {
char* strcpy(char* dst, const char* src);
// The network configuration library (0x8006CDF8 onwards).
void NETCFGInit(void);
int NETCFGSetConfigData(int a);
void NETCFGGetConnectionType(u8* type);
void NETCFGGetDnsAddress(int index, u32* out);
void NETCFGGetConnectionId(char** out);
void NETCFGGetConnectionPassword(char** out);
void NETCFGGetMtu(u32* out);
void NETCFGGetIpAddress(u32* out);
void NETCFGGetNetmask(u32* out);
void NETCFGGetDefaultRouter(u32* out);
void NETCFGGetDhcpHostname(char** out);
void NETCFGGetPppoeServiceName(char** out);
}

class NetSettings {
public:
    NetSettings();
    void Clear();
    bool NeedsPassword();
    void SetPassword(const char* password);
    void ClearPassword();
    void Load(int a);
    int GetMode();

    /* 0x000 */ u8 mType; // 0: DHCP, 1: PPPoE, 2: static, 3: none
    /* 0x004 */ u32 m4;
    /* 0x008 */ u32 m8;
    /* 0x00C */ u32 mC;
    /* 0x010 */ char mHostName[0x101];
    /* 0x111 */ char mUser[0x101];
    /* 0x212 */ char mPassword[0x101];
    /* 0x313 */ u8 mPasswordSaved; // the password came from the configuration
    /* 0x314 */ char mServiceName[0x104];
    /* 0x418 */ u32 mAddress;
    /* 0x41C */ u32 mNetmask;
    /* 0x420 */ u32 mGateway;
    /* 0x424 */ u8 mLoaded;
};

extern "C" int fn_80021388(NetSettings* settings);

NetSettings::NetSettings() {
    Clear();
}

void NetSettings::Clear() {
    mType = 0;
    m4 = 0;
    m8 = 0;
    mC = 0;
    mHostName[0] = 0;
    mUser[0] = 0;
    mPassword[0] = 0;
    mServiceName[0] = 0;
    mPasswordSaved = 0;
    mAddress = 0;
    mNetmask = 0;
    mGateway = 0;
    mLoaded = 0;
}

bool NetSettings::NeedsPassword() {
    return mType == 1 && mPassword[0] == 0;
}

void NetSettings::SetPassword(const char* password) {
    if (mPasswordSaved) {
        while (true) {
        }
    }
    strcpy(mPassword, password);
}

void NetSettings::ClearPassword() {
    if (!mPasswordSaved) {
        mPassword[0] = 0;
    }
}

void NetSettings::Load(int a) {
    NETCFGInit();
    Clear();
    if (NETCFGSetConfigData(a) == -1) {
        return;
    }
    NETCFGGetConnectionType(&mType);
    NETCFGGetMtu(&mC);
    NETCFGGetDnsAddress(0, &m4);
    NETCFGGetDnsAddress(1, &m8);
    char* str;
    switch (mType) {
    case 0:
        NETCFGGetDhcpHostname(&str);
        strcpy(mHostName, str);
        break;
    case 1:
        NETCFGGetConnectionId(&str);
        strcpy(mUser, str);
        NETCFGGetConnectionPassword(&str);
        strcpy(mPassword, str);
        mPasswordSaved = mPassword[0] != 0;
        NETCFGGetPppoeServiceName(&str);
        strcpy(mServiceName, str);
        break;
    case 2:
        NETCFGGetIpAddress(&mAddress);
        NETCFGGetNetmask(&mNetmask);
        NETCFGGetDefaultRouter(&mGateway);
        break;
    case 3:
        return;
    }
    mLoaded = 1;
}

extern "C" int fn_80021388(NetSettings* settings) {
    switch (settings->mType) {
    case 2:
        return 3;
    case 1:
        return 1;
    case 0:
        return 2;
    case 3:
        return 0;
    default:
        return 2;
    }
}
