#pragma once
#include "PackingStation.h"
#include "cocos2d.h"

namespace kitchen {
    //手持餐盒和台上的餐盒共用同一套图案，盒盖上标出菜品
    class BoxView : public cocos2d::Node {
        cocos2d::Sprite* icon_ = nullptr;
        int shown_ = -1;

    public:
        CREATE_FUNC(BoxView);

        bool init() override {
            using namespace cocos2d;
            if (!Node::init()) {
                return false;
            }

            auto base = DrawNode::create();
            addChild(base);

            auto rect = [base](float x, float y, float width, float height, Color4B color) {
                base->drawSolidRect(Vec2(x, y), Vec2(x + width, y + height), Color4F(color));
            };

            const Color4B ink(51, 32, 45, 255);
            rect(-17, -13, 34, 24, ink);
            rect(-14, -10, 28, 8, {191, 97, 40, 255});
            rect(-19, -6, 38, 21, ink);
            rect(-16, -3, 32, 15, {255, 191, 97, 255});
            rect(-4, -9, 8, 21, {255, 232, 177, 255});

            icon_ = Sprite::create();
            addChild(icon_, 1);
            icon_->setPositionY(4);
            setVisible(false);
            return true;
        }

        void refresh(const TakeawayBox* box) {
            using restaurant::Dish;
            setVisible(box != nullptr);
            if (!box || shown_ == static_cast<int>(box->dish)) {
                return;
            }
            shown_ = static_cast<int>(box->dish);
            icon_->setTexture(
                box->dish == Dish::Salad          ? "KitchenArt/Dishes/dish_vegetable_salad.png"
                : box->dish == Dish::PanFriedMeat ? "KitchenArt/Food/beef_cooked.png"
                                                  : "KitchenArt/Dishes/dish_tomato_meat.png");
            icon_->setScale(22.f / icon_->getContentSize().width);
        }
    };
}
