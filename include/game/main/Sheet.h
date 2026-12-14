#ifndef GAME_MAIN_SHEET_H
#define GAME_MAIN_SHEET_H

// Text "sheets": ring buffers of lines shown by the message frames.
// ChargeSheet is in ChargeSheet.cpp, SysMsgSheet (the system message log,
// gSysMsgSheet) in SysMsgSheet.cpp. Class names come from their RTTI; method
// and member names are guesses.
class ChargeSheet {
public:
    /* 0x0 */ s16 mCount;
    /* 0x2 */ s16 mHead; // the newest line
    /* 0x4 */ // vtable (data members are declared first)

    // Line i (from the oldest), or "" if out of range.
    virtual const char* GetLine(int i);
    virtual u16 GetLine2(int i); // the tag of line i
    virtual char* GetEntry(int i) = 0;
    virtual int GetCapacity() = 0;
    virtual void SetTag(int i, int tag) = 0;
    virtual u16 GetTag(int i) = 0;

    // Appends text (len bytes), wrapping it into lines.
    void Load(u16 len, const char* text, int arg);
};

class SysMsgSheet : public ChargeSheet {
public:
    // Line i, counted back from the newest.
    virtual const char* GetLine(int i);
    virtual u16 GetLine2(int i); // the tag of line i
    virtual char* GetEntry(int i);
    virtual int GetCapacity();
    virtual void SetTag(int i, int tag);
    virtual u16 GetTag(int i);

    void Load(u16 len, const char* text, int arg);

    /* 0x0008 */ char mEntries[100][0x3B];
    /* 0x1714 */ u16 mTags[100];
};

extern SysMsgSheet gSysMsgSheet;

#endif
