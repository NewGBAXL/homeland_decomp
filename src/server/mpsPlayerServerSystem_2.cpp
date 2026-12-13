// mpsPlayerServerSystem (server.rel, the network library), part 2: the
// players' connections and their states, the master-server link and its
// states, and mpsGameMessage. Placeholder names.
// NONMATCHING: draft.
#include "types.h"
#include "game/mpsServerSystem.h"

extern "C" {
void* memcpy(void* dst, const void* src, u32 n);
void* memset(void* dst, int c, u32 n);
int rand();
}

#pragma readonly_strings on

static inline void RunModule(mpsCommunicationModule* m) {
    (m->*m->mState)();
}

// ---- the system: the clients ------------------------------------------------------

#pragma push
#pragma opt_common_subs off
extern "C" u32 fn_4_EAB98(mpsPlayerServerSystem* sys, u16 id, int which) {
    if (id < sys->mMaxClients) {
        mpsCommunicationModule* c = sys->mClients[id];
        if (c) {
            if (which == 0) {
                return c->mOut.Room();
            }
            mpsReceiveBuffer* in = &c->mIn;
            if (in->mHead <= in->mTail) {
                return in->mSize - (in->mTail - in->mHead) - 1;
            }
            return in->mHead - in->mTail - 1;
        }
    }
    return 0;
}
#pragma pop

extern "C" u32 fn_4_EAC2C(mpsPlayerServerSystem* sys, u16 id, int which) {
    if (id < sys->mMaxClients) {
        mpsCommunicationModule* c = sys->mClients[id];
        if (c) {
            if (which == 0) {
                return c->mOut.mSize;
            }
            return c->mIn.mSize;
        }
    }
    return 0;
}

void mpsPlayerServerSystem::UpdateRekey() {
    if (mCiphers->m8) {
        if (mRekeying) {
            mRekeyIdle = 0;
            return;
        }
        mCiphers->Rekey();
        return;
    }
    if (mRekeyTimer != 0xFFFF && mTimer.Expired(mRekeyTimer)) {
        if (mRekeying) {
            mRekeyIdle = 0;
            return;
        }
        mCiphers->Rekey();
    }
}

void mpsPlayerServerSystem::ClientCallback(NetMessage* msg, u32 id, int kind) {
    gServerSystem->mGame->OnClientData((u16)id, msg->mBegin, msg->mSize, kind, msg);
}

void mpsPlayerServerSystem::RunClient(u16 id) {
    if (id < mMaxClients && mClients[id]) {
        mpsCommunicationModule* c = mClients[id];
        RunModule(c);
    }
}

void mpsPlayerServerSystem::ListReady(u16* ids, u16* count) {
    *count = 0;
    for (u16 i = 0; i < mMaxClients; i++) {
        if (mClientStates[i] == &mpsPlayerServerSystem::StateClientRun) {
            ids[(*count)++] = i;
        }
    }
}

void mpsPlayerServerSystem::Broadcast(u16* ids, u16 count, mpsMessage* msg) {
    mWriter.mPos = 0;
    msg->WriteTo(&mWriter);
    u8* data;
    u16 size;
    if (mCiphers && mCiphers->IsEncrypted((u16)msg->mId)) {
        u8* buf = mCipherBuffer;
        *(u16*)buf = ((mpsGameMessage*)msg)->mFrom;
        *(u16*)(buf + 2) = 0x30;
        u32 len = mCipherBufferSize - 4;
        if (!mCiphers->Encrypt(0, mBuffer, mWriter.mPos, buf + 4, &len)) {
            return;
        }
        data = mCipherBuffer;
        size = len + 4;
    } else {
        data = mBuffer;
        size = mWriter.mPos;
    }
    for (u16 i = 0; i < count; i++) {
        u16 id = ids[i];
        if (id < mMaxClients) {
            mpsCommunicationModule* c = mClients[id];
            if (c) {
                mpsWriteData(c->BeginSend(), data, size);
                c->Send();
            }
        }
    }
}

void mpsPlayerServerSystem::Acked(u16 id) {
    for (u16 i = 0; i < mMaxClients; i++) {
        u8* p = mPending[i];
        if (p[id]) {
            u16 j = 0;
            p[id] = 0;
            for (; j < mMaxClients; j++, p++) {
                if (*p) {
                    goto next;
                }
            }
            mFree.Push(i);
        }
    next:;
    }
}

