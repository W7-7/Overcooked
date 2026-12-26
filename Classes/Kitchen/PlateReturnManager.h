#pragma once
#include "DirtyPlateRack.h"
#include <utility>
#include <deque>

namespace kitchen {
    class PlateReturnManager {
        struct Meal {
            std::unique_ptr<Plate> plate;
            double remaining;  //顾客还有多少秒归还这只盘子
        };

        std::deque<Meal> meals_;

    public:
        int pending() const {
            return static_cast<int>(meals_.size());
        }

        //交单成功后菜品已经清空，把手里的原盘交给顾客，8秒后归还
        void served(std::unique_ptr<Plate>& hand) {
            if (hand && !hand->dirty() && hand->size() == 0) {
                meals_.push_back(Meal{std::move(hand), 8.0});
            }
        }

        void update(double dt, DirtyPlateRack& returns) {
            for (auto& meal : meals_) {
                meal.remaining -= dt;
            }
            //先交的盘子先归还，同一帧到时间的盘子都要送到回收台
            while (!meals_.empty() && meals_.front().remaining <= 0) {
                auto& plate = meals_.front().plate;
                plate->dirty_ = true;
                returns.receive(std::move(plate));
                meals_.pop_front();
            }
        }
    };
}
