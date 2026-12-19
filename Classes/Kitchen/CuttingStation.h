#ifndef OVERCOOKED_KITCHEN_CUTTING_STATION_H
#define OVERCOOKED_KITCHEN_CUTTING_STATION_H

#include "Food.h"
#include "Plate.h"

#include <memory>

namespace kitchen {
	using namespace std;

	class CuttingStation {
	private:
		unique_ptr<Food> food_;//台面上的食材
		double elapsedSeconds_ = 0.0;//已经切了多少秒
		int operatorId_ = 0;//当前切菜的人物编号，0表示没人切菜

	public:
		//放入或取出成功时，同一份食材会转移到新位置
		bool tryPlace(unique_ptr<Food>& food);
		bool tryTake(unique_ptr<Food>& hand);

		//直接把切好的食材装入手持餐盘，失败时食材留在台上。
		bool tryPlate(const unique_ptr<Plate>& heldPlate);

		//是否空手由调用方提供，台面再检查食材能否开始切配
		bool tryStartCutting(int playerId, bool handsEmpty);
		//单人模式只有一个人物，沿用原来的调用方式，编号默认为1
		bool tryStartCutting(bool handsEmpty) { return tryStartCutting(1, handsEmpty); }

		//场景根据这个编号检查正在切菜的人有没有离开切配台
		int operatorId() const { return operatorId_; }

		//切菜的人离开切配台时自动暂停，保留切菜进度
		bool pauseCutting(int playerId = 1) {
			if (!isCutting() || playerId != operatorId_) return false;
			operatorId_ = 0;
			return true;
		}

		bool isPaused() const {
			return food_ && !isCutting() && !food_->isCut() && elapsedSeconds_ > 0.0;
		}

		//游戏场景每帧传入经过的秒数，暂停时停止调用
		void update(double deltaSeconds);

		//用于查看切配台上是否有食材，以及是哪一份食材
		const Food* food() const {
			return food_.get();
		}

		bool isCutting() const {
			return operatorId_ != 0;
		}

		double progress() const;//从0到1的切配进度
	};
}

#endif
