#pragma once
#include "Plate.h"

namespace kitchen {
    class PlateRack {
        using DishPtr = std::unique_ptr<Plate>;
        std::vector<DishPtr> clean_;  //盘架上可以取走的干净空盘
    public:
        //开局时一次放好这关的盘子，以后取盘时不再新建
        explicit PlateRack(int count) {
            for (int i = 0; i < count; ++i) {
                clean_.emplace_back(new Plate());
            }
        }

        int available() const {
            return static_cast<int>(clean_.size());
        }

        bool tryTake(std::unique_ptr<Food>& food, DishPtr& hand);
        bool putBack(DishPtr& hand);
    };
}