void mpsPlayerServerSystem::Ack(u16 id, u16 from) {
    Release(id, from);
}

void mpsPlayerServerSystem::Announce(u16 id) {
    mpsGameMessage* msg = (mpsGameMessage*)mMessages->Create(0);
    if (!msg) {
        mFree.Push(id);
        return;
    }
    msg->mId = 0x40;
    u8 none = 1;
    msg->mFrom = id;
    for (u16 i = 0; i < mMaxClients; i++) {
        if (i != id) {
            mpsCommunicationModule* c = mClients[i];
            if (c && c->mStatus == 2 &&
                (mClientStates[i] == &mpsPlayerServerSystem::StateClientPlain ||
                 mClientStates[i] == &mpsPlayerServerSystem::StateClientRun)) {
                Broadcast(&i, 1, msg);
                none = 0;
                mPending[id][i] = 1;
            }
        }
    }
    mMessages->Release(msg);
    if (none) {
        mFree.Push(id);
    }
}

extern "C" u8 fn_4_EB29C(mpsPlayerServerSystem* sys, u16 id, u32* address, u16* port) {
    if (id < sys->mMaxClients && sys->mClients[id]) {
        *address = sys->mClients[id]->mRemoteAddress;
        *port = sys->mClients[id]->mRemotePort;
        return 1;
    }
    return 0;
}

extern "C" void fn_4_EB2E8(mpsPlayerServerSystem* sys) {
    for (u16 i = 0; i < sys->mMaxClients; i++) {
        mpsCommunicationModule* c = sys->mClients[i];
        if (c) {
            c->Close();
        }
    }
}

extern "C" void fn_4_EB34C(mpsPlayerServerSystem* sys, u16 id) {
    if (id < sys->mMaxClients) {
        mpsCommunicationModule* c = sys->mClients[id];
        if (c) {
            c->Close();
        }
    }
}

void mpsPlayerServerSystem::StopListening() {
    mListener.Stop();
    mPort = 0;
}

void mpsPlayerServerSystem::Listen(u16 port, u8 noDelay, u8 keepAlive) {
    mPort = port;
    mListener.Listen("0.0.0.0", port, noDelay, keepAlive);
}

// ---- the system: the link ----------------------------------------------------------

extern "C" u8 fn_4_EB40C(mpsPlayerServerSystem* sys, mpsMessage* msg) {
    if (sys->SendNow(msg)) {
        if (sys->mLinkCipher && sys->mLinkCipher->mRekeyPending) {
            sys->Flush();
        }
        return 1;
    }
    return 0;
}

u8 mpsPlayerServerSystem::Flush() {
    for (int i = 0; i < mLinkKeyLength; i++) {
        mLinkKeyData[i] = rand() % 256;
    }
    mpsMessage* msg = mLinkMessages.Create(0);
    if (!msg) {
        return 0;
    }
    msg->mId = 0x31;
    msg->Writer()->Write(mLinkKeyData, mLinkKeyLength, 0, 2);
    msg->Finish();
    u8 ok = SendNow(msg);
    mLinkMessages.Release(msg);
    if (ok) {
        mLinkCipher->SetSendKey(mLinkKeyData, mLinkKeyLength);
        mLinkCipher->mRekeyPending = 0;
    }
    return ok;
}

void mpsPlayerServerSystem::LinkCallback(NetMessage* msg, void* ctx, int kind) {
    gServerSystem->mGame->OnLinkData(msg->mBegin, msg->mSize, kind, msg);
}

void mpsPlayerServerSystem::RunLink() {
    RunModule(&mLink);
}

u8 mpsPlayerServerSystem::Send(mpsMessage* msg) {
    return SendNow(msg);
}

void mpsPlayerServerSystem::Disconnect() {
    mLink.Close();
}

u8 mpsPlayerServerSystem::Connect(const char* host, u16 port, u8 noDelay, u8 keepAlive) {
    if (mLink.mStatus) {
        return 0;
    }
    if (mLink.Connect(host, port, noDelay, keepAlive)) {
        mState = &mpsPlayerServerSystem::StateLinkConnecting;
        return 1;
    }
    mLink.Close();
    return 0;
}

int mpsPlayerServerSystem::IsLinkUp() {
    return mpsIsLinkUp();
}

