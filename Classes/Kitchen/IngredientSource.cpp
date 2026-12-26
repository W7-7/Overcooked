#include "IngredientSource.h"

namespace kitchen {
    bool IngredientSource::tryTake(std::unique_ptr<Food>& heldFood,
                                   const std::unique_ptr<Plate>& heldPlate) const {
        //手里有食材或餐盘时直接返回，保留手里的物品
        if (heldFood != nullptr || heldPlate != nullptr) {
            return false;
        }

        //每次成功取料都创建一份新的原料，交给手里的食材指针管理
        heldFood.reset(new Food(type_));
        return true;
    }
}
