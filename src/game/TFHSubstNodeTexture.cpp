// main.dol 0x80049388-0x80049620: TFHSubstNodeTexture, the substance of a
// texture node: the GX texture (and palette) objects of the selected image.
// GetId is its key function, so this unit holds its RTTI and vtable; the
// kept copy of its (weak) destructor is in TFHNodeTexture.cpp.
#include "game/main/TFHSubstNode.h"

void TFHSubstNodeTexture::Load(u32 map, u32 image, u32 palette) {
    if (mImage != image || mPalette != palette) {
        mImage = image;
        mPalette = palette;
        TFHNodeTexture* node = mNode;
        u32 img = mImage < node->mImageCount ? mImage : 0;
        u32 pal = mPalette < node->mPaletteCount ? mPalette : 0;
        if (node->mPalettes != 0) {
            if (node->mPaletteEntries > 0x100) {
                while (true) {}
            }
            GXInitTlutObj(&mTlutObj, node->mPalettes + node->mPaletteStride * pal, node->mTlutFormat,
                          node->mPaletteEntries);
            node = mNode;
            GXInitTexObjCI(&mTexObj, node->mImages + node->mImageSize * img, node->mWidth, node->mHeight,
                           node->mFormat, node->mWrapS, node->mWrapT, 0, 0);
        } else {
            GXInitTexObj(&mTexObj, node->mImages + node->mImageSize * img, node->mWidth, node->mHeight,
                         node->mFormat, node->mWrapS, node->mWrapT, 0);
        }
        node = mNode;
        GXInitTexObjLOD(&mTexObj, node->mMinFilter, node->mMagFilter, node->mMinLod, node->mMaxLod, node->mLodBias,
                        node->mEdgeLod, node->mEdgeLod, 0);
    }
    if (mNode->mPalettes != 0) {
        if (map >= 16) {
            while (true) {}
        }
        GXLoadTlut(&mTlutObj, map);
        GXInitTexObjTlut(&mTexObj, map);
    }
    GXLoadTexObj(&mTexObj, map);
}

void TFHSubstNodeTexture::Update() {}

u32 TFHSubstNodeTexture::GetId() {
    return mNode->mId;
}
