#pragma once
#include "Plate.h"

namespace kitchen {
class PlateRack {
    using DishPtr = std::unique_ptr<Plate>;
    std::vector<DishPtr> clean;
public:
    explicit PlateRack(int count) {
        for (int i = 0; i < count; ++i) clean.emplace_back(new Plate());
    }
    int available() const { return int(clean.size()); }
    bool tryTake(std::unique_ptr<Food>& food, DishPtr& hand);
    bool putBack(DishPtr& hand);
};
}
