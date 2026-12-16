// The server's network system (server.rel; the network library, GC/1.3):
// mpsPlayerServerSystem, the singleton (gServerSystem) that listens for
// player connections, runs each through its handshake states and passes
// their messages to the game (an mpsGameObject), while keeping its own link
// to the master server. This unit: setup, teardown and the update loop.
// Placeholder names.
// NONMATCHING: draft.
#include "types.h"
#define MPSCOMM_STATES_OUT_OF_CLASS
#include "game/mpsServerSystem.h"

#pragma readonly_strings on

extern "C" {
void* memset(void* dst, int c, u32 n);
s64 OSGetTime();
int rand();
void srand(u32 seed);
void fn_80017E38(void* p); // operator delete (main.dol)
// The library heap (mpsPSCipherManager.cpp).
void fn_4_EE214();
u32 fn_4_EE23C(void* mem, u32 size);
u32 fn_4_EE270();
}
#define mtHeapRelease fn_4_EE214
#define mtHeapInit fn_4_EE23C
#define mtHeapGetSize fn_4_EE270

mpsServerConfig gServerConfig;
u8 gServerConfigSet;
u8 gServerConfigured;
mpsPlayerServerSystem* gServerSystem;

void mpsPlayerServerSystem::GetLocalAddressString(char* out) {
    mpsGetAddressString(out);
}

void mpsPlayerServerSystem::GetLocalAddress(u32* out) {
    mpsGetAddress(out);
}

// (Init's member-pointer constants come before Update's: these inlines are
// defined first.)
static inline void ResetClientState(mpsPlayerServerSystem::ClientState* state) {
    *state = &mpsPlayerServerSystem::StateClientPlain;
}
static inline void ResetLinkState(mpsPlayerServerSystem* sys) {
    sys->mState = &mpsPlayerServerSystem::StateNone;
}

// Accepts a connection, runs every client's state, then the link's.
void mpsPlayerServerSystem::Update() {
    if (mTimers) {
        mTimer.mNow = OSGetTime();
    }
    mpsCommunicationModule* session;
    if (mListener.mListening == 1) {
        if (!mListener.mIdle) {
            session = 0;
        } else {
            session = mListener.Poll();
        }
    } else {
        session = 0;
    }
    if (session) {
        if (mFree.mHead != mFree.mTail) {
            u16 id = mFree.Pop();
            mClients[id] = session;
            session->SetCallback(0, (void*)ClientCallback, (void*)(u32)id);
            session->mB4 = 0;
            if (mTimeout) {
                mTimer.Set(id, mTimeout, 0);
            }
            mClientStates[id] = &mpsPlayerServerSystem::StateClientConnected;
        } else {
            session->Close();
            mListener.Release(session);
        }
    }
    for (u16 i = 0; i < mMaxClients; i++) {
        mpsCommunicationModule* c = mClients[i];
        if (c) {
            (this->*mClientStates[i])(i);
            if (c->mStatus == 0) {
                c->Close();
                if (mTimeout) {
                    mTimer.Clear(i);
                }
                if (mCiphers && mRekeyWait[i]) {
                    mRekeying--;
                    mRekeyWait[i] = 0;
                }
                mClients[i] = 0;
                mListener.Release(c);
                if (mClientStates[i] == &mpsPlayerServerSystem::StateClientPlain || mClientStates[i] == &mpsPlayerServerSystem::StateClientRun) {
                    mGame->OnClientLeave(i);
                    Announce(i);
                } else {
                    mFree.Push(i);
                }
                mClientStates[i] = &mpsPlayerServerSystem::StateClientNone;
                Acked(i);
            }
        }
    }
    if (mCiphers) {
        if (mRekeyIdle) {
            UpdateRekey();
        } else if (!mRekeying) {
            mCiphers->Rekey();
            mRekeyIdle = 1;
        }
    }
    (this->*mState)();
    if (mState != &mpsPlayerServerSystem::StateNone && mLink.mStatus == 0) {
        if (mKeepAlive) {
            mTimer.Clear(mKeepAliveTimer);
        }
        if (mState == &mpsPlayerServerSystem::StateLinkPlain || mState == &mpsPlayerServerSystem::StateLinkRun) {
            mGame->OnLinkLost();
        } else if (mState == &mpsPlayerServerSystem::StateLinkHello || mState == &mpsPlayerServerSystem::StateLinkAnswer) {
            mGame->OnLinkDown();
        }
        mState = &mpsPlayerServerSystem::StateNone;
    }
    if (mTickTimer != 0xFFFF && mTimer.Expired(mTickTimer)) {
        mGame->Unk10();
    }
}