void mpsPlayerServerSystem::NetStop() {
    mpsNetStop();
    mNetUp = 0;
}

void mpsPlayerServerSystem::NetStop2() {
    mpsNetStop();
    mNetUp = 0;
}

int mpsPlayerServerSystem::NetPoll() {
    if (!gServerSystem) {
        return 1;
    }
    if (mNetUp) {
        return 2;
    }
    int r = mpsNetPoll();
    if (r) {
        return r;
    }
    if (mpsIsLinkUp() == 1) {
        mNetUp = 1;
    }
    return 0;
}

static inline void MakeSettings(mpsNetSettings* s, const mpsNetStartParams* p) {
    memset(s, 0, sizeof(*s));
    s->mMode = gServerConfig.mNetMode;
    s->m4 = p->m0;
    s->m8 = p->m4;
    s->mC = p->m8;
    s->m10 = p->mC;
    s->m14 = p->m10;
    s->m15 = p->m11;
    s->m18 = p->m14;
    s->m1C = p->m24;
    s->m20 = p->m18;
    s->m24 = p->m1C;
    s->m28 = p->m20;
    s->m29 = p->m21;
    s->m2A = p->m22;
    s->m2C = p->m28;
    s->m30 = p->m2C;
    s->m34 = p->m30;
    s->m38 = p->m34;
    s->m3C = p->m38;
    s->m40 = p->m3C;
    s->m44 = p->m40;
}

int mpsPlayerServerSystem::NetStart(const mpsNetStartParams* p) {
    if (!gServerSystem) {
        return 1;
    }
    if (mNetUp) {
        return 2;
    }
    mpsNetSettings s;
    MakeSettings(&s, p);
    return mpsNetStart(&s);
}

int mpsPlayerServerSystem::NetStartBlocking(const mpsNetStartParams* p) {
    if (!gServerSystem) {
        return 1;
    }
    if (mNetUp) {
        return 2;
    }
    mpsNetSettings s;
    MakeSettings(&s, p);
    int r = mpsNetStartBlocking(&s);
    if (r) {
        return r;
    }
    mNetUp = 1;
    return 0;
}

// ---- the clients' states ----------------------------------------------------------

// Connected and keyed: messages (0x30: encrypted) go to the game.
void mpsPlayerServerSystem::StateClientRun(u16 id) {
    mpsCommunicationModule* c = mClients[id];
    RunModule(c);
    u8 got = 0;
    NetMessage* in;
    while ((in = c->Receive()) != 0) {
        if (in->mSize >= 2) {
            u8* data = 0;
            u16 size = 0;
            u16 kind = *(u16*)in->mBegin;
            if (kind == 0x30) {
                u32 len = mCipherBufferSize;
                if (!mCiphers->Decrypt(id, in->mBegin + 2, in->mSize - 2, mCipherBuffer, &len)) {
                    mReader.Detach();
                    c->Release();
                    Disconnect(id);
                    return;
                }
                data = mCipherBuffer;
                size = len;
            } else if (kind != 2) {
                if (!mCiphers->IsEncrypted(kind)) {
                    data = in->mBegin;
                    size = in->mSize;
                } else {
                    mReader.Detach();
                    c->Release();
                    Disconnect(id);
                    return;
                }
            }
            if (data) {
                mReader.Attach(data, size);
                mtStreamInputBuffer::sError = -1;
                mMessage->ReadFrom(&mReader);
                if (mtStreamInputBuffer::sError != -1) {
                    mReader.Detach();
                    c->Release();
                    Disconnect(id);
                    return;
                }
                mMessage->mFrom = id;
                mpsGameMessage* msg = mMessage;
                if (msg->mId != 0x41) {
                    if (msg->mId != 0x31) {
                        mtStreamInputBuffer::sError = -1;
                        mGame->OnReceive(mMessage);
                        if (mtStreamInputBuffer::sError != -1) {
                            mReader.Detach();
                            c->Release();
                            Disconnect(id);
                            return;
                        }
                    } else {
                        mtStreamInputBuffer* r = msg->Reader();
                        u16 len = r->mSize;
                        u8* key = r->mBuffer;
                        mCiphers->SetRecvKey(id, key, len);
                        mMessage->EndRead();
                    }
                } else {
                    u16 from;
                    msg->Reader()->Read(from);
                    mMessage->EndRead();
                    if (from < mMaxClients) {
                        Ack(from, msg->mFrom);
                    } else {
                        Disconnect(msg->mFrom);
                    }
                }
                mReader.Detach();
            }
            c->Release();
            got = 1;
        } else {
            c->Release();
            Disconnect(id);
            return;
        }
    }
    if (mTimeout) {
        if (got) {
            mTimer.Restart(id);
            return;
        }
        if (mTimer.Expired(id)) {
            Disconnect(id);
        }
    }
}

