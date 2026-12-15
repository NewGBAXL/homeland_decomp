// main.dol 0x80027B98-0x80027FC0: MemoryCardStateFormat, asking twice
// whether to format the memory card and then formatting it.
#include "game/main/MemoryCard.h"
#include "game/main/Menu.h"

extern "C" {
// unk_800215D0: the notice texts.
extern const char* const lbl_804D9600; // format the card?
extern const char* const lbl_804D9608; // really format it?
extern const char* const lbl_804D960C; // formatting failed
extern const char* const lbl_804D9610; // formatted
// system_message_box.cpp: the notice window.
void fn_8000D6C4(const char* text, int a, int b, int c);
void fn_8000D6F4(const char* text, int buttons, void* ctx, void (*callback)(void*));
void fn_8000D984(int a, int b);
// menu_stack.cpp: a player's menu stack.
MenuStack* fn_80015538(int player);
// memory_card.cpp: the card driver.
void fn_80025DF0(void); // starts formatting
int fn_80025DFC(void);  // -1 while busy, else the result
}

// A MenuPoint built at run time.
struct Point : MenuPoint {
    Point(u16 px, u16 py) {
        x = px;
        y = py;
    }
};

static MemoryCardStateFormat* sInstance;
static Point sMenuPos = Point(0x28, 0x1E);

MemoryCardStateFormat::MemoryCardStateFormat(Callback callback) {
    mStep = 0;
    mCallback = callback;
    sInstance = this;
}

void MemoryCardStateFormat::Update() {
    switch (mStep) {
    case 0:
        new MenuYesNo(sMenuPos, this, fn_80015538(0), OnConfirm, 0, 0);
        fn_8000D6C4(lbl_804D9600, 2, 0, 0);
        mStep = 1;
        break;
    case 1:
        break;
    case 2:
        new MenuYesNo(sMenuPos, this, fn_80015538(0), OnReconfirm, 0, 0);
        fn_8000D6C4(lbl_804D9608, 2, 0, 0);
        mStep = 3;
        break;
    case 3:
        break;
    case 4: {
        int result = fn_80025DFC();
        if (result != -1) {
            mStep = 5;
            ShowResult(result);
        }
        break;
    }
    case 5:
        break;
    case 6:
        mCallback(0);
        delete this;
        sInstance = 0;
        break;
    case 7:
        mCallback(-6);
        delete this;
        sInstance = 0;
        break;
    }
}

int MemoryCardStateFormat::OnConfirm(void* user, int choice) {
    MemoryCardStateFormat* self = (MemoryCardStateFormat*)user;
    fn_8000D984(2, 1);
    if (choice == 1) {
        self->mStep = 2;
    } else {
        self->mStep = 7;
    }
    return 1;
}

int MemoryCardStateFormat::OnReconfirm(void* user, int choice) {
    MemoryCardStateFormat* self = (MemoryCardStateFormat*)user;
    fn_8000D984(2, 1);
    if (choice == 1) {
        self->mStep = 4;
        fn_80025DF0();
    } else {
        self->mStep = 6;
    }
    return 1;
}

void MemoryCardStateFormat::ShowResult(int result) {
    const char* text;
    if (result == 0) {
        text = lbl_804D9610;
    } else {
        text = lbl_804D960C;
    }
    fn_8000D6F4(text, 2, 0, OnResultClosed);
}

void MemoryCardStateFormat::OnResultClosed(void*) {
    sInstance->mStep = 6;
}
