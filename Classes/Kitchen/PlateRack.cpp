#include "PlateRack.h"

namespace kitchen {
	bool PlateRack::tryTake(const unique_ptr<Food>& heldFood, unique_ptr<Plate>& heldPlate) const {
		//手里有食材或餐盘时直接返回，原物品留在手里
		if (heldFood != nullptr || heldPlate != nullptr) {
			return false;
		}

		//盘架提供无限空盘，每次取盘时创建一只
		heldPlate.reset(new Plate());
		return true;
	}
}
