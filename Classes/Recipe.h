#pragma once

#include <vector>

namespace restaurant {

    enum class IngredientType { Lettuce, Tomato, Meat };
    enum class HeatState { Unheated, Cooked, Burnt };

    struct Ingredient {
        IngredientType type;
        bool chopped;
        HeatState heat;
    };

    inline bool isVegetableSalad(const std::vector<Ingredient>& plate)
    {
        if (plate.size() != 2) {
            return false;
        }

        for (const auto& ingredient : plate) {
            if (!ingredient.chopped || ingredient.heat != HeatState::Unheated) {
                return false;
            }
        }

        return (plate[0].type == IngredientType::Lettuce &&
            plate[1].type == IngredientType::Tomato) ||
            (plate[0].type == IngredientType::Tomato &&
                plate[1].type == IngredientType::Lettuce);
    }

    inline bool isPanFriedMeat(const std::vector<Ingredient>& plate)
    {
        return plate.size() == 1 &&
            plate[0].type == IngredientType::Meat &&
            plate[0].heat == HeatState::Cooked;
    }
    inline bool isTomatoMeatPlatter(const std::vector<Ingredient>& plate)
    {
        if (plate.size() != 2) {
            return false;
        }

        const auto isCookedChoppedTomato = [](const Ingredient& ingredient) {
            return ingredient.type == IngredientType::Tomato &&
                ingredient.chopped &&
                ingredient.heat == HeatState::Cooked;
            };

        return (isCookedChoppedTomato(plate[0]) && isPanFriedMeat({ plate[1] })) ||
            (isCookedChoppedTomato(plate[1]) && isPanFriedMeat({ plate[0] }));
    }
}