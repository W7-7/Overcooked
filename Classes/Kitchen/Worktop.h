#ifndef OVERCOOKED_KITCHEN_WORKTOP_H
#define OVERCOOKED_KITCHEN_WORKTOP_H

#include "Food.h"
#include "Plate.h"

#include <memory>

namespace kitchen {
	using namespace std;

	class Worktop {
	private:
		DirtyStack stack_;
        unique_ptr<Food> food_;//台面上的散装食材
		unique_ptr<Plate> plate_;//台面上的餐盘

	public:
		//人物按一次 E 调用一次。成功才转移物品，失败时保持原状
		bool tryInteract(unique_ptr<Food>& heldFood, unique_ptr<Plate>& heldPlate);

		int stacked() const { return int(stack_.size()); }
        bool transferStack(DirtyStack& hand) {
            if (food_ || plate_ || (hand.empty() && stack_.empty())) return false;
            if (hand.empty()) stackAll(hand, stack_);
            else stackAll(stack_, hand);
            return true;
        }
        const Food* food() const {
			return food_.get();
		}

		const Plate* plate() const {
			return plate_.get();
		}
	};
}

#endif
