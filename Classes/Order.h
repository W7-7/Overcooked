#pragma once

#include "Recipe.h"

namespace restaurant {

    enum class Dish {
        Salad,
        PanFriedMeat,
        TomatoMeatPlatter
    };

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
        int remainingSeconds() const
        {
            return remainingSeconds_;
        }
    private:
        int remainingSeconds_;
        Dish dish_;
        bool completed_ = false;
    };

    class OrderQueue {
    public:
        void addOrder(int seconds = 60, Dish dish = Dish::Salad)
        {
            orders_.emplace_back(seconds, dish);
        }
        void tickOneSecond()
        {
            for (auto& order : orders_) {
                order.tickOneSecond();
            }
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
        int remainingSeconds(std::size_t index) const
        {
            return orders_.at(index).remainingSeconds();
        }
    private:
        std::vector<Order> orders_;
    };

}