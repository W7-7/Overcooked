#include "PlateRack.h"

#include <utility>

namespace kitchen {
	bool PlateRack::tryTake(unique_ptr<Food>& heldFood, unique_ptr<Plate>& heldPlate) const {
		//手里已有餐盘时，保留原盘。
		if (heldPlate != nullptr) {
			return false;
		}

		//盘架提供无限空盘。餐盘负责判断食材能否装入。
		unique_ptr<Plate> plate(new Plate());
		if (heldFood != nullptr && !plate->tryAdd(heldFood)) {
			return false;
		}

		//空手取盘或装盘成功后，再把新盘交给玩家。
		heldPlate = move(plate);
		return true;
	}
}
