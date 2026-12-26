#ifndef OVERCOOKED_KITCHEN_STATION_PROGRESS_BAR_H
#define OVERCOOKED_KITCHEN_STATION_PROGRESS_BAR_H

#include "cocos2d.h"
#include "base/CCRefPtr.h"

namespace kitchen {
    class ManualStation;
    class Stove;

    //场景统一推进工位时间。进度条只读工位状态，每次刷新时选择对应的贴图。
    class StationProgressBar : public cocos2d::Sprite {
    public:
        CREATE_FUNC(StationProgressBar);

        bool init() override;
        void refresh(const ManualStation& station);

        void refresh(const Stove& stove, bool fireEnabled = false);

    private:
        int shownFrame_ = 0;

        //灶台和缺少贴图的手动工位共用这条色条
        bool drawProgress_ = false;
        void drawBar(double ratio, const cocos2d::Color4F& fill, bool red);
        cocos2d::DrawNode* heatBar_ = nullptr;

        void showProgress(double progress);
    };
}

#endif
