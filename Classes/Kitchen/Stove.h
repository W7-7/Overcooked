#ifndef OVERCOOKED_KITCHEN_STOVE_H
#define OVERCOOKED_KITCHEN_STOVE_H

#include "Food.h"
#include "Plate.h"

#include <memory>

namespace kitchen {
	using namespace std;

	//灶台
	class Stove {
	private:
		unique_ptr<Food> food_;//锅里正在加工的一份食材
		double elapsedSeconds_ = 0.0;//从放进锅开始累计的时间

	public:
		//空锅只接收生肉和已切的未加热番茄，放入后自动开始加热
		bool tryPlace(unique_ptr<Food>& heldFood);

		//用手里的盘子盛走熟食，装盘失败时食材留在锅里
		bool tryPlate(const unique_ptr<Plate>& heldPlate);

		//只清理烧焦物，清理成功后锅恢复为空
		bool tryClearBurnt();

		//场景传入经过的秒数，暂停时停止调用
		void update(double deltaSeconds);

		//查看锅里的食材
		const Food* food() const {
			return food_.get();
		}

		//当前阶段的进度，范围是0到1。变熟时重新从0开始，显示烧焦前的进度。
		//空锅为0，烧焦为1。界面可用 food() 和食材的 heatState() 决定是否显示进度条。
		double progress() const;

		double elapsedSeconds() const {
			return elapsedSeconds_;
		}
	};
}

#endif
