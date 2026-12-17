#pragma once
#include "PlateReturnManager.h"
#include "WashingStation.h"

namespace kitchen {
// A round owns one inventory across all stations.
struct PlateCycle {
    PlateRack clean;
    DirtyPlateRack returns;
    PlateReturnManager dining;
    WashingStation sink;
    explicit PlateCycle(int count) : clean(count) {}
    void update(double dt) {
        dining.update(dt, returns);
        sink.update(dt, clean);
    }
};
}
