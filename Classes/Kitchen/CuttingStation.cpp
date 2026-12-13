#include "CuttingStation.h"

#include <cmath>
#include <utility>

namespace kitchen {
	const double CuttingSeconds = 2.0;//切完一份食材需要的秒数

	//把人物手里的一份食材放到切配台上
	bool CuttingStation::tryPlace(unique_ptr<Food>& food) {
		//台上已占用、手里没有食材，或者手里的食材不能切
		if (food_ != nullptr || food == nullptr || !food->canCut()) {
			return false;
		}

		//food 是手里的食材，food_ 是台上的食材。转移后手里的位置变空
		food_ = move(food);

		//刚放上台时进度为零，等人物空手再按一次 E 才开始切配
		elapsedSeconds_ = 0.0;
		cutting_ = false;
		return true;
	}

	//切好以后，把同一份食材交回人物手中
	bool CuttingStation::tryTake(unique_ptr<Food>& hand) {
		//人物手里已有食材、台面为空，或者食材还没切好
		if (hand != nullptr || food_ == nullptr || !food_->isCut()) {
			return false;
		}

		//手里接到食材后，台上的 food_ 就变空了
		hand = move(food_);
		return true;
	}

	bool CuttingStation::tryStartCutting(bool handsEmpty) {
		//要空手、台上有可切的食材，而且还没开始切配
		if (!handsEmpty || food_ == nullptr || isCutting() || !food_->canCut()) {
			return false;
		}

		//开启计时，等 update 累计到 2 秒再把食材标为已切
		cutting_ = true;
		return true;
	}

	void CuttingStation::update(double deltaSeconds) {
		//deltaSeconds 是场景传来的这一帧经过时间，只有切配中才累计
		//isfinite 检查时间是不是有限的数字
		if (!isCutting() || deltaSeconds <= 0.0 || !isfinite(deltaSeconds)) {
			return;
		}

		elapsedSeconds_ += deltaSeconds;
		//一次更新可能越过 2 秒，所以到达或超过 2 秒都算完成
		if (elapsedSeconds_ >= CuttingSeconds) {
			food_->tryCut();
			//把记录的时间固定在 2 秒，让完成后的进度保持为 1
			elapsedSeconds_ = CuttingSeconds;
			cutting_ = false;
		}
	}

	//给界面读进度。切了 1 秒就返回 0.5，也就是一半
	double CuttingStation::progress() const {
		if (food_ == nullptr) {
			return 0.0;
		}

		return elapsedSeconds_ / CuttingSeconds;
	}
}
