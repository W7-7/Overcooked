#pragma once
#include "PlateRack.h"
#include "ManualStation.h"
#include <iterator>

namespace kitchen {
    class WashingStation : public ManualStation {
        DirtyStack plates_;  //水池里还没洗完的盘子，最后一只先洗

        static constexpr double secondsPerPlate() {
            return 3.0;
        }

    public:
        int waiting() const {
            return static_cast<int>(plates_.size());
        }

        bool washing() const {
            return isWorking();
        }

        //只显示当前这只盘子的进度
        double progress() const override {
            return showProgress() ? elapsedSeconds_ / secondsPerPlate() : -1.0;
        }

        //新放进来的脏盘插在前面，免得把洗到一半的盘子换掉
        void load(DirtyStack& hand) {
            plates_.insert(plates_.begin(), std::make_move_iterator(hand.begin()),
                           std::make_move_iterator(hand.end()));
            hand.clear();
        }

        bool start() {
            return start(1, true);
        }

        bool start(int playerId, bool handsEmpty) {
            return !plates_.empty() && beginWork(playerId, handsEmpty);
        }

        void update(double dt, PlateRack& rack) {
            if (!advanceTime(dt)) {
                return;
            }

            while (!plates_.empty() && elapsedSeconds_ >= secondsPerPlate()) {
                auto& plate = plates_.back();
                plate->dirty_ = false;
                //放回盘架失败时，原来的盘子仍留在水池里
                if (!rack.putBack(plate)) {
                    plate->dirty_ = true;
                    pause(operatorId());
                    return;
                }
                plates_.pop_back();

                //洗完一只只扣掉这一只用的时间，多出来的时间接着算到下一只
                elapsedSeconds_ -= secondsPerPlate();
            }

            //所有盘子都洗完后再清除人物编号和计时
            if (plates_.empty()) {
                finishWork();
            }
        }
    };
}
