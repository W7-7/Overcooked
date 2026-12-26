#ifndef OVERCOOKED_KITCHEN_STOVE_H
#define OVERCOOKED_KITCHEN_STOVE_H

#include "Food.h"
#include "Plate.h"

#include <memory>

namespace kitchen {

    enum class StoveState { Empty, Heating, Cooked, Burnt, OnFire, Extinguished };

    class Stove {
    private:
        std::unique_ptr<Food> food_;  //锅里正在加工的一份食材
        double elapsedSeconds_ = 0.0;  //从放进锅开始累计的时间
        double burntSeconds_ = 0.0;
        bool onFire_ = false;
        bool fireExtinguished_ = false;

    public:
        StoveState state() const;

        //起火和灭火后锅里仍然是焦食
        bool hasBurntFood() const {
            return food_ && food_->heatState() == HeatState::Burnt;
        }

        //空锅只接收生肉和已切的未加热番茄，放入后自动开始加热
        bool tryPlace(std::unique_ptr<Food>& heldFood);

        //空锅接收盘中第一份可加热食材，玩家仍拿着原盘。
        bool tryPlaceFromPlate(const std::unique_ptr<Plate>& heldPlate);

        //熟食可装盘，焦食只能盛入空盘。
        bool tryPlate(const std::unique_ptr<Plate>& heldPlate);

        //空手取走焦食，之后交给垃圾桶处理。
        bool tryTakeBurnt(std::unique_ptr<Food>& heldFood);

        //烧焦后再过5秒起火，红色进度条也用这个时长
        static constexpr double kFireDelay = 5.0;

        bool extinguished() const {
            return fireExtinguished_;
        }

        double fireTime() const {
            return burntSeconds_;
        }

        //每帧传入经过的时间，暂停时停止计时
        void update(double deltaSeconds, bool fireEnabled = false);

        bool isOnFire() const {
            return onFire_;
        }

        bool tryExtinguish();

        //查看锅里的食材
        const Food* food() const {
            return food_.get();
        }

        //当前阶段的进度，范围是0到1。变熟时重新从0开始，显示烧焦前的进度。
        //空锅为0，烧焦为1。界面根据 state() 决定是否显示进度条。
        double progress() const;

        double elapsedSeconds() const {
            return elapsedSeconds_;
        }
    };
}

#endif
