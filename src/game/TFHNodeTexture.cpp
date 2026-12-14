// main.dol 0x80040ECC-0x800415E8: TFHNodeTexture, a texture node (type 6):
// image and palette data loaded into the second (texture) heap, heap[1],
// and flushed from the data cache; the factory of its TFHSubstNodeTexture.
#include "game/main/TFHSubstNodeReady.h"

extern "C" void DCStoreRange(void* addr, u32 size);

TFHNodeTexture::TFHNodeTexture() : mImageCount(0), mImages(0), mPaletteEntries(0), mPalettes(0) {
    mType = 6;
}

TFHNodeTexture::~TFHNodeTexture() {}

void TFHNodeTexture::Load(DataStream* stream, u32* heap) {
    TFHNode::Load(stream, heap);
    stream->Read(&mWrapS, 4);
    stream->Read(&mWrapT, 4);
    stream->Read(&mMinFilter, 4);
    stream->Read(&mMagFilter, 4);
    stream->Read(&mLodBias, 4);
    stream->Read(&mEdgeLod, 1);
    stream->Read(&mMinLod, 1);
    stream->Read(&mMaxLod, 1);
    stream->Read(&mPaletteCount, 4);
    u8 b;
    stream->Read(&b, 1);
    mTlutFormat = b;
    stream->Read(&mPaletteEntries, 4);
    mPaletteStride = (mPaletteEntries * 2 + 0x1F) & ~0x1F;
    stream->Read(&mWidth, 2);
    stream->Read(&mHeight, 2);
    stream->Read(&mFormat, 4);
    stream->Read(&mImageCount, 4);
    stream->Read(&mImageSize, 4);
    mImages = (u8*)heap[1];
    heap[1] += mImageSize * mImageCount;
    stream->Read(mImages, mImageSize * mImageCount);
    if (mPaletteEntries != 0) {
        mPalettes = (u8*)heap[1];
        heap[1] += mPaletteStride * mPaletteCount;
        for (u32 i = 0; i < mPaletteCount; i++) {
            stream->Read(mPalettes + mPaletteStride * i, mPaletteEntries * 2);
        }
    }
    DCStoreRange(mImages, mImageSize * mImageCount);
    DCStoreRange(mPalettes, mPaletteStride * mPaletteCount);
}

void TFHNodeTexture::CalcInstanceSize(u32* heap) {
    *heap += sizeof(TFHSubstNodeTexture);
}

void* TFHNodeTexture::CreateInstance(u32* heap, TFHModelSubstance* owner) {
    TFHSubstNodeTexture* inst = new (heap) TFHSubstNodeTexture(this, heap, owner);
    if (inst != 0 && !(inst->mFlags & 1)) {
        inst->~TFHSubstNodeTexture();
        inst = 0;
    }
    return inst;
}

void TFHNodeTexture::CalcSize(u32* size, DataStream* stream) {
    TFHNode::CalcSize(size, stream);
    stream->Seek(0x17, 0);
    u32 paletteCount;
    stream->Read(&paletteCount, 4);
    stream->Seek(1, 0);
    u32 paletteEntries;
    stream->Read(&paletteEntries, 4);
    u32 paletteStride = (paletteEntries * 2 + 0x1F) & ~0x1F;
    stream->Seek(8, 0);
    u32 rows;
    stream->Read(&rows, 4);
    u32 pitch;
    stream->Read(&pitch, 4);
    if (pitch & 0x1F) {
        while (true) {}
    }
    size[1] += pitch * rows;
    size[1] += paletteStride * paletteCount;
    stream->Seek(pitch * rows, 0);
    stream->Seek(paletteCount * (paletteEntries * 2), 0);
}
