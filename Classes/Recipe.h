#pragma once

#include "RecipeBook.h"

namespace restaurant {
    //保留原来的调用方式，餐盘显示、打包和交单共用同一套菜谱
    inline bool isVegetableSalad(const std::vector<Ingredient>& plate) {
        return RecipeBook::matches(Dish::Salad, plate);
    }

    inline bool isPanFriedMeat(const std::vector<Ingredient>& plate) {
        return RecipeBook::matches(Dish::PanFriedMeat, plate);
    }

    inline bool isTomatoMeatPlatter(const std::vector<Ingredient>& plate) {
        return RecipeBook::matches(Dish::TomatoMeatPlatter, plate);
    }

    inline bool tryIdentifyDish(const std::vector<Ingredient>& plate, Dish& dish) {
        return RecipeBook::identify(plate, dish);
    }
}
