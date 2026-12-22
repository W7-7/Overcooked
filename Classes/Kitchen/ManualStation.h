#pragma once

#include <cmath>

namespace kitchen {
    //切菜、洗碗和打包都需要人物留在工位旁边
    class ManualStation {
    private:
        int operatorId_ = 0;  //0表示当前没人操作

    protected:
        double elapsedSeconds_ = 0.0;

        //各工位先检查台上的物品，接手时沿用上次的进度
        bool beginWork(int playerId, bool handsEmpty) {
            if (playerId <= 0 || !handsEmpty || isWorking()) {
                return false;
            }

            operatorId_ = playerId;
            return true;
        }

        //暂停期间不累计时间
        bool advanceTime(double dt) {
            if (!isWorking() || dt <= 0.0 || !std::isfinite(dt)) {
                return false;
            }

            elapsedSeconds_ += dt;
            return true;
        }

        void finishWork() {
            operatorId_ = 0;
            elapsedSeconds_ = 0.0;
        }

    public:
        virtual ~ManualStation() = default;

        int operatorId() const {
            return operatorId_;
        }

        bool isWorking() const {
            return operatorId_ != 0;
        }

        //人物离开时暂停，已经加工的时间留在工位上
        bool pause(int playerId = 1) {
            if (!isWorking() || operatorId_ != playerId) {
                return false;
            }

            operatorId_ = 0;
            return true;
        }

        //暂停后保留进度条，加工完成后隐藏
        bool showProgress() const {
            return isWorking() || elapsedSeconds_ > 0.0;
        }

        virtual double progress() const = 0;
    };
}