// Connected without ciphers.
// Identity inline: passing a value through it changes MWCC's register allocation (docs/permuter.md).
template <class T> static inline T ReadRef(T& v) { return v; }
void mpsPlayerServerSystem::StateClientPlain(u16 id) {
    mpsCommunicationModule* c = mClients[id];
    RunModule(c);
    u8 got = 0;
    NetMessage* in;
    while ((in = c->Receive()) != 0) {
        if (in->mSize >= 2) {
            mReader.Attach(in->mBegin, in->mSize);
            mtStreamInputBuffer::sError = -1;
            mMessage->ReadFrom(&mReader);
            if (mtStreamInputBuffer::sError != -1) {
                mReader.Detach();
                c->Release();
                Disconnect(id);
                return;
            }
            mMessage->mFrom = id;
            mpsGameMessage* msg = ReadRef(mMessage);
            if (msg->mId != 0x41) {
                if (msg->mId != 2) {
                    mtStreamInputBuffer::sError = -1;
                    mGame->OnReceive(mMessage);
                    if (mtStreamInputBuffer::sError != -1) {
                        mReader.Detach();
                        c->Release();
                        Disconnect(id);
                        return;
                    }
                }
            } else {
                u16 from;
                msg->Reader()->Read(from);
                mMessage->EndRead();
                if (from < mMaxClients) {
                    Ack(from, msg->mFrom);
                } else {
                    Disconnect(msg->mFrom);
                }
            }
            mReader.Detach();
            c->Release();
            got = 1;
        } else {
            c->Release();
            Disconnect(id);
            return;
        }
    }
    if (mTimeout) {
        if (got) {
            mTimer.Restart(id);
            return;
        }
        if (mTimer.Expired(id)) {
            Disconnect(id);
        }
    }
}

// Waiting for the client to echo our key (0x36).
void mpsPlayerServerSystem::StateClientEcho(u16 id) {
    mpsCommunicationModule* c = mClients[id];
    RunModule(c);
    NetMessage* in = 0;
    u8 got = 0;
    in = c->Receive();
    if (in) {
        if (in->mSize >= 2) {
            u16 kind = *(u16*)in->mBegin;
            if (kind == 0x36) {
                if (!mCiphers->CheckEcho(id, in->mBegin + 2, in->mSize - 2)) {
                    c->Release();
                    Disconnect(id);
                    return;
                }
                mRekeying--;
                mRekeyWait[id] = 0;
                if (!mGame->OnClientReady(id)) {
                    c->Release();
                    Disconnect(id);
                    return;
                }
                mClientStates[id] = &mpsPlayerServerSystem::StateClientRun;
            } else if (kind != 2) {
                c->Release();
                Disconnect(id);
                return;
            }
            c->Release();
            got = 1;
        } else {
            c->Release();
            Disconnect(id);
            return;
        }
    }
    if (mTimeout) {
        if (got) {
            mTimer.Restart(id);
            return;
        }
        if (mTimer.Expired(id)) {
            Disconnect(id);
        }
    }
}

// Answers a hello kept while a rekey was going on.
void mpsPlayerServerSystem::StateClientHello(u16 id) {
    mpsCommunicationModule* c = mClients[id];
    u8 idle;
    if (mRekeyIdle) {
        idle = 1;
        mRekeying++;
    } else {
        idle = 0;
    }
    if (idle) {
        mRekeyWait[id] = 1;
        u32 len = mCipherBufferSize;
        if (!mCiphers->Accept(id, mHellos[id], mHelloSizes[id], mCipherBuffer, &len)) {
            Disconnect(id);
            return;
        }
        NetMessage* out = c->BeginSend();
        mpsWriteKind(out, 0x35);
        mpsWriteData(out, mCipherBuffer, len);
        c->Send();
        mClientStates[id] = &mpsPlayerServerSystem::StateClientEcho;
    }
}

