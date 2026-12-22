#include "CuttingStation.h"

#include <utility>

namespace kitchen {
    const double kCuttingSeconds = 2.0;  //切完一份食材需要的秒数

    //把人物手里的一份食材放到切配台上
    bool CuttingStation::tryPlace(std::unique_ptr<Food>& food) {
        //切好的蔬菜也能放回空台，是否可以切由 tryStartCutting 判断。
        if (food_ != nullptr || food == nullptr || food->heatState() != HeatState::Unheated) {
            return false;
        }
        if (food->type() != FoodType::Tomato && food->type() != FoodType::Lettuce) {
            return false;
        }

        food_ = std::move(food);

        finishWork();
        return true;
    }

    //切好以后，把同一份食材交回人物手中
    bool CuttingStation::tryTake(std::unique_ptr<Food>& hand) {
        //人物手里已有食材、台面为空，或者食材还没切好
        if (hand != nullptr || food_ == nullptr || !food_->isCut()) {
            return false;
        }

        //手里接到食材后，台上的 food_ 就变空了
        hand = std::move(food_);
        return true;
    }

    bool CuttingStation::tryPlate(const std::unique_ptr<Plate>& heldPlate) {
        if (heldPlate == nullptr || food_ == nullptr || !food_->isCut()) {
            return false;
        }

        //由餐盘检查容量和焦食限制，成功时接走台上的食材。
        return heldPlate->tryAdd(food_);
    }

    bool CuttingStation::tryStartCutting(int playerId, bool handsEmpty) {
        return food_ && food_->canCut() && beginWork(playerId, handsEmpty);
    }

    void CuttingStation::update(double deltaSeconds) {
        if (!advanceTime(deltaSeconds) || elapsedSeconds_ < kCuttingSeconds) {
            return;
        }

        //切好的食材留在台上，两个人都可以取走
        food_->tryCut();
        finishWork();
    }

    double CuttingStation::progress() const {
        if (!food_) {
            return 0.0;
        }

        //切好的食材重新放回台上时也算已经完成
        return food_->isCut() ? 1.0 : elapsedSeconds_ / kCuttingSeconds;
    }
}
