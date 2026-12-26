#include "PlateRack.h"
#include <utility>

namespace kitchen {
    bool PlateRack::tryTake(std::unique_ptr<Food>& food, DishPtr& hand) {
        //手里有食材时先试着装盘，装不进去就不取盘，食材也留在手里
        if (hand || clean_.empty() || (food && !clean_.back()->tryAdd(food))) {
            return false;
        }
        hand = std::move(clean_.back());
        clean_.pop_back();
        return true;
    }

    bool PlateRack::putBack(DishPtr& hand) {
        //盘架只收干净的空盘，放回失败时盘子还在手里
        if (!hand || hand->dirty() || hand->size()) {
            return false;
        }
        clean_.push_back(std::move(hand));
        return true;
    }
}