void mpsPlayerServerSystem::StateClientNone(u16 id) {}

void mpsPlayerServerSystem::Term() {
    int i;
    if (mRekeyWait) {
        mtHeapFree(mRekeyWait);
        mRekeyWait = 0;
    }
    if (mLinkBuffer) {
        mtHeapFree(mLinkBuffer);
        mLinkBuffer = 0;
    }
    if (mLinkPlain) {
        mtHeapFree(mLinkPlain);
        mLinkPlain = 0;
    }
    if (mLinkCipher) {
        delete mLinkCipher;
        mLinkCipher = 0;
    }
    if (mLinkKeyData) {
        mtHeapFree(mLinkKeyData);
        mLinkKeyData = 0;
    }
    if (mLinkKey) {
        delete mLinkKey;
        mLinkKey = 0;
    }
    if (mLinkSendKey) {
        delete mLinkSendKey;
        mLinkSendKey = 0;
    }
    if (mLinkRecvKey) {
        delete mLinkRecvKey;
        mLinkRecvKey = 0;
    }
    mLink.Close();
    if (mF8) {
        fn_80017E38(mF8);
        mF8 = 0;
    }
    if (mHelloSizes) {
        mtHeapFree(mHelloSizes);
        mHelloSizes = 0;
    }
    if (mHellos) {
        for (i = 0; i < mMaxClients; i++) {
            mtHeapFree(mHellos[i]);
        }
        mtHeapFree(mHellos);
        mHellos = 0;
    }
    if (mCipherBuffer) {
        mtHeapFree(mCipherBuffer);
        mCipherBuffer = 0;
    }
    if (mCiphers) {
        delete mCiphers;
        mCiphers = 0;
    }
    mWriter.Detach();
    if (mBuffer) {
        mtHeapFree(mBuffer);
        mBuffer = 0;
    }
    if (mMessage) {
        mMessages->Release(mMessage);
        mMessage = 0;
    }
    if (!mA0) {
        delete mMessages;
        mMessages = 0;
    }
    if (mClientStates) {
        mtHeapFree(mClientStates);
        mClientStates = 0;
    }
    if (mClients) {
        for (i = 0; i < mMaxClients; i++) {
            if (mClients[i]) {
                mClients[i]->Close();
                mListener.Release(mClients[i]);
                mClients[i] = 0;
            }
        }
        mtHeapFree(mClients);
        mClients = 0;
    }
    mListener.Stop();
    if (mPending) {
        for (i = 0; i < mMaxClients; i++) {
            mtHeapFree(mPending[i]);
        }
        mtHeapFree(mPending);
        mPending = 0;
    }
    u16 timers = 0;
    if (mTimeout) {
        timers = mMaxClients;
    }
    if (mTickTimer != 0xFFFF) {
        timers++;
    }
    if (mKeepAliveTimer != 0xFFFF) {
        timers++;
    }
    if (mRekeyTimer != 0xFFFF) {
        timers++;
    }
    for (i = 0; i < timers; i++) {
        mTimer.Clear(i);
    }
    mpsNetTerm();
    mtHeapRelease();
    gServerConfigured = 0;
    gServerConfigSet = 0;
}

u8 mpsPlayerServerSystem::Init() {
    int i;
    if (!gServerConfigured) {
        return 0;
    }
    srand((u32)this * (u32)OSGetTime());
    if (!mpsNetInit()) {
        return 0;
    }
    mGame = gServerConfig.mGame;
    if (!mGame) {
        return 0;
    }
    u16 timers = 0;
    if (gServerConfig.mTimeout) {
        timers = gServerConfig.mMaxClients;
    }
    if (gServerConfig.mTickRate) {
        timers++;
    }
    if (gServerConfig.mKeepAlive) {
        timers++;
    }
    if (gServerConfig.mCipher && gServerConfig.mRekey) {
        timers++;
    }
    if (timers) {
        if (!mTimer.Create(timers)) {
            return 0;
        }
        mTimers = 1;
    }
    u16 next = 0;
    if (gServerConfig.mTimeout) {
        next = gServerConfig.mMaxClients;
    }
    if (gServerConfig.mTickRate) {
        mTickTimer = next++;
        mTimer.Set(mTickTimer, 1000 / gServerConfig.mTickRate, 1);
    }
    mKeepAlive = gServerConfig.mKeepAlive * 1000;
    if (mKeepAlive) {
        mKeepAliveTimer = next++;
    }
    if (gServerConfig.mCipher && gServerConfig.mRekey) {
        mRekeyTimer = next;
        mTimer.Set(mRekeyTimer, gServerConfig.mRekey * 1000, 1);
    }
    u32 maxMessage = gServerConfig.mMaxMessage;
    if (gServerConfig.mCipher) {
        maxMessage += 8;
        if (maxMessage & 7) {
            maxMessage = ((maxMessage >> 3) + 1) << 3;
        }
        maxMessage += 4;
        u32 n = gServerConfig.mSendKeyLength + 10 + gServerConfig.mRecvKeyLength;
        if (n & 7) {
            n = (u16)(((n >> 3) + 1) << 3);
        }
        n += 2;
        if (maxMessage < n) {
            maxMessage = n;
        }
    }
    u32 linkMaxMessage = gServerConfig.mLinkMaxMessage;
    if (gServerConfig.mLinkCipher) {
        linkMaxMessage += 8;
        if (linkMaxMessage & 7) {
            linkMaxMessage = ((linkMaxMessage >> 3) + 1) << 3;
        }
        linkMaxMessage += 2;
        u32 n = Align8(gServerConfig.mLinkSendKeyLength + 10 + gServerConfig.mLinkRecvKeyLength) + 2;
        if (linkMaxMessage < n) {
            linkMaxMessage = n;
        }
    }
    mMaxClients = gServerConfig.mMaxClients;
    if (!mMaxClients) {
        return 0;
    }
    if (!mFree.Create(mMaxClients)) {
        return 0;
    }
    for (i = 0; i < mMaxClients; i++) {
        mFree.Push(i);
    }
    mPending = (u8**)mtHeapAlloc(mMaxClients * 4);
    if (!mPending) {
        return 0;
    }
    for (i = 0; i < mMaxClients; i++) {
        u8* row = (u8*)mtHeapAlloc(mMaxClients);
        if (!row) {
            return 0;
        }
        for (u16 j = 0; j < mMaxClients; j++) {
            row[j] = 0;
        }
        mPending[i] = row;
    }
    if (!mListener.Create(gServerConfig.mMaxClients, gServerConfig.mSendSize, gServerConfig.mRecvSize, maxMessage)) {
        return 0;
    }
    mClients = (mpsCommunicationModule**)mtHeapAlloc(mMaxClients * 4);
    if (!mClients) {
        return 0;
    }
    for (i = 0; i < mMaxClients; i++) {
        mClients[i] = 0;
    }
    mClientStates = (ClientState*)mtHeapAlloc(mMaxClients * sizeof(ClientState));
    if (!mClientStates) {
        return 0;
    }
    for (i = 0; i < mMaxClients; i++) {
        ResetClientState(&mClientStates[i]);
    }
    mMessages = new mpsUniMessageFactory<mpsGameMessage>;
    if (!mMessages) {
        return 0;
    }
    if (!((mpsUniMessageFactory<mpsGameMessage>*)mMessages)->Make(gServerConfig.mMessageCount, gServerConfig.mMaxMessage)) {
        return 0;
    }
    mA0 = 0;
    mTimeout = gServerConfig.mTimeout * 1000;
    mMessage = (mpsGameMessage*)mMessages->Create(0);
    if (!mMessage) {
        return 0;
    }
    mBufferSize = gServerConfig.mMaxMessage;
    mBuffer = (u8*)mtHeapAlloc(mBufferSize);
    if (!mBuffer) {
        return 0;
    }
    mWriter.Attach(mBuffer, mBufferSize);
    if (gServerConfig.mCipher) {
        mCiphers = new mpsPSCipherManager;
        if (!mCiphers) {
            return 0;
        }
        if (!mCiphers->Setup(gServerConfig.mMaxClients, gServerConfig.mKey, gServerConfig.mKeyLength, gServerConfig.mSendKeyLength,
                             gServerConfig.mRecvKeyLength, gServerConfig.mMaxMessage, gServerConfig.mPlainIds, gServerConfig.mPlainCount)) {
            return 0;
        }
        mCipherBufferSize = maxMessage;
        mCipherBuffer = (u8*)mtHeapAlloc(mCipherBufferSize);
        if (!mCipherBuffer) {
            return 0;
        }
        mHellos = (u8**)mtHeapAlloc(gServerConfig.mMaxClients * 4);
        if (!mHellos) {
            return 0;
        }
        u16 helloSize = gServerConfig.mSendKeyLength + 10 + gServerConfig.mRecvKeyLength;
        if (helloSize % 8) {
            helloSize = ((helloSize >> 3) + 1) << 3;
        }
        helloSize += 2;
        for (i = 0; i < gServerConfig.mMaxClients; i++) {
            mHellos[i] = (u8*)mtHeapAlloc(helloSize);
            if (!mHellos[i]) {
                return 0;
            }
        }
        mHelloSizes = (u16*)mtHeapAlloc(gServerConfig.mMaxClients * 2);
        if (!mHelloSizes) {
            return 0;
        }
        mRekeyWait = (u8*)mtHeapAlloc(gServerConfig.mMaxClients);
        if (!mRekeyWait) {
            return 0;
        }
        for (i = 0; i < gServerConfig.mMaxClients; i++) {
            mRekeyWait[i] = 0;
        }
    }
    if (!mLink.Create(gServerConfig.mLinkSendSize, gServerConfig.mLinkRecvSize, linkMaxMessage)) {
        return 0;
    }
    mLink.SetCallback(0, (void*)LinkCallback, 0);
    ResetLinkState(this);
    if (!mLinkMessages.Make(gServerConfig.mLinkMessageCount, gServerConfig.mLinkMaxMessage)) {
        return 0;
    }
    if (gServerConfig.mLinkCipher) {
        mLinkKey = new mtBlowfishCipherModule;
        if (!mLinkKey) {
            return 0;
        }
        if (!mLinkKey->Create(gServerConfig.mLinkKeyLength)) {
            return 0;
        }
        if (!mLinkKey->SetKey(gServerConfig.mLinkKey, gServerConfig.mLinkKeyLength)) {
            return 0;
        }
        mLinkSendKey = new mtBlowfishCipherModule;
        if (!mLinkSendKey) {
            return 0;
        }
        if (!mLinkSendKey->Create(gServerConfig.mLinkSendKeyLength)) {
            return 0;
        }
        mLinkRecvKey = new mtBlowfishCipherModule;
        if (!mLinkRecvKey) {
            return 0;
        }
        if (!mLinkRecvKey->Create(gServerConfig.mLinkRecvKeyLength)) {
            return 0;
        }
        mLinkCipher = new mpsCipherManager;
        if (!mLinkCipher) {
            return 0;
        }
        if (!mLinkCipher->Setup(mLinkKey, mLinkSendKey, mLinkRecvKey, gServerConfig.mLinkSendKeyLength,
                                gServerConfig.mLinkRecvKeyLength, gServerConfig.mLinkMaxMessage)) {
            return 0;
        }
        mLinkKeyLength = gServerConfig.mLinkSendKeyLength;
        mLinkKeyData = (u8*)mtHeapAlloc(mLinkKeyLength);
        for (i = 0; i < mLinkKeyLength; i++) {
            mLinkKeyData[i] = rand() % 256;
        }
        if (!mLinkCipher->SetSendKey(mLinkKeyData, mLinkKeyLength)) {
            return 0;
        }
        if (gServerConfig.mLinkPlainIds && gServerConfig.mLinkPlainCount) {
            mLinkPlainMin = 0xFFFF;
            mLinkPlainMax = 0;
            for (i = 0; i < gServerConfig.mLinkPlainCount; i++) {
                u16 id = gServerConfig.mLinkPlainIds[i];
                if (id < mLinkPlainMin) {
                    mLinkPlainMin = id;
                }
                if (mLinkPlainMax < id) {
                    mLinkPlainMax = id;
                }
            }
            mLinkPlain = (u8*)mtHeapAlloc(mLinkPlainMax - mLinkPlainMin + 1);
            if (!mLinkPlain) {
                return 0;
            }
            for (int i = mLinkPlainMin; i <= mLinkPlainMax; i++) {
                mLinkPlain[i - mLinkPlainMin] = 0;
            }
            for (i = 0; i < gServerConfig.mLinkPlainCount; i++) {
                mLinkPlain[gServerConfig.mLinkPlainIds[i] - mLinkPlainMin] = 1;
            }
        } else {
            mLinkPlainMin = 0;
            mLinkPlainMax = 0;
            mLinkPlain = 0;
        }
        mLinkBufferSize = linkMaxMessage;
        mLinkBuffer = (u8*)mtHeapAlloc(mLinkBufferSize);
        if (!mLinkBuffer) {
            return 0;
        }
    }
    return 1;
}

void mpsPlayerServerSystem::StateNone() {}

extern "C" void fn_4_E9504() {
    if (gServerSystem) {
        delete gServerSystem;
        gServerSystem = 0;
    }
}

extern "C" mpsPlayerServerSystem* fn_4_E9558() {
    if (gServerSystem) {
        return 0;
    }
    gServerSystem = new mpsPlayerServerSystem;
    if (!gServerSystem->Init()) {
        if (gServerSystem) {
            delete gServerSystem;
            gServerSystem = 0;
        }
        return 0;
    }
    return gServerSystem;
}

extern "C" int fn_4_E9608(void* mem, u32 size) {
    return mtHeapInit(mem, size) != 0;
}

extern "C" u32 fn_4_E9634() {
    return mtHeapGetSize();
}

#pragma push
#pragma opt_common_subs off
extern "C" u8 fn_4_E9654(const mpsServerConfig* config) {
    if (gServerConfigured) {
        return 0;
    }
    gServerConfig = *config;
    if (!config->mMaxClients) {
        return 0;
    }
    mpsNetDefaults net;
    mpsNetGetDefaults(&net);
    net.mOnline = gServerConfig.mNetMode != 0;
    net.mLocal = gServerConfig.mNetMode == 0 || gServerConfig.mNetMode == 1;
    net.m2 = 1;
    net.mSocketMax = gServerConfig.mMaxClients + 3;
    net.m8 = gServerConfig.mNet4;
    net.m14 = gServerConfig.mNet8;
    net.mTableMode = 0;
    net.mTable2Size = 1;
    if (!mpsNetConfigure(&net)) {
        return 0;
    }
    u16 timers = 0;
    if (gServerConfig.mTimeout) {
        timers = gServerConfig.mMaxClients;
    }
    if (gServerConfig.mTickRate) {
        timers++;
    }
    if (gServerConfig.mKeepAlive) {
        timers++;
    }
    if (gServerConfig.mCipher && gServerConfig.mRekey) {
        timers++;
    }
    if (timers) {
        mtIntervalTimer::Reserve(timers);
    }
    mtHeapReserve(sizeof(mpsPlayerServerSystem));
    if (!gServerConfig.mMaxMessage) {
        return 0;
    }
    u32 maxMessage = gServerConfig.mMaxMessage;
    if (gServerConfig.mCipher) {
        maxMessage = Align8(maxMessage + 8) + 4;
        u32 n = Align8((u16)(gServerConfig.mSendKeyLength + gServerConfig.mRecvKeyLength + 10)) + 2;
        if (maxMessage < n) {
            maxMessage = n;
        }
    }
    if (maxMessage >= 0xFFFE) {
        return 0;
    }
    if (!gServerConfig.mLinkMaxMessage) {
        return 0;
    }
    u32 linkMaxMessage = gServerConfig.mLinkMaxMessage;
    if (gServerConfig.mLinkCipher) {
        linkMaxMessage = Align8(linkMaxMessage + 8) + 2;
        u32 n = Align8(gServerConfig.mLinkSendKeyLength + gServerConfig.mLinkRecvKeyLength + 10) + 2;
        if (linkMaxMessage < n) {
            linkMaxMessage = n;
        }
    }
    if (linkMaxMessage >= 0xFFFE) {
        return 0;
    }
    if (gServerConfig.mSendSize < maxMessage + 2 || gServerConfig.mRecvSize < maxMessage + 2 ||
        gServerConfig.mLinkSendSize < linkMaxMessage + 2 || gServerConfig.mLinkRecvSize < linkMaxMessage + 2) {
        return 0;
    }
    mtQueue<u16>::Reserve(gServerConfig.mMaxClients);
    mtHeapReserve(gServerConfig.mMaxClients * 4);
    for (u16 i = 0; i < gServerConfig.mMaxClients; i++) {
        mtHeapReserve(gServerConfig.mMaxClients);
    }
    mpsListenModule::Reserve(gServerConfig.mMaxClients, gServerConfig.mSendSize, gServerConfig.mRecvSize, maxMessage);
    mtHeapReserve(gServerConfig.mMaxClients * 4);
    mtHeapReserve(gServerConfig.mMaxClients * sizeof(mpsPlayerServerSystem::ClientState));
    mtHeapReserve(sizeof(mpsUniMessageFactory<mpsGameMessage>));
    mpsUniMessageFactory<mpsGameMessage>::Reserve(gServerConfig.mMessageCount, gServerConfig.mMaxMessage);
    mtHeapReserve(gServerConfig.mMaxMessage);
    if (gServerConfig.mCipher) {
        if (!gServerConfig.mKey || !gServerConfig.mKeyLength || !gServerConfig.mSendKeyLength || !gServerConfig.mRecvKeyLength) {
            return 0;
        }
        mpsPSCipherManager::Reserve(gServerConfig.mMaxClients, gServerConfig.mKeyLength, gServerConfig.mSendKeyLength,
                                    gServerConfig.mRecvKeyLength, gServerConfig.mMaxMessage, gServerConfig.mPlainIds,
                                    gServerConfig.mPlainCount);
        mtHeapReserve(sizeof(mpsPSCipherManager));
        mtHeapReserve(maxMessage);
        mtHeapReserve(gServerConfig.mMaxClients * 4);
        u32 helloSize = Align8(gServerConfig.mSendKeyLength + gServerConfig.mRecvKeyLength + 10);
        for (int i = 0; i < gServerConfig.mMaxClients; i++) {
            mtHeapReserve(helloSize + 2);
        }
        mtHeapReserve(gServerConfig.mMaxClients * 2);
        mtHeapReserve(gServerConfig.mMaxClients);
    }
    mpsCommunicationModule::Reserve(gServerConfig.mLinkSendSize, gServerConfig.mLinkRecvSize, linkMaxMessage);
    mpsUniMessageFactory<mpsMessage>::Reserve(gServerConfig.mLinkMessageCount, gServerConfig.mLinkMaxMessage);
    if (gServerConfig.mLinkCipher) {
        if (!gServerConfig.mLinkKey || !gServerConfig.mLinkKeyLength || !gServerConfig.mLinkSendKeyLength ||
            !gServerConfig.mLinkRecvKeyLength) {
            return 0;
        }
        mtBlowfishCipherModule::Reserve(gServerConfig.mLinkKeyLength);
        mtBlowfishCipherModule::Reserve(gServerConfig.mLinkSendKeyLength);
        mtBlowfishCipherModule::Reserve(gServerConfig.mLinkRecvKeyLength);
        mtHeapReserve(sizeof(mtBlowfishCipherModule));
        mtHeapReserve(sizeof(mtBlowfishCipherModule));
        mtHeapReserve(sizeof(mtBlowfishCipherModule));
        mtHeapReserve(gServerConfig.mLinkSendKeyLength);
        mpsCipherManager::Reserve(gServerConfig.mLinkSendKeyLength, gServerConfig.mLinkRecvKeyLength, gServerConfig.mLinkMaxMessage);
        mtHeapReserve(sizeof(mpsCipherManager));
        if (gServerConfig.mLinkPlainIds && gServerConfig.mLinkPlainCount) {
            u16 lo = 0xFFFF;
            u16 hi = 0;
            for (int i = 0; i < gServerConfig.mLinkPlainCount; i++) {
                u16 id = gServerConfig.mLinkPlainIds[i];
                if (id < lo) {
                    lo = id;
                }
                if (hi < id) {
                    hi = id;
                }
            }
            mtHeapReserve(hi - lo + 1);
        }
        mtHeapReserve(linkMaxMessage);
    }
    gServerConfigSet = 1;
    gServerConfigured = 1;
    return 1;
}
#pragma pop

extern "C" void fn_4_E9C6C(mpsServerConfig* out) {
    if (!gServerConfigSet) {
        memset(&gServerConfig, 0, sizeof(gServerConfig));
        mpsNetDefaults net;
        mpsNetGetDefaults(&net);
        if (net.mOnline) {
            if (net.mLocal) {
                gServerConfig.mNetMode = 1;
            } else {
                gServerConfig.mNetMode = 3;
            }
        } else {
            gServerConfig.mNetMode = 0;
        }
        gServerConfig.mNet4 = net.m8;
        gServerConfig.mNet8 = net.m14;
        gServerConfig.mMessageCount = 4;
        gServerConfig.mLinkMessageCount = 2;
        gServerConfigSet = 1;
    }
    *out = gServerConfig;
}

mpsPlayerServerSystem::~mpsPlayerServerSystem() {
    Term();
}

mpsPlayerServerSystem::mpsPlayerServerSystem()
    : mNetUp(0), mGame(0), mTimers(0), mTickTimer(0xFFFF), mKeepAliveTimer(0xFFFF), mMaxClients(0), mPort(0),
      mPending(0), mClients(0), mClientStates(0), mMessages(0), mA0(0), mTimeout(0), mMessage(0), mBuffer(0),
      mBufferSize(0), mCiphers(0), mCipherBuffer(0), mCipherBufferSize(0), mHellos(0), mHelloSizes(0),
      mRekeyTimer(0xFFFF), mRekeyIdle(1), mRekeying(0), mRekeyWait(0), mF8(0), mFC(0), mKeepAlive(0), mState(0),
      mLinkKey(0), mLinkSendKey(0), mLinkRecvKey(0), mLinkKeyData(0), mLinkKeyLength(0), mLinkCipher(0),
      mLinkPlain(0), mLinkPlainMin(0), mLinkPlainMax(0), mLinkBuffer(0), mLinkBufferSize(0) {}

// Class-template members are instantiated at the end of the TU and take the pragma state
// in force there: the message factories were built without common-subexpression elimination.
#pragma opt_common_subs off
