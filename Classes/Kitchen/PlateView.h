#pragma once

#include "Plate.h"
#include "cocos2d.h"
#include <array>

namespace kitchen {
    const char* foodImagePath(const Food& food);

    //以盘心为原点。手持与台面只需设置整体缩放和位置。
    class PlateView : public cocos2d::Node {
    public:
        CREATE_FUNC(PlateView);
        bool init() override;
        void refresh(const Plate* plate);
        //干净盘和脏盘按实际数量叠放，手里或台上没有盘子时隐藏
        void stack(int count, bool dirty);

    private:
        std::vector<cocos2d::Sprite*> pile_;
        cocos2d::DrawNode* stains_ = nullptr;
        bool stacked_ = false;
        cocos2d::Sprite* base_ = nullptr;
        std::array<cocos2d::Sprite*, Plate::kMaxFoodCount> layers_{};
        std::array<const char*, Plate::kMaxFoodCount> previous_{};
    };
}
