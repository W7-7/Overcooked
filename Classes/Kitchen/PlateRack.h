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
		//只有空手才能拿盘，每次成功都拿到一只新的空盘
		bool tryTake(const unique_ptr<Food>& heldFood, unique_ptr<Plate>& heldPlate) const;
	};
}

#endif
