#include "Worktop.h"

#include <utility>

namespace kitchen {
    bool Worktop::tryInteract(std::unique_ptr<Food>& heldFood, std::unique_ptr<Plate>& heldPlate) {
        //台上有脏盘时由 transferStack 处理，不能在脏盘上放食材或合盘
        if (!stack_.empty() || (heldFood != nullptr && heldPlate != nullptr)) {
            return false;
        }

        if (heldFood != nullptr) {
            //台上已有餐盘时，把手里的食材交给餐盘检查和接收
            if (plate_ != nullptr) {
                return plate_->tryAdd(heldFood);
            }

            //散装食材只能放到空台上
            if (food_ != nullptr) {
                return false;
            }

            food_ = std::move(heldFood);
            return true;
        }

        if (heldPlate != nullptr) {
            if (plate_ != nullptr) {
                //台上是空盘时放入手持盘里的食材，否则合入手持盘。
                if (plate_->size() == 0) {
                    return plate_->tryMergeFrom(*heldPlate);
                }
                return heldPlate->tryMergeFrom(*plate_);
            }
            //用手里的盘子收取台上散装食材，装盘失败时食材留在台上。
            if (food_ != nullptr) {
                return heldPlate->tryAdd(food_);
            }

            plate_ = std::move(heldPlate);
            return true;
        }

        //空手时，拿走台上的散装食材或整盘食物
        if (food_ != nullptr) {
            heldFood = std::move(food_);
            return true;
        }

        if (plate_ != nullptr) {
            heldPlate = std::move(plate_);
            return true;
        }

        return false;
    }
}
