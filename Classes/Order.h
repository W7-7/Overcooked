#pragma once

#include "Recipe.h"

namespace restaurant {

    enum class Dish {
        Salad,
        PanFriedMeat,
        TomatoMeatPlatter
    };
    inline bool tryIdentifyDish(const std::vector<Ingredient>& ingredients, Dish& dish)
    {
        if (isVegetableSalad(ingredients)) {
            dish = Dish::Salad;
            return true;
        }
        if (isPanFriedMeat(ingredients)) {
            dish = Dish::PanFriedMeat;
            return true;
        }
        if (isTomatoMeatPlatter(ingredients)) {
            dish = Dish::TomatoMeatPlatter;
            return true;
        }
        return false;
    }
    class Order {
    public:
        explicit Order(int seconds = 60, Dish dish = Dish::Salad)
            : remainingSeconds_(seconds), dish_(dish)
        {
        }

        void tickOneSecond()
        {
            if (!completed_ && remainingSeconds_ > 0) {
                --remainingSeconds_;
            }
        }

        int deliver(const std::vector<Ingredient>& plate)
        {
            if (completed_ || remainingSeconds_ <= 0) {
                return 0;
            }

            int points = 0;
            switch (dish_) {
                case Dish::Salad:
                    points = isVegetableSalad(plate) ? 60 : 0;
                    break;
                case Dish::PanFriedMeat:
                    points = isPanFriedMeat(plate) ? 50 : 0;
                    break;
                case Dish::TomatoMeatPlatter:
                    points = isTomatoMeatPlatter(plate) ? 100 : 0;
                    break;
            }

            if (points > 0) {
                completed_ = true;
            }
            return points;
        }
        Dish dish() const
        {
            return dish_;
        }
        bool isActive() const
        {
            return !completed_ && remainingSeconds_ > 0;
        }

        int remainingSeconds() const
        {
            return remainingSeconds_;
        }
    private:
        int remainingSeconds_;
        Dish dish_;
        bool completed_ = false;
    };
    enum class DeliveryStatus {
        Served,
        BurntFood,
        InvalidRecipe,
        NoActiveOrder
    };

    struct DeliveryResult {
        DeliveryStatus status;
        int points;
        int tip = 0;
    };
    class OrderQueue {
    public:
        void addOrder(int seconds = 60, Dish dish = Dish::Salad)
        {
            orders_.emplace_back(seconds, dish);
        }

        bool tryAddOrder(std::size_t maxActiveOrders, int seconds, Dish dish)
        {
            std::size_t activeCount = 0;

            for (const auto& order : orders_) {
                if (order.isActive()) {
                    ++activeCount;
                }
            }

            if (activeCount >= maxActiveOrders) {
                return false;
            }

            addOrder(seconds, dish);
            return true;
        }

        int tickOneSecond()
        {
            int expiredCount = 0;

            for (auto& order : orders_) {
                const bool wasActive = order.isActive();
                order.tickOneSecond();
                if (wasActive && !order.isActive()) {
                    ++expiredCount;
                }
            }
            if (expiredCount > 0) {
                orderedDeliveryStreak_ = 0;
            }
            return expiredCount;
        }
        int deliver(const std::vector<Ingredient>& plate)
        {
            for (auto& order : orders_) {
                const int points = order.deliver(plate);
                if (points > 0) {
                    return points;
                }
            }
            return 0;
        }
        DeliveryResult submitPlate(const std::vector<Ingredient>& plate)
        {
            for (const auto& ingredient : plate) {
                if (ingredient.heat == HeatState::Burnt) {
                    return { DeliveryStatus::BurntFood, 0 };
                }
            }

            Dish dish{};
            if (!tryIdentifyDish(plate, dish)) {
                return { DeliveryStatus::InvalidRecipe, 0 };
            }

            bool isFirstActiveOrder = true;

            for (auto& order : orders_) {
                if (!order.isActive()) {
                    continue;
                }

                if (order.dish() != dish) {
                    isFirstActiveOrder = false;
                    continue;
                }

                const int secondsLeft = order.remainingSeconds();
                const int points = order.deliver(plate);
                if (points == 0) {
                    return { DeliveryStatus::NoActiveOrder, 0 };
                }

                if (isFirstActiveOrder) {
                    ++orderedDeliveryStreak_;
                }
                else {
                    orderedDeliveryStreak_ = 0;
                }

                const int baseTip = secondsLeft >= 40 ? 15 :
                    secondsLeft >= 20 ? 10 : 5;
                const int multiplier = orderedDeliveryStreak_ >= 3 ? 2 : 1;
                return { DeliveryStatus::Served, points, baseTip * multiplier };
            }

            return { DeliveryStatus::NoActiveOrder, 0 };
        }
        int remainingSeconds(std::size_t index) const
        {
            return orders_.at(index).remainingSeconds();
        }
        const std::vector<Order>& orders() const
        {
            return orders_;
        }
    private:
        std::vector<Order> orders_;
        int orderedDeliveryStreak_ = 0;
    };

}