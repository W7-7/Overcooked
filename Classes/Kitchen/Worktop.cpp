#include "Worktop.h"

#include <utility>

namespace kitchen {
	bool Worktop::tryInteract(unique_ptr<Food>& heldFood, unique_ptr<Plate>& heldPlate) {
		//人物同一时间只能拿一件物品
		if (heldFood != nullptr && heldPlate != nullptr) {
			return false;
		}

		if (heldFood != nullptr) {
			//台上已有餐盘时，把手里的食材交给餐盘检查和接收
			if (plate_ != nullptr) {
				return plate_->tryAdd(heldFood);
			}

			//散装食材只能放到空台上
			if (food_ != nullptr) {
				return false;
			}

			food_ = move(heldFood);
			return true;
		}

		if (heldPlate != nullptr) {
			//手里拿着盘时，必须找一个空台放下
			if (food_ != nullptr || plate_ != nullptr) {
				return false;
			}

			plate_ = move(heldPlate);
			return true;
		}

		//空手时，拿走台上的散装食材或整盘食物
		if (food_ != nullptr) {
			heldFood = move(food_);
			return true;
		}

		if (plate_ != nullptr) {
			heldPlate = move(plate_);
			return true;
		}

		return false;
	}
}
