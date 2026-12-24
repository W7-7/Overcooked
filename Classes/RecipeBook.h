#pragma once

#include <algorithm>
#include <vector>

namespace restaurant {

    enum class IngredientType { Lettuce, Tomato, Meat };
    enum class HeatState { Unheated, Cooked, Burnt };

    struct Ingredient {
        IngredientType type;
        bool chopped;
        HeatState heat;
    };

    enum class Dish { Salad, PanFriedMeat, TomatoMeatPlatter };

    struct IngredientRequirement {
        IngredientType type;
        HeatState heat;
        bool needsCut;

        //肉只要求煮熟，切过和没切过都可以
        bool accepts(const Ingredient& food) const {
            return food.type == type && food.heat == heat && (!needsCut || food.chopped);
        }
    };

    struct Recipe {
        Dish dish;
        std::vector<IngredientRequirement> requirements;

        bool matches(const std::vector<Ingredient>& plate) const {
            if (plate.size() != requirements.size()) {
                return false;
            }

            //只在副本里移除已经匹配的食材，同一份食材不能用两次
            auto remaining = plate;
            for (const auto& requirement : requirements) {
                auto found = std::find_if(remaining.begin(), remaining.end(),
                    [&requirement](const Ingredient& food) { return requirement.accepts(food); });
                if (found == remaining.end()) {
                    return false;
                }

                remaining.erase(found);
            }
            return true;
        }
    };

    class RecipeBook {
    public:
        //菜谱只记录食材和加工要求，交单分数仍由订单计算
        static const std::vector<Recipe>& recipes() {
            static const std::vector<Recipe> recipes = {
                {Dish::Salad,
                 {{IngredientType::Lettuce, HeatState::Unheated, true},
                  {IngredientType::Tomato, HeatState::Unheated, true}}},

                {Dish::PanFriedMeat, {{IngredientType::Meat, HeatState::Cooked, false}}},

                {Dish::TomatoMeatPlatter,
                 {{IngredientType::Tomato, HeatState::Cooked, true},
                  {IngredientType::Meat, HeatState::Cooked, false}}}
            };
            return recipes;
        }

        static bool matches(Dish dish, const std::vector<Ingredient>& plate) {
            for (const auto& recipe : recipes()) {
                if (recipe.dish == dish) {
                    return recipe.matches(plate);
                }
            }
            return false;
        }

        static bool identify(const std::vector<Ingredient>& plate, Dish& dish) {
            for (const auto& recipe : recipes()) {
                if (recipe.matches(plate)) {
                    dish = recipe.dish;
                    return true;
                }
            }
            return false;
        }
    };
}
