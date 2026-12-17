#pragma once
#include "PlateRack.h"

namespace kitchen {
class WashingStation {
    DirtyStack plates_;
    double elapsed_ = 0;
    bool running_ = false;
    static constexpr double secondsPerPlate() { return 3.0; }
public:
    int waiting() const { return int(plates_.size()); }
    bool washing() const { return running_; }
    double progress() const {
        return running_ || elapsed_ > 0 ? elapsed_ / secondsPerPlate() : -1;
    }
    void pause() { running_ = false; }
    void load(DirtyStack& hand) { stackAll(plates_, hand); }
    bool start() {
        running_ = !plates_.empty();
        return running_;
    }
    void update(double dt, PlateRack& rack) {
        if (!running_) return;
        elapsed_ += dt;
        while (!plates_.empty() && elapsed_ >= secondsPerPlate()) {
            auto& plate = plates_.back();
            plate->dirty_ = false;
            if (!rack.putBack(plate)) {
                plate->dirty_ = true;
                pause();
                return;
            }
            plates_.pop_back();
            elapsed_ -= secondsPerPlate();
        }
        if (plates_.empty()) {
            running_ = false;
            elapsed_ = 0;
        }
    }
};
}
