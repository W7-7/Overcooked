#ifndef OVERCOOKED_KITCHEN_TRASH_BIN_H
#define OVERCOOKED_KITCHEN_TRASH_BIN_H

#include "Food.h"
#include "Plate.h"

#include <memory>

namespace kitchen {

    class TrashBin {
    public:
        //丢掉手里的散装食材，或清空手里的餐盘并保留盘子
        bool tryDiscard(std::unique_ptr<Food>& heldFood,
                        const std::unique_ptr<Plate>& heldPlate) const;
    };
}

#endif
