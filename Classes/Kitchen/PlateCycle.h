#pragma once
#include "PlateReturnManager.h"
#include "WashingStation.h"

namespace kitchen {
    //同一局里两个人共用这一套盘子，重开时按关卡重新分配
    struct PlateCycle {
        PlateRack clean;
        DirtyPlateRack returns;
        PlateReturnManager dining;
        WashingStation sink;

        explicit PlateCycle(int count) : clean(count) {}

        //场景每帧只调用一次，避免两个人把还盘和洗碗时间算两遍
        void update(double dt) {
            dining.update(dt, returns);
            sink.update(dt, clean);
        }
    };
}
