// main.dol 0x80019344-0x80019524: CellArray::Iterator. Names are guesses.
#include "game/main/CellArray.h"

CellArray::Iterator::Iterator(CellArray* array) {
    mIndex = 0;
    mArray = array;
    SkipUnused();
}

void CellArray::Iterator::First() {
    mIndex = 0;
    SkipUnused();
}

bool CellArray::Iterator::IsEnd() const {
    return mIndex >= mArray->mCount;
}

void* CellArray::Iterator::Get() const {
    return mArray->mCells + mIndex * mArray->mCellSize;
}

void CellArray::Iterator::Next() {
    if (mIndex >= mArray->mCount) {
        while (true) {}
    }
    mIndex++;
    SkipUnused();
}

void CellArray::Iterator::SkipUnused() {
    while (mIndex < mArray->mCount) {
        if (mArray->mUsed[mIndex] != 0) {
            return;
        }
        mIndex++;
    }
}
