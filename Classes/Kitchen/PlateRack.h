#ifndef OVERCOOKED_KITCHEN_PLATE_RACK_H
#define OVERCOOKED_KITCHEN_PLATE_RACK_H

#include "Food.h"
#include "Plate.h"

#include <memory>

namespace kitchen {
	using namespace std;

	//盘架
	class PlateRack {
	public:
		//空手取一只新空盘，手持可装盘的食材时直接把它装进新盘。
		//手里已有餐盘或食材不能装盘时，手持物保持原状。
		bool tryTake(unique_ptr<Food>& heldFood, unique_ptr<Plate>& heldPlate) const;
	};
}

#endif