// Waiting for the client's hello (0x34).
void mpsPlayerServerSystem::StateClientAccept(u16 id) {
    mpsCommunicationModule* c = mClients[id];
    RunModule(c);
    NetMessage* in = 0;
    u8 got = 0;
    in = c->Receive();
    if (in) {
        if (in->mSize >= 2) {
            u16 kind = *(u16*)in->mBegin;
            if (kind == 0x34) {
                u8 idle;
                if (mRekeyIdle) {
                    idle = 1;
                    mRekeying++;
                } else {
                    idle = 0;
                }
                if (!idle) {
                    mHelloSizes[id] = in->mSize - 2;
                    memcpy(mHellos[id], in->mBegin + 2, mHelloSizes[id]);
                    mClientStates[id] = &mpsPlayerServerSystem::StateClientHello;
                    c->Release();
                    return;
                }
                mRekeyWait[id] = 1;
                u32 len = mCipherBufferSize;
                if (!mCiphers->Accept(id, in->mBegin + 2, in->mSize - 2, mCipherBuffer, &len)) {
                    c->Release();
                    Disconnect(id);
                    return;
                }
                NetMessage* out = c->BeginSend();
                mpsWriteKind(out, 0x35);
                mpsWriteData(out, mCipherBuffer, len);
                c->Send();
                mClientStates[id] = &mpsPlayerServerSystem::StateClientEcho;
            } else if (kind != 2) {
                c->Release();
                Disconnect(id);
                return;
            }
            c->Release();
            got = 1;
        } else {
            c->Release();
            Disconnect(id);
            return;
        }
    }
    if (mTimeout) {
        if (got) {
            mTimer.Restart(id);
            return;
        }
        if (mTimer.Expired(id)) {
            Disconnect(id);
        }
    }
}

// Just accepted: once the connection is up, start the handshake (or run).
void mpsPlayerServerSystem::StateClientConnected(u16 id) {
    mpsCommunicationModule* c = mClients[id];
    RunModule(c);
    if (c->mStatus == 2) {
        if (!mCiphers) {
            if (!mGame->OnClientReady(id)) {
                c->Close();
                return;
            }
            mClientStates[id] = &mpsPlayerServerSystem::StateClientPlain;
            return;
        }
        mClientStates[id] = &mpsPlayerServerSystem::StateClientAccept;
    }
}

// ---- the link's states ----------------------------------------------------------

void mpsPlayerServerSystem::StateLinkRun() {
    RunModule(&mLink);
    NetMessage* in;
    while ((in = Recv(&mLink)) != 0) {
        if (in->mSize >= 2) {
            u8* data;
            u16 size;
            u16 kind = *(u16*)in->mBegin;
            if (kind == 0x30) {
                u32 len = mLinkBufferSize;
                if (!mLinkCipher->Decrypt(in->mBegin + 2, in->mSize - 2, mLinkBuffer, &len)) {
                    mLink.Release();
                    Disconnect();
                    return;
                }
                data = mLinkBuffer;
                size = len;
            } else if (!LinkEncrypted(kind)) {
                data = in->mBegin;
                size = in->mSize;
            } else {
                mLink.Release();
                Disconnect();
                return;
            }
            mLinkReader.Attach(data, size);
            mtStreamInputBuffer::sError = -1;
            mLinkMessage.ReadFrom(&mLinkReader);
            if (mtStreamInputBuffer::sError != -1) {
                mLinkReader.Detach();
                mLink.Release();
                Disconnect();
                return;
            }
            if (mLinkMessage.mId != 0x31) {
                mtStreamInputBuffer::sError = -1;
                mGame->OnSystemMessage(&mLinkMessage);
                if (mtStreamInputBuffer::sError != -1) {
                    mLinkReader.Detach();
                    mLink.Release();
                    Disconnect();
                    return;
                }
            } else {
                mtStreamInputBuffer* r = mLinkMessage.Reader();
                mLinkCipher->SetRecvKey(r->mBuffer, r->mSize);
                mLinkMessage.EndRead();
            }
            mLinkReader.Detach();
            mLink.Release();
        } else {
            mLink.Release();
            Disconnect();
            return;
        }
    }
    if (mKeepAlive && mTimer.Expired(mKeepAliveTimer)) {
        mpsMessage* msg = mLinkMessages.Create(0);
        msg->mId = 2;
        fn_4_EB40C(this, msg);
        mLinkMessages.Release(msg);
    }
}

