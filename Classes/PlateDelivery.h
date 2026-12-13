#pragma once

#include "Order.h"
#include "Kitchen/Plate.h"

namespace restaurant {

    inline std::vector<Ingredient> readPlateIngredients(const kitchen::Plate& plate)
    {
        std::vector<Ingredient> ingredients;

        for (int i = 0; i < plate.size(); ++i) {
            const kitchen::Food& food = plate.foodAt(i);
            Ingredient ingredient{
                IngredientType::Lettuce, food.isCut(), HeatState::Unheated
            };

            switch (food.type()) {
                case kitchen::FoodType::Lettuce:
                    ingredient.type = IngredientType::Lettuce;
                    break;
                case kitchen::FoodType::Tomato:
                    ingredient.type = IngredientType::Tomato;
                    break;
                case kitchen::FoodType::Meat:
                    ingredient.type = IngredientType::Meat;
                    break;
            }

            switch (food.heatState()) {
                case kitchen::HeatState::Unheated:
                    ingredient.heat = HeatState::Unheated;
                    break;
                case kitchen::HeatState::Cooked:
                    ingredient.heat = HeatState::Cooked;
                    break;
                case kitchen::HeatState::Burnt:
                    ingredient.heat = HeatState::Burnt;
                    break;
            }

            ingredients.push_back(ingredient);
        }

        return ingredients;
    }

    inline bool tryIdentifyKitchenDish(const kitchen::Plate& plate, Dish& dish)
    {
        return tryIdentifyDish(readPlateIngredients(plate), dish);
    }

    inline DeliveryResult submitKitchenPlate(OrderQueue& orders, kitchen::Plate& plate)
    {
        const DeliveryResult result = orders.submitPlate(readPlateIngredients(plate));
        if (result.status == DeliveryStatus::Served) {
            plate.clear();
        }
        return result;
    }

}