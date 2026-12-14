#ifndef GAME_MAIN_SERLOADER_H
#define GAME_MAIN_SERLOADER_H

// Serial loaders: sequential readers over a data source. SerLoader and
// SerLoaderBuffered are in SerLoader.cpp, SerLoaderMem in SerLoaderMem.cpp,
// SerLoaderDisk in SerLoaderDisk.cpp, SerLoaderAMem in SerLoaderAMem.cpp and
// SerLoaderPackTfhFile in SerLoaderPackTfhFile.cpp. Class names come from their RTTI;
// method and member names are guesses.

extern "C" void fn_80018378(void* p); // frees to the game heap

class SerLoader {
public:
    static void operator delete(void* p) {
        fn_80018378(p);
    }

    SerLoader(u32 arg) : m0(arg) {}

    /* 0x0 */ u32 m0;
    /* 0x4 */ // vtable (data members are declared first)

    virtual ~SerLoader() {}
    virtual void Read(void* dst, u32 size) = 0;
    virtual bool IsEnd() = 0;
    // The read position.
    virtual u32 Tell() = 0;
    // Moves the read position by offset (from the start if whence is 1).
    virtual void Seek(int offset, int whence) = 0;
};

// A loader reading from a buffer of mSize bytes.
class SerLoaderBuffered : public SerLoader {
public:
    SerLoaderBuffered(u32 size, u32 arg);
    virtual ~SerLoaderBuffered() {}
    virtual void Read(void* dst, u32 size);
    virtual bool IsEnd();
    virtual u32 Tell() {
        return mPos;
    }
    virtual void Seek(int offset, int whence);

    /* 0x08 */ u32 mSize;
    /* 0x0C */ u8* mBuffer;
    /* 0x10 */ u32 mPos;
};

// One block of a SerLoaderMem.
struct SerMemSegment {
    /* 0x0 */ u8* mStart;
    /* 0x4 */ u32 mSize;
};

// A loader over a list of memory blocks (ending with a null one), read as
// one stream.
class SerLoaderMem : public SerLoader {
public:
    SerLoaderMem(SerMemSegment* segments) : SerLoader(0) {
        mSegments = segments;
        mSegment = segments;
        mCur = segments->mStart;
        mPos = 0;
    }
    // The destructor and Tell are inline: their copies come after the
    // other methods in SerLoaderMem.cpp, as the vtable needs them.
    virtual ~SerLoaderMem() {}
    virtual void Read(void* dst, u32 size);
    virtual bool IsEnd();
    virtual u32 Tell() {
        return mPos;
    }
    virtual void Seek(int offset, int whence);

    void Skip(u32 size);
    void Rewind() {
        mSegment = mSegments;
        mCur = mSegment->mStart;
        mPos = 0;
    }

    /* 0x08 */ SerMemSegment* mSegments;
    /* 0x0C */ SerMemSegment* mSegment;
    /* 0x10 */ u8* mCur; // null at the end
    /* 0x14 */ u32 mPos;
};

// A loader over a disc file, read whole into a block of the given heap.
class SerLoaderDisk : public SerLoaderBuffered {
public:
    SerLoaderDisk(int file, u32 arg, int heap);
    virtual ~SerLoaderDisk();

    /* 0x14 */ void* mData;
};

// A loader over the entry with a given id of a TFH pack file (read whole
// into heap 4).
class SerLoaderPackTfhFile : public SerLoaderBuffered {
public:
    SerLoaderPackTfhFile(int file, u32 id, u32 arg);
    virtual ~SerLoaderPackTfhFile();

    // The big-endian word at offset of the file.
    u32 ReadU32(u32 offset);

    /* 0x14 */ u8* mData;
    /* 0x18 */ u32 mFileSize;
};

// A loader over data copied in from ARAM.
class SerLoaderAMem : public SerLoaderBuffered {
public:
    SerLoaderAMem(u32 aramAddr, u32 size, void* buffer, u32 arg);
    virtual ~SerLoaderAMem();
};

#endif
