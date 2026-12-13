#include "Stove.h"

#include <cmath>
#include <utility>

namespace kitchen {
	const double CookSeconds = 5.0;//从放入开始计时，满5秒变熟
	const double BurnSeconds = 12.0;//从放入开始计时，满12秒烧焦

	bool Stove::tryPlace(unique_ptr<Food>& heldFood) {
		//锅里已占用、手里没有食材，或者食材不符合加热条件
		if (food_ != nullptr || heldFood == nullptr || !heldFood->canStartHeating()) {
			return false;
		}

		//把手里的食材移到锅里，下次 update 就开始累加时间
		food_ = move(heldFood);
		elapsedSeconds_ = 0.0;
		return true;
	}

	bool Stove::tryPlate(const unique_ptr<Plate>& heldPlate) {
		//手里要有盘，锅里也要有熟食
		if (heldPlate == nullptr || food_ == nullptr || food_->heatState() != HeatState::Cooked) {
			return false;
		}

		//由餐盘检查容量并接手同一份食材，满盘时保留锅里的食材和计时
		if (!heldPlate->tryAdd(food_)) {
			return false;
		}

		elapsedSeconds_ = 0.0;
		return true;
	}

	bool Stove::tryClearBurnt() {
		if (food_ == nullptr || food_->heatState() != HeatState::Burnt) {
			return false;
		}

		//清除锅里的烧焦物，下一份食材可以重新从0秒开始加热
		food_.reset();
		elapsedSeconds_ = 0.0;
		return true;
	}

	double Stove::progress() const {
		if (food_ == nullptr) {
			return 0.0;
		}

		//加热进度按前5秒计算。
		if (food_->heatState() == HeatState::Unheated) {
			return elapsedSeconds_ / CookSeconds;
		}

		//熟食进度从变熟时算起，烧焦时计时停在12秒，进度为1。
		return (elapsedSeconds_ - CookSeconds) / (BurnSeconds - CookSeconds);
	}

	void Stove::update(double deltaSeconds) {
		//空锅或食材已烧焦时停止计时
		if (food_ == nullptr || food_->heatState() == HeatState::Burnt) {
			return;
		}
		if (deltaSeconds <= 0.0 || !isfinite(deltaSeconds)) {
			return;
		}

		elapsedSeconds_ += deltaSeconds;

		//两个时间点分别检查，一次更新跨过12秒时会在这次更新里烧焦
		if (elapsedSeconds_ >= CookSeconds && food_->heatState() == HeatState::Unheated) {
			food_->tryCook();
		}
		if (elapsedSeconds_ >= BurnSeconds) {
			food_->tryBurn();
			elapsedSeconds_ = BurnSeconds;
		}
	}
}
