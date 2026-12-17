#pragma once
#include "DirtyPlateRack.h"
#include <deque>

namespace kitchen {
class PlateReturnManager {
    struct Meal {
        std::unique_ptr<Plate> plate;
        double remaining;
    };
    std::deque<Meal> meals_;
public:
    int pending() const { return int(meals_.size()); }
    // Called after a successful delivery has removed the food.
    void served(std::unique_ptr<Plate>& hand) {
        if (hand && !hand->dirty() && hand->size() == 0)
            meals_.push_back(Meal{std::move(hand), 8.0});
    }
    void update(double dt, DirtyPlateRack& returns) {
        for (auto& meal : meals_) meal.remaining -= dt;
        while (!meals_.empty() && meals_.front().remaining <= 0) {
            auto& plate = meals_.front().plate;
            plate->dirty_ = true;
            returns.receive(std::move(plate));
            meals_.pop_front();
        }
    }
};
}
