#include "Stove.h"

#include <cmath>
#include <utility>

namespace kitchen {
    const double kCookSeconds = 5.0;  //从放入开始计时，满5秒变熟
    const double kBurnSeconds = kCookSeconds + 10.0;  //变熟后再加热10秒才烧焦

    //锅里没有食材时直接显示空锅，不用等下一帧清除灭火标记
    StoveState Stove::state() const {
        if (!food_) {
            return StoveState::Empty;
        }

        if (hasBurntFood()) {
            if (onFire_) {
                return StoveState::OnFire;
            }
            return fireExtinguished_ ? StoveState::Extinguished : StoveState::Burnt;
        }

        return food_->heatState() == HeatState::Cooked ? StoveState::Cooked : StoveState::Heating;
    }

    bool Stove::tryPlace(std::unique_ptr<Food>& heldFood) {
        //锅里已占用、手里没有食材，或者食材不符合加热条件
        if (food_ != nullptr || heldFood == nullptr || !heldFood->canStartHeating()) {
            return false;
        }

        //把手里的食材移到锅里，下次 update 就开始累加时间
        food_ = std::move(heldFood);
        elapsedSeconds_ = 0.0;
        return true;
    }

    bool Stove::tryPlaceFromPlate(const std::unique_ptr<Plate>& heldPlate) {
        if (heldPlate == nullptr || !heldPlate->tryTakeForHeating(food_)) {
            return false;
        }
        elapsedSeconds_ = 0.0;
        return true;
    }

    bool Stove::tryPlate(const std::unique_ptr<Plate>& heldPlate) {
        //手里要有盘，锅里的食材必须已经熟了或烧焦了
        if (heldPlate == nullptr || food_ == nullptr || food_->heatState() == HeatState::Unheated) {
            return false;
        }

        //由餐盘检查容量并接手同一份食材，满盘时保留锅里的食材和计时
        if (!heldPlate->tryAdd(food_)) {
            return false;
        }

        elapsedSeconds_ = 0.0;
        return true;
    }

    bool Stove::tryTakeBurnt(std::unique_ptr<Food>& heldFood) {
        if (heldFood != nullptr || food_ == nullptr || food_->heatState() != HeatState::Burnt) {
            return false;
        }

        heldFood = std::move(food_);
        elapsedSeconds_ = 0.0;
        return true;
    }

    double Stove::progress() const {
        if (food_ == nullptr) {
            return 0.0;
        }

        //加热进度按前5秒计算。
        if (food_->heatState() == HeatState::Unheated) {
            return elapsedSeconds_ / kCookSeconds;
        }

        //熟食进度从变熟时算起，烧焦时停止计时，进度为1。
        return (elapsedSeconds_ - kCookSeconds) / (kBurnSeconds - kCookSeconds);
    }

    bool Stove::tryExtinguish() {
        if (!onFire_) {
            return false;
        }

        //灭火后保留焦食，取走前不会再次起火
        onFire_ = false;
        fireExtinguished_ = true;
        return true;
    }

    void Stove::update(double deltaSeconds, bool fireEnabled) {
        if (!std::isfinite(deltaSeconds) || deltaSeconds <= 0.0) {
            return;
        }

        if (!food_) {
            burntSeconds_ = 0.0;
            onFire_ = false;
            fireExtinguished_ = false;
            return;
        }

        if (onFire_) {
            return;
        }

        //只有开启火情的关卡才需要继续计时
        if (food_->heatState() == HeatState::Burnt) {
            if (fireEnabled && !fireExtinguished_) {
                burntSeconds_ += deltaSeconds;
                onFire_ = burntSeconds_ >= kFireDelay;
            }
            return;
        }

        burntSeconds_ = 0.0;
        fireExtinguished_ = false;
        elapsedSeconds_ += deltaSeconds;

        if (elapsedSeconds_ >= kCookSeconds && food_->heatState() == HeatState::Unheated) {
            food_->tryCook();
        }

        if (elapsedSeconds_ >= kBurnSeconds && food_->tryBurn()) {
            if (fireEnabled) {
                //这一帧超过烧焦时刻的部分也要算进起火倒计时
                burntSeconds_ = elapsedSeconds_ - kBurnSeconds;
                onFire_ = burntSeconds_ >= kFireDelay;
            }
            elapsedSeconds_ = kBurnSeconds;
        }
    }
}
