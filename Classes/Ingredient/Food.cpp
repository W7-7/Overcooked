#include "Food.h"

namespace kitchen {
    bool Food::canCut() const {
        //如果已经切过或者已加热过则不能切
        if (isCut_ || heatState_ != HeatState::Unheated) {
            return false;
        }

        //只有生菜和番茄可以切
        if (type_ == FoodType::Lettuce || type_ == FoodType::Tomato) {
            return true;
        }

        return false;
    }

    bool Food::canStartHeating() const {
        //已加热过不能再加热
        if (heatState_ != HeatState::Unheated) {
            return false;
        }

        //生肉可以直接加热
        if (type_ == FoodType::Meat) {
            return true;
        }

        //番茄要切了过后才能加热
        if (type_ == FoodType::Tomato) {
            return isCut_;
        }

        return false;
    }

    bool Food::tryCut() {
        if (!canCut()) {
            return false;
        }

        isCut_ = true;
        return true;
    }

    //尝试把食材变熟
    bool Food::tryCook() {
        if (!canStartHeating()) {
            return false;
        }

        heatState_ = HeatState::Cooked;
        return true;
    }

    //尝试把食材烧焦
    bool Food::tryBurn() {
        //如果还没熟就不能烧焦
        if (heatState_ != HeatState::Cooked) {
            return false;
        }

        heatState_ = HeatState::Burnt;
        return true;
    }
}
