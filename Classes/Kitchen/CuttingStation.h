#ifndef OVERCOOKED_KITCHEN_CUTTING_STATION_H
#define OVERCOOKED_KITCHEN_CUTTING_STATION_H

#include "Food.h"
#include "ManualStation.h"
#include "Plate.h"

#include <memory>

namespace kitchen {

    class CuttingStation : public ManualStation {
    private:
        std::unique_ptr<Food> food_;  //台面上的食材

        double workSeconds() const override {
            return 2.0;
        }

    public:
        //放入或取出成功时，同一份食材会转移到新位置
        bool tryPlace(std::unique_ptr<Food>& food);
        bool tryTake(std::unique_ptr<Food>& hand);

        //直接把切好的食材装入手持餐盘，失败时食材留在台上。
        bool tryPlate(const std::unique_ptr<Plate>& heldPlate);

        //是否空手由调用方提供，台面再检查食材能否开始切配
        bool tryStartCutting(int playerId, bool handsEmpty);

        //单人模式只有一个人物，沿用原来的调用方式，编号默认为1
        bool tryStartCutting(bool handsEmpty) {
            return tryStartCutting(1, handsEmpty);
        }

        bool pauseCutting(int playerId = 1) {
            return pause(playerId);
        }

        bool isPaused() const {
            return food_ && !isCutting() && !food_->isCut() && showProgress();
        }

        //游戏场景每帧传入经过的秒数，暂停时停止调用
        void update(double deltaSeconds);

        //用于查看切配台上是否有食材，以及是哪一份食材
        const Food* food() const {
            return food_.get();
        }

        bool isCutting() const {
            return isWorking();
        }

        double progress() const override;  //从0到1的切配进度
    };
}

#endif
