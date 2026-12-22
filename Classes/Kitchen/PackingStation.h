#pragma once
#include "PlateDelivery.h"
#include <utility>
#include "PlateRack.h"
#include "ManualStation.h"

namespace kitchen {
    //餐盒只保存菜品信息，原来的盘子洗碗和打包时共用同一套库存
    struct TakeawayBox {
        restaurant::Dish dish;
        std::vector<restaurant::Ingredient> contents;
    };

    using Box = std::unique_ptr<TakeawayBox>;

    class PackingStation : public ManualStation {
        std::unique_ptr<Plate> plate_;
        Box ready_;

        static constexpr double packingSeconds() {
            return 3.0;
        }

    public:
        const Plate* plate() const {
            return plate_.get();
        }

        const TakeawayBox* ready() const {
            return ready_.get();
        }

        double progress() const override {
            return showProgress() ? elapsedSeconds_ / packingSeconds() : -1.0;
        }

        //只有装好盘的成品菜才能放上打包台，失败时仍留在手里
        bool place(std::unique_ptr<Plate>& hand) {
            restaurant::Dish dish;
            if (!hand || plate_ || ready_ || hand->dirty() ||
                !restaurant::tryIdentifyKitchenDish(*hand, dish)) {
                return false;
            }
            plate_ = std::move(hand);
            return true;
        }

        bool start(int playerId, bool handsEmpty) {
            return plate_ && beginWork(playerId, handsEmpty);
        }

        bool update(double dt, PlateRack& rack) {
            if (!plate_ || !advanceTime(dt) || elapsedSeconds_ < packingSeconds()) {
                return false;
            }

            auto box = std::make_unique<TakeawayBox>();
            box->contents = restaurant::readPlateIngredients(*plate_);
            if (!restaurant::tryIdentifyDish(box->contents, box->dish)) {
                return false;
            }

            //先把菜装进盒子，再将空盘直接放回盘架
            plate_->clear();
            rack.putBack(plate_);
            ready_ = std::move(box);
            finishWork();
            return true;
        }

        bool take(Box& hand) {
            if (!ready_ || hand) {
                return false;
            }
            hand = std::move(ready_);
            return true;
        }
    };
}
