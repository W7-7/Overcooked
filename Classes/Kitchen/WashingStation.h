#pragma once
#include "PlateRack.h"
#include <cmath>
#include <iterator>

namespace kitchen {
class WashingStation {
    DirtyStack plates_;//水池里还没洗完的盘子，最后一只先洗
    double elapsed_ = 0;//当前这只盘子已经洗了多少秒
    int operatorId_ = 0;//正在洗碗的人物编号，0表示没人洗碗
    static constexpr double secondsPerPlate() { return 3.0; }
public:
    int waiting() const { return int(plates_.size()); }
    //场景根据这个编号判断洗碗的人有没有离开
    int operatorId() const { return operatorId_; }
    bool washing() const { return operatorId_ != 0; }
    //返回当前这只盘子的清洗进度，还没开始或全部洗完时返回负数，隐藏进度条
    double progress() const {
        return washing() || elapsed_ > 0 ? elapsed_ / secondsPerPlate() : -1;
    }
    //洗碗的人离开洗碗台时自动暂停，保留洗碗进度
    bool pause(int playerId = 1) {
        if (!washing() || playerId != operatorId_) return false;
        operatorId_ = 0;
        return true;
    }
    //新放进来的脏盘插在前面，免得把洗到一半的盘子换掉
    void load(DirtyStack& hand) {
        plates_.insert(plates_.begin(), std::make_move_iterator(hand.begin()),
                       std::make_move_iterator(hand.end()));
        hand.clear();
    }
    //单人模式由场景先判断人物是否空手
    bool start() { return start(1, true); }
    //空手才能开始洗碗，水池里没有脏盘或已经有人在洗时直接返回
    bool start(int playerId, bool handsEmpty) {
        if (playerId <= 0 || !handsEmpty || washing() || plates_.empty()) return false;
        operatorId_ = playerId;
        return true;
    }
    void update(double dt, PlateRack& rack) {
        if (!washing() || dt <= 0 || !std::isfinite(dt)) return;
        elapsed_ += dt;
        while (!plates_.empty() && elapsed_ >= secondsPerPlate()) {
            auto& plate = plates_.back();
            plate->dirty_ = false;
            //放回盘架失败时，原来的盘子仍留在水池里
            if (!rack.putBack(plate)) {
                plate->dirty_ = true;
                operatorId_ = 0;
                return;
            }
            plates_.pop_back();
            //洗完一只只扣掉这一只用的时间，多出来的时间接着算到下一只
            elapsed_ -= secondsPerPlate();
        }
        //所有盘子都洗完后再清除人物编号和计时
        if (plates_.empty()) {
            operatorId_ = 0;
            elapsed_ = 0;
        }
    }
};
}
