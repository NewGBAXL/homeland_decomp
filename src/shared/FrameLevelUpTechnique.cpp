// The list of techniques learned on levelling up (alone and client): a
// scrolling frame with its own strategy, showing the last 7 and hidden
// while the list is empty.
#include "game/RelMenu.h"

extern "C" int fn_8002DF28(s16 x, s16 y, int color, const char* format, ...);
const char* AbioName(int id); // a technique's name (CAbio.cpp), placeholder

class FrameLevelUpTechniqueStrategy : public MenuStrategy {
public:
    FrameLevelUpTechniqueStrategy(MenuFrame* frame) {
        mFrame = frame;
        mCount = 0;
    }
    virtual void DrawItem(int index, const MenuPoint& pos, MenuFrame* frame) const;
    void Set(int count, const u8* techs);

    /* 0x08 */ MenuFrame* mFrame;
    /* 0x0C */ int mCount;
    /* 0x10 */ u8 mTechs[7];
};

class FrameLevelUpTechnique : public MenuFrameScroll {
public:
    FrameLevelUpTechnique();
    virtual ~FrameLevelUpTechnique();
    virtual void DrawCursor() {}
    virtual void DrawBar(const MenuPos& pos) {}
    void Set(int count, const u8* techs);

    /* 0x68 */ FrameLevelUpTechniqueStrategy mStrategy;
};


void FrameLevelUpTechniqueStrategy::DrawItem(int index, const MenuPoint& pos, MenuFrame* frame) const {
    if (index != -1 && index < mCount) {
        const char* name = AbioName(mTechs[index]);
        fn_8002DF28(pos.x, pos.y, 0, name);
    }
}

void FrameLevelUpTechniqueStrategy::Set(int count, const u8* techs) {
    mCount = count;
    int n = mCount < 7 ? mCount : 7;
    int skip = mCount - 7;
    s32 shown = n;
    techs += skip < 0 ? 0 : skip;
    for (int i = 0; i < n; i++) {
        mTechs[i] = techs[i];
    }
    static const u8 kHidden = 0x20;
    if (mCount == 0) {
        mFrame->mFlags |= kHidden;
    } else {
        mFrame->mFlags &= ~0x20;
    }
    ((MenuFrameRowCol*)mFrame)->SetCount(shown);
}

FrameLevelUpTechnique::FrameLevelUpTechnique() : mStrategy(this) {
    MenuGrid grid = {0, 0x14, 0x164, 0, 0, 1};
    static const int kRows[1] = {7}; // rows shown
    grid.mHeight = kRows[0] * 0x17 + 0x10;
    grid.mRows = kRows[0];
    MenuFrameScroll::Init(MenuPoint(0x14, 0x4C), &grid, 0, &mStrategy);
}

void FrameLevelUpTechnique::Set(int count, const u8* techs) {
    mStrategy.Set(count, techs);
}

FrameLevelUpTechnique::~FrameLevelUpTechnique() {}
