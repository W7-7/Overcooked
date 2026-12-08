#pragma once

#include "Recipe.h"

namespace restaurant {

    class SaladOrder {
    public:
        explicit SaladOrder(int seconds = 60) : remainingSeconds_(seconds)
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
            if (completed_ || remainingSeconds_ <= 0 || !isVegetableSalad(plate)) {
                return 0;
            }

            completed_ = true;
            return 60;
        }

    private:
        int remainingSeconds_;
        bool completed_ = false;
    };

}
