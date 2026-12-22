#include "TrashBin.h"

namespace kitchen {
    bool TrashBin::tryDiscard(std::unique_ptr<Food>& heldFood,
                              const std::unique_ptr<Plate>& heldPlate) const {
        //人物同一时间只能拿一件物品，手持状态异常时保持原样
        if (heldFood != nullptr && heldPlate != nullptr) {
            return false;
        }

        //丢掉散装食材后，手里的食材指针变空
        if (heldFood != nullptr) {
            heldFood.reset();
            return true;
        }

        //拿着餐盘时，只清空里面的食材，手里还是原来那只盘
        if (heldPlate && !heldPlate->dirty() && heldPlate->size()) {
            heldPlate->clear();
            return true;
        }

        //空手时没有东西可以丢
        return false;
    }
}
