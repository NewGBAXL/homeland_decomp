// main.dol 0x80020D54-0x800210A4: a text entry window: an optional caption,
// a frame echoing the text, and the software keyboard (KtieEditor.cpp) below
// it. The entered text is copied into the caller's buffer. Names are
// guesses.
#include "game/main/Menu.h"

extern "C" {
char* strcpy(char* dst, const char* src);
// KtieEditor.cpp: the software keyboard.
void fn_8001BCF4(int maxLength, int port, void (*onChange)(), void (*onDone)(), int a, const char* text,
                 int b, int c);
void fn_8001BF98(int port); // closes it
void fn_8001C1C0(int a, int b, void (*onCancel)());
const char* fn_8001C28C(void); // the text entered so far
extern u8 lbl_804D7639;
extern u16 lbl_804D58A8;
extern u16 lbl_804D58AA;
extern u8 lbl_804D58B0;
}

// Places the keyboard's cursor window (KtieEditor.cpp).
static inline void SetKeyboardPos(u16 x, u16 y) {
    lbl_804D7639 = 1;
    lbl_804D58A8 = x;
    lbl_804D58AA = y;
    lbl_804D58B0 = 0;
}

typedef void (*TextEntryCallback)(void* context);

static FrameText* sCaption;
static FrameText* sText;
static char* sBuffer;
static u8 sPort;
static TextEntryCallback sCallback;
static void* sContext;

static void OnChange();
static void OnDone();
static void OnCancel();

void TextEntryOpen(const MenuPoint* pos, const u8* port, TextEntryCallback callback, void* context,
                   const char* caption, char* buffer, int maxLength, const char* text, int a) {
    sCallback = callback;
    sContext = context;
    sBuffer = buffer;
    if (caption && caption[0]) {
        sCaption = new FrameText((s16)pos->x, (s16)pos->y, caption);
    } else {
        sCaption = 0;
    }
    sPort = *port;
    sText = new FrameText((s16)(pos->x + 0x14), (s16)(pos->y + 0x30), maxLength, text);
    fn_8001BCF4(maxLength, sPort, OnChange, OnDone, a, text, -1, 3);
    SetKeyboardPos(pos->x + 0x14, pos->y + 0x5A);
}

void TextEntryClose() {
    static const u8 closed = 0x40;
    if (sCaption) {
        sCaption->mFlags |= closed;
        sCaption = 0;
    }
    if (sText) {
        sText->mFlags |= closed;
        sText = 0;
        fn_8001BF98(sPort);
    }
}

void TextEntrySetCancel(int a, int b) {
    fn_8001C1C0(a, b, OnCancel);
}

static void OnChange() {
    strcpy(sBuffer, fn_8001C28C());
    sText->SetCode((int)sBuffer);
}

static void OnDone() {
    strcpy(sBuffer, fn_8001C28C());
    if (sCallback) {
        sCallback(sContext);
    }
}

static void OnCancel() {
    sBuffer[0] = 0;
    if (sCallback) {
        sCallback(sContext);
    }
}
