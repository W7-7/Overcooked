#include "Plate.h"

#include <utility>

namespace kitchen {
    constexpr int Plate::kMaxFoodCount;

    bool Plate::tryAdd(std::unique_ptr<Food>& food) {
        //脏盘即使是空的也不能装菜
        if (dirty_) {
            return false;
        }
        //没有食材或者盘里已满，就不能装盘
        if (food == nullptr || size() >= kMaxFoodCount) {
            return false;
        }

        //焦食只能单独放在空盘里，不能与正常食材混装。
        if (!foods_.empty() && (foods_.front()->heatState() == HeatState::Burnt ||
                                food->heatState() == HeatState::Burnt)) {
            return false;
        }
        if (food->heatState() == HeatState::Unheated && !food->isCut()) {
            return false;
        }

        foods_.push_back(std::move(food));
        return true;
    }

    bool Plate::tryMergeFrom(Plate& other) {
        //合盘前先检查两只盘子，任何一只是脏盘就保留原样
        if (dirty_ || other.dirty_) {
            return false;
        }
        if (this == &other || other.size() == 0 || size() + other.size() > kMaxFoodCount) {
            return false;
        }

        //焦食只能单独盛放，有焦食的盘子不参与合盘。
        if (other.foodAt(0).heatState() == HeatState::Burnt) {
            return false;
        }
        if (size() > 0 && foodAt(0).heatState() == HeatState::Burnt) {
            return false;
        }

        //先留好全部空间，再按原顺序转移食材，两只盘子都保留。
        foods_.reserve(size() + other.size());
        for (auto& food : other.foods_) {
            foods_.push_back(std::move(food));
        }
        other.clear();
        return true;
    }

    bool Plate::tryTakeForHeating(std::unique_ptr<Food>& pot) {
        if (pot != nullptr) {
            return false;
        }

        for (auto it = foods_.begin(); it != foods_.end(); ++it) {
            if ((*it)->canStartHeating()) {
                pot = std::move(*it);
                foods_.erase(it);
                return true;
            }
        }
        return false;
    }

    void Plate::clear() {
        foods_.clear();
    }
}
