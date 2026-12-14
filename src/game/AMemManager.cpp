// main.dol 0x80024A3C-0x80024EB4: AMemManager, asynchronous transfers between
// main memory and ARAM through the ARQ. Each pending transfer holds one cell
// of a 32-cell pool (TCellArray<AMemManager::AMemCell>, named by its RTTI);
// the ARQ completion callback runs the caller's callback and frees the cell.
// Method names are guesses.
#include "game/main/CellArray.h"

// From the SDK's dolphin/arq.h (which pulls in libc headers the game build
// does not have).
typedef void (*ARQCallback)(u32 pointerToARQRequest);

struct ARQRequest {
    /* 0x00 */ ARQRequest* next;
    /* 0x04 */ u32 owner;
    /* 0x08 */ u32 type;
    /* 0x0C */ u32 priority;
    /* 0x10 */ u32 source;
    /* 0x14 */ u32 dest;
    /* 0x18 */ u32 length;
    /* 0x1C */ ARQCallback callback;
};

#define ARQ_TYPE_MRAM_TO_ARAM 0
#define ARQ_TYPE_ARAM_TO_MRAM 1
#define ARQ_PRIORITY_LOW 0

extern "C" {
void ARQInit(void);
void ARQReset(void);
void ARQPostRequest(ARQRequest* request, u32 owner, u32 type, u32 priority, u32 source, u32 dest, u32 length,
                    ARQCallback callback);
u32 ARInit(u32* stack_index_addr, u32 num_entries);
void ARReset(void);
void DCStoreRange(void* addr, u32 nBytes);
void DCInvalidateRange(void* addr, u32 nBytes);
}

template <class T>
class TCellArray : public CellArray {
public:
    ~TCellArray() {}
};

typedef void (*AMemCallback)(u32 aramAddr);

class AMemManager {
public:
    struct AMemCell {
        /* 0x00 */ ARQRequest mRequest;
        /* 0x20 */ u32 mAramAddr;
        /* 0x24 */ AMemCallback mCallback;
    };

    enum { CELL_COUNT = 32 };

    static void Init();
    static int StoreAsync(void* src, u32 aramAddr, u32 size, AMemCallback cb);
    static int LoadAsync(void* dst, u32 aramAddr, u32 size, AMemCallback cb);
    static int Store(void* src, u32 aramAddr, u32 size);
    static int Load(void* dst, u32 aramAddr, u32 size);
    static int Wait(int id);
    static void OnDone(u32 request);
    static AMemCell* Find(u32 request);
};

// 0x24 bytes of .bss between the header statics and sCells that no code in
// main.dol or the RELs references (presumably a leftover from code that was
// dead-stripped). Its position means it was declared before sCells.
static u8 sUnused[0x24];
static TCellArray<AMemManager::AMemCell> sCells;
static u8 sCellMemory[sizeof(AMemManager::AMemCell) * AMemManager::CELL_COUNT + AMemManager::CELL_COUNT];

void AMemManager::Init() {
    ARQReset();
    ARReset();
    ARInit(0, 0);
    ARQInit();
    sCells.Init(sCellMemory, sizeof(AMemCell), CELL_COUNT, (int)"AMemManager");
}

int AMemManager::StoreAsync(void* src, u32 aramAddr, u32 size, AMemCallback cb) {
    AMemCell* cell = (AMemCell*)sCells.Alloc(sizeof(AMemCell));
    if (cell == 0) {
        return -1;
    }
    int id = sCells.IndexOf(cell);
    cell->mAramAddr = aramAddr;
    cell->mCallback = cb;
    DCStoreRange(src, size);
    ARQPostRequest(&cell->mRequest, 0, ARQ_TYPE_MRAM_TO_ARAM, ARQ_PRIORITY_LOW, (u32)src, aramAddr, size,
                   OnDone);
    return id;
}

int AMemManager::LoadAsync(void* dst, u32 aramAddr, u32 size, AMemCallback cb) {
    AMemCell* cell = (AMemCell*)sCells.Alloc(sizeof(AMemCell));
    if (cell == 0) {
        return -1;
    }
    int id = sCells.IndexOf(cell);
    cell->mAramAddr = aramAddr;
    cell->mCallback = cb;
    DCInvalidateRange(dst, size);
    ARQPostRequest(&cell->mRequest, 0, ARQ_TYPE_ARAM_TO_MRAM, ARQ_PRIORITY_LOW, aramAddr, (u32)dst, size,
                   OnDone);
    return id;
}

int AMemManager::Store(void* src, u32 aramAddr, u32 size) {
    return Wait(StoreAsync(src, aramAddr, size, 0));
}

int AMemManager::Load(void* dst, u32 aramAddr, u32 size) {
    return Wait(LoadAsync(dst, aramAddr, size, 0));
}

int AMemManager::Wait(int id) {
    for (int i = 1000000; i > 0; i--) {
        if (sCells.mUsed[id] == 0) {
            return 1;
        }
    }
    return 0;
}

void AMemManager::OnDone(u32 request) {
    AMemCell* cell = Find(request);
    if (cell == 0) {
        while (true) {}
    }
    if (cell->mCallback != 0) {
        cell->mCallback(cell->mAramAddr);
    }
    CellArray* cells = &sCells; // Free is a virtual call, not devirtualized
    cells->Free(sCells.IndexOf(cell));
}

AMemManager::AMemCell* AMemManager::Find(u32 request) {
    for (CellArray::Iterator it(&sCells); !it.IsEnd(); it.Next()) {
        AMemCell* cell = (AMemCell*)it.Get();
        if (request == (u32)cell) {
            return cell;
        }
    }
    return 0;
}
