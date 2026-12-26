#pragma once
#include "Plate.h"
#include <utility>

namespace kitchen {
    class DirtyPlateRack {
        DirtyStack plates_;  //顾客已经归还、还没被取走的脏盘
    public:
        int returned() const {
            return static_cast<int>(plates_.size());
        }

        void receive(std::unique_ptr<Plate> plate) {
            plates_.push_back(std::move(plate));
        }

        //一次取走台上全部脏盘，手里原来有脏盘时就叠在一起
        bool collect(DirtyStack& hand) {
            if (plates_.empty()) {
                return false;
            }
            stackAll(hand, plates_);
            return true;
        }
    };
}
