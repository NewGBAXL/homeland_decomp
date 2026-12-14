// The host's client manager (alone unk_0A4454, server unk_071734): the pool
// of client records (18 in alone, 35 in server), creating and freeing
// records by network ID, updating them all, and forwarding to the record of
// the client whose message is being handled (gCurClient, server
// GameObject.cpp). Names are placeholders.
#include "game/main/CellArray.h"
#include "game/HostClient.h"

#define HANG() while (true) {}

// A CellArray addressed by 16-bit IDs (main.dol ObjArray.cpp).
class ObjArray : public CellArray {
public:
    ObjArray();

    virtual void Init(void* mem, s32 cellSize, s32 count, int arg);
    virtual void Create(int heap, s32 cellSize, s32 count, int arg);
    virtual void Release();
    virtual void Free(int index);

    /* 0x18 */ u8* mGenerations;
};

extern "C" void* fn_80019178(void* records, int index); // CellArray::Get

// Called by name from server GameObject.cpp (as message handlers and from
// its connect/disconnect hooks), so these have C linkage.
extern "C" {
void NewClientOrHang(u16 id);
void CloseClient(u16 id);
void CurClientSetA(int value);
void CurClientSetB(int value);
void CurClientSetC(int value);
void CloseCurClient();
void ClientManagerNop();
}

extern u32 gClientsActive;
extern Client* gCurClient;

#ifdef MODULE_SERVER
#define CLIENT_MAX 35
#else
#define CLIENT_MAX 18
#endif

ObjArray gClientRecords;

void InitClients() {
    gClientRecords.Create(2, sizeof(Client), CLIENT_MAX, (int)"ClientManager");
}

void ShutdownClients() {
    gClientRecords.Release();
}

void UpdateClients() {
    if (gClientsActive) {
        for (int i = 0; i < gClientRecords.mCount; i++) {
            Client* client = (Client*)fn_80019178(&gClientRecords, i);
            if (client) {
                client->Update();
            }
        }
    }
}

Client* NewClient(u16 id) {
    return new (id) Client;
}

void NewClientOrHang(u16 id) {
    if (!NewClient(id)) {
        HANG();
    }
}

void CloseClient(u16 id) {
    Client* client = (Client*)fn_80019178(&gClientRecords, id);
    if (client) {
        client->Close();
    } else {
        HANG();
    }
}

static inline Client* const& CurClient() {
    return gCurClient;
}

void CurClientSetA(int value) {
    CurClient()->SetA(value);
}

void CurClientSetB(int value) {
    CurClient()->SetB(value);
}

void CurClientSetC(int value) {
    CurClient()->SetC((LoginInfo*)value);
}

void CloseCurClient() {
    CurClient()->Close();
}

void ClientManagerNop() {}
