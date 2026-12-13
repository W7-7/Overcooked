#include "Plate.h"

#include <utility>

namespace kitchen {
	constexpr int Plate::MaxFoodCount;

	bool Plate::tryAdd(unique_ptr<Food>& food) {
		//没有食材或者盘里已满，就不能装盘
		if (food==nullptr || size() >= MaxFoodCount) {
			return false;
		}

		const HeatState heat = food->heatState();

		if (heat == HeatState::Unheated) {
			//未加热的食材必须切过才能装盘
			if (!food->isCut()) {
				return false;
			}
		}
		else if (heat != HeatState::Cooked) {
			//烧焦的食材不能装盘
			return false;
		}

		//把原处的食材移进餐盘
		foods_.push_back(move(food));
		return true;
	}

	void Plate::clear() {
		foods_.clear();
	}
}
