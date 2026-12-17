#pragma once
#include "Plate.h"

namespace kitchen {
class DirtyPlateRack {
    DirtyStack plates_;
public:
    int returned() const { return int(plates_.size()); }
    void receive(std::unique_ptr<Plate> plate) {
        plates_.push_back(std::move(plate));
    }
    bool collect(DirtyStack& hand) {
        if (plates_.empty()) return false;
        stackAll(hand, plates_);
        return true;
    }
};
}
