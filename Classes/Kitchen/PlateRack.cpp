#include "PlateRack.h"
namespace kitchen {
bool PlateRack::tryTake(std::unique_ptr<Food>& food, DishPtr& hand) {
    if (hand || clean.empty() || (food && !clean.back()->tryAdd(food))) return false;
    hand = std::move(clean.back());
    clean.pop_back();
    return true;
}
bool PlateRack::putBack(DishPtr& hand) {
    if (!hand || hand->dirty() || hand->size()) return false;
    clean.push_back(std::move(hand));
    return true;
}
}
