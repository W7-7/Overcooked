#ifndef OVERCOOKED_KITCHEN_INGREDIENT_SOURCE_H
#define OVERCOOKED_KITCHEN_INGREDIENT_SOURCE_H

#include "Food.h"
#include "Plate.h"

#include <memory>

namespace kitchen {
	using namespace std;

	//取料台
	class IngredientSource {
	private:
		FoodType type_;//这个取料点供应的食材种类

	public:
		IngredientSource(FoodType type) {
			type_ = type;
		}

		//空手才能取料。成功后，手里会多一份这种食材
		bool tryTake(unique_ptr<Food>& heldFood, const unique_ptr<Plate>& heldPlate) const;
	};
}

#endif