static inline mpsMessage* NewLinkMessage(mpsUniMessageFactory<mpsMessage>& f) { return f.Create(0); }
void mpsPlayerServerSystem::StateLinkPlain() {
    RunModule(&mLink);
    NetMessage* in;
    while ((in = Recv(&mLink)) != 0) {
        if (in->mSize >= 2) {
            mLinkReader.Attach(in->mBegin, in->mSize);
            mtStreamInputBuffer::sError = -1;
            mLinkMessage.ReadFrom(&mLinkReader);
            if (mtStreamInputBuffer::sError != -1) {
                mLinkReader.Detach();
                mLink.Release();
                Disconnect();
                return;
            }
            mtStreamInputBuffer::sError = -1;
            mGame->OnSystemMessage(&mLinkMessage);
            if (mtStreamInputBuffer::sError != -1) {
                mLinkReader.Detach();
                mLink.Release();
                Disconnect();
                return;
            }
            mLinkReader.Detach();
            mLink.Release();
        } else {
            mLink.Release();
            Disconnect();
            return;
        }
    }
    if (mKeepAlive && mTimer.Expired(mKeepAliveTimer)) {
        mpsMessage* msg = NewLinkMessage(mLinkMessages);
        msg->mId = 2;
        fn_4_EB40C(this, msg);
        mLinkMessages.Release(msg);
    }
}

// Waiting for the server's answer to our hello (0x35); echoes it (0x36).
void mpsPlayerServerSystem::StateLinkAnswer() {
    RunModule(&mLink);
    NetMessage* in = 0;
    in = mLink.Receive();
    if (in) {
        if (in->mSize >= 2) {
            u16 kind = *(u16*)in->mBegin;
            if (kind == 0x35) {
                u32 len = mLinkBufferSize;
                if (!mLinkCipher->Respond(in->mBegin + 2, in->mSize - 2, mLinkBuffer, &len)) {
                    mLink.Release();
                    Disconnect();
                    return;
                }
                NetMessage* out = mLink.BeginSend();
                mpsWriteKind(out, 0x36);
                mpsWriteData(out, mLinkBuffer, len);
                mLink.Send();
                mGame->OnLinkUp();
                if (mKeepAlive) {
                    mTimer.Set(mKeepAliveTimer, mKeepAlive, 1);
                }
                mState = &mpsPlayerServerSystem::StateLinkRun;
            } else if (kind != 2) {
                mLink.Release();
                Disconnect();
                return;
            }
            mLink.Release();
        } else {
            mLink.Release();
            Disconnect();
            return;
        }
    }
}

// Sends our hello (0x34).
void mpsPlayerServerSystem::StateLinkHello() {
    u32 len = mLinkBufferSize;
    if (!mLinkCipher->MakeHello(mLinkBuffer, &len)) {
        Disconnect();
        return;
    }
    NetMessage* out = mLink.BeginSend();
    mpsWriteKind(out, 0x34);
    mpsWriteData(out, mLinkBuffer, len);
    mLink.Send();
    mState = &mpsPlayerServerSystem::StateLinkAnswer;
}

void mpsPlayerServerSystem::StateLinkConnecting() {
    RunModule(&mLink);
    switch (mLink.mStatus) {
    case 2:
        if (!mLinkCipher) {
            mGame->OnLinkUp();
            if (mKeepAlive) {
                mTimer.Set(mKeepAliveTimer, mKeepAlive, 1);
            }
            mState = &mpsPlayerServerSystem::StateLinkPlain;
            return;
        }
        mState = &mpsPlayerServerSystem::StateLinkHello;
        return;
    case 0:
        mGame->OnLinkDown();
        mState = &mpsPlayerServerSystem::StateNone;
        break;
    case 1:
        return;
    }
}

// ---- mpsGameMessage ----------------------------------------------------------------

void mpsGameMessage::WriteHeader(mtStreamOutputBuffer* out) {
    out->Write(mFrom);
    mpsMessage::WriteHeader(out);
}

u32 mpsGameMessage::HeaderSize() {
    return 4;
}

void mpsGameMessage::Clear() {
    mFrom = 0xFFFF;
    mpsMessage::Clear();
}

mpsGameMessage::~mpsGameMessage() {}

mpsGameMessage::mpsGameMessage() {
    mFrom = 0xFFFF;
}

