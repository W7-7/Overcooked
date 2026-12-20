#pragma once
#include "PlateDelivery.h"
#include "PlateRack.h"
#include <cmath>

namespace kitchen {
//餐盒只保存菜品信息，原来的盘子洗碗和打包时共用同一套库存
struct TakeawayBox {
    restaurant::Dish dish;
    std::vector<restaurant::Ingredient> contents;
};
using Box = std::unique_ptr<TakeawayBox>;

class PackingStation {
    std::unique_ptr<Plate> plate_;
    Box ready_;
    int operatorId_ = 0;
    double elapsed_ = 0;
public:
    const Plate* plate() const { return plate_.get(); }
    const TakeawayBox* ready() const { return ready_.get(); }
    int operatorId() const { return operatorId_; }
    double progress() const { return operatorId_ || elapsed_ > 0 ? elapsed_/3.0 : -1; }

    //只有装好盘的成品菜才能放上打包台，失败时仍留在手里
    bool place(std::unique_ptr<Plate>& hand) {
        restaurant::Dish dish;
        if (!hand || plate_ || ready_ || hand->dirty() ||
            !restaurant::tryIdentifyKitchenDish(*hand,dish)) return false;
        plate_ = std::move(hand);
        return true;
    }
    bool start(int id, bool empty) {
        if (!empty || id <= 0 || operatorId_ || !plate_) return false;
        operatorId_ = id;
        return true;
    }
    //打包的人离开时保留进度，另一人可以接着打包
    void pause(int id) { if (id == operatorId_) operatorId_ = 0; }
    bool update(double dt, PlateRack& rack) {
        if (!operatorId_ || !plate_ || dt<=0 || !std::isfinite(dt)) return false;
        elapsed_ += dt;
        if (elapsed_ < 3.0) return false;
        auto box = std::make_unique<TakeawayBox>();
        box->contents = restaurant::readPlateIngredients(*plate_);
        if (!restaurant::tryIdentifyDish(box->contents,box->dish)) return false;
        //先把菜装进盒子，再将空盘直接放回盘架
        plate_->clear();
        rack.putBack(plate_);
        ready_ = std::move(box);
        operatorId_ = 0;
        elapsed_ = 0;
        return true;
    }
    bool take(Box& hand) {
        if (!ready_ || hand) return false;
        hand = std::move(ready_);
        return true;
    }
};
}
