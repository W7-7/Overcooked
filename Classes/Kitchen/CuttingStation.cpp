#include "CuttingStation.h"

#include <cmath>
#include <utility>

namespace kitchen {
	const double CuttingSeconds = 2.0;//切完一份食材需要的秒数

	//把人物手里的一份食材放到切配台上
	bool CuttingStation::tryPlace(unique_ptr<Food>& food) {
		//切好的蔬菜也能放回空台，是否可以切由 tryStartCutting 判断。
		if (food_ != nullptr || food == nullptr || food->heatState() != HeatState::Unheated) {
			return false;
		}
		if (food->type() != FoodType::Tomato && food->type() != FoodType::Lettuce) {
			return false;
		}

		food_ = move(food);

		elapsedSeconds_ = food_->isCut() ? CuttingSeconds : 0.0;
		operatorId_ = 0;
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

	bool CuttingStation::tryPlate(const unique_ptr<Plate>& heldPlate) {
		if (heldPlate == nullptr || food_ == nullptr || !food_->isCut()) {
			return false;
		}

		//由餐盘检查容量和焦食限制，成功时接走台上的食材。
		return heldPlate->tryAdd(food_);
	}

	bool CuttingStation::tryStartCutting(int playerId, bool handsEmpty) {
		//人物要空手，台上要有能切的食材。已经有人在切时，另一个人不能接手
		if (playerId <= 0 || !handsEmpty || food_ == nullptr || isCutting() || !food_->canCut()) {
			return false;
		}

		//这里只记下谁在切菜，换人接着切时不用从头计时
		operatorId_ = playerId;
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
			//切好后清除人物编号，食材留在台上，两个人都可以取走
			food_->tryCut();
			//把记录的时间固定在 2 秒，让完成后的进度保持为 1
			elapsedSeconds_ = CuttingSeconds;
			operatorId_ = 0;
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
