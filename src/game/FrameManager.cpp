// main.dol 0x80009DEC-0x8000A918: FrameManager (the name its cell pool is
// given), the heap the frames are allocated from (TCellArray<Frame>, named
// by its RTTI) and the list of live frames, which it updates and draws every
// frame and deletes once closed. The first two frames are the message window
// (FrameSystemMessage) and the notice line, which are created at startup and
// handled apart from the others. Names are guesses; the functions the RELs
// call keep their fn_ names.
#include "game/main/Frame.h"
#include "game/main/FrameList.h"
#include "game/main/CellArray.h"

template <class T>
class TCellArray : public CellArray {
public:
    ~TCellArray() {}
};

// The message window (FrameSystemMessage.cpp).
class FrameSystemMessage : public Frame {
public:
    FrameSystemMessage(s16 lines, u8 flag);
    virtual void Update();
    virtual void Draw();

    /* 0x0018 */ u8 _18[0x2AD4 - 0x18];
};

extern "C" {
void fn_800095C4();  // updates the menus (MenuManager.cpp)
void fn_8002F108();  // unk_8002EFF4
extern int lbl_804D7D30; // unk_8002EFF4

void fn_8000A24C();
void fn_8000A4A0(Frame* frame);
}

static u8 sUnused[0x24];
static u8 sFrameMemory[0x2AD4 * 15 + 16];
static TCellArray<Frame> sFrameCells;
static FrameList sFrames;
static u8 sUpdateEnabled = 1;
static u8 sDrawEnabled = 1;
extern "C" {
FrameSystemMessage* lbl_804D6FB8; // the message window
}
static FrameNotice* sNotice;
static int sUnk;

extern "C" void* fn_80009DEC(unsigned long size) {
    void* p = sFrameCells.Alloc(size);
    if (!p) {
        while (true) {}
    }
    return p;
}

extern "C" void fn_80009E24(void* p) {
    CellArray* cells = &sFrameCells; // Free is a virtual call, not devirtualized
    cells->Free(sFrameCells.IndexOf(p));
}

extern "C" void fn_80009E6C() {
    if (lbl_804D6FB8) {
        while (true) {}
    }
    if (sNotice) {
        while (true) {}
    }
    u32 count = 0;
    for (FrameList::Iterator it = sFrames.Begin(); !it.IsEnd(); ++it, count++) {
    }
    if (count != 0) {
        while (true) {}
    }
    sFrameCells.Init(sFrameMemory, 0x2AD4, 15, (int)"FrameManager");
    lbl_804D6FB8 = new FrameSystemMessage(4, 0);
    sNotice = new FrameNotice();
    sUnk = 0;
    sDrawEnabled = 1;
}

// Moves it n nodes on (back if negative). Past either end it gives the end
// (or, with wrap, stays at the end going forward / gives the first node
// going back).
FrameList::Iterator FrameList::Advance(Iterator it, s16 n, bool wrap) {
    if (n == 0) {
        return it;
    }
    if (n > 0) {
        ++it;
        while (--n != 0 && !it.AtEnd()) {
            ++it;
        }
        if (n == 0 || wrap) {
            return it;
        }
        return Iterator();
    }
    u32 back = -n;
    u32 index = IndexOf(it);
    if (back > index) {
        if (wrap) {
            return Begin();
        }
        return Iterator();
    }
    index -= back;
    return At(index);
}

// The first frame after the message window and the notice.
static FrameList::Iterator fn_8000A0B8() {
    FrameList::Iterator it = sFrames.Begin();
    ++it;
    ++it;
    return it;
}

// Deletes every frame but the message window and the notice.
extern "C" void fn_8000A0E4() {
    FrameList::Iterator it = fn_8000A0B8();
    while (!it.IsEnd()) {
        FrameList::Iterator next = sFrames.Advance(it, 1, true);
        Frame* frame = *it;
        delete frame;
        it = next;
    }
}

extern "C" void fn_8000A1A8() {
    lbl_804D6FB8->Update();
    fn_800095C4();
    if (sUpdateEnabled) {
        for (FrameList::Iterator it = sFrames.Begin(); !it.IsEnd(); ++it) {
            Frame* frame = *it;
            if (frame != lbl_804D6FB8 && !(frame->mFlags & 0xD0)) {
                frame->Update();
            }
        }
        fn_8000A24C();
    }
}

// Deletes the closed frames.
extern "C" void fn_8000A24C() {
    FrameList::Iterator it = fn_8000A0B8();
    while (!it.IsEnd()) {
        FrameList::Iterator next = sFrames.Advance(it, 1, true);
        Frame* frame = *it;
        if (frame->mFlags & 0x40) {
            delete frame;
            it = next;
        } else {
            ++it;
        }
    }
}

extern "C" Frame* fn_8000A330(int id) {
    for (FrameList::Iterator it = fn_8000A0B8(); !it.IsEnd(); ++it) {
        if (id == (*it)->_03) {
            return *it;
        }
    }
    return 0;
}

// Draws the frames below the menus (and the notice).
extern "C" void fn_8000A3AC() {
    if (sDrawEnabled) {
        lbl_804D7D30 = 0;
        for (FrameList::Iterator it = fn_8000A0B8(); !it.IsEnd(); ++it) {
            Frame* frame = *it;
            if (!(frame->mFlags & 1)) {
                fn_8000A4A0(frame);
            }
        }
        fn_8000A4A0(sNotice);
    }
}

// Draws the frames above the menus (and the message window).
extern "C" void fn_8000A430() {
    for (FrameList::Iterator it = fn_8000A0B8(); !it.IsEnd(); ++it) {
        Frame* frame = *it;
        if (frame->mFlags & 1) {
            fn_8000A4A0(frame);
        }
    }
    fn_8000A4A0(lbl_804D6FB8);
}

extern "C" void fn_8000A4A0(Frame* frame) {
    if (frame) {
        fn_8002F108();
        if (frame->mFlags & 0x80) {
            frame->mFlags &= 0x7F;
            return;
        }
        if (frame->IsVisible() && !(frame->mFlags & 0x40)) {
            frame->Draw();
        }
    }
}

bool Frame::IsVisible() const {
    return (mFlags >> 5) & 1 ? false : true;
}

extern "C" bool fn_8000A534(Frame* frame) {
    return sFrames.PushBack(frame);
}

extern "C" bool fn_8000A5EC(Frame* frame) {
    return sFrames.Remove(frame);
}
