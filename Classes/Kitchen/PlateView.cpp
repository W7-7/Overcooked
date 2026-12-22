#include "PlateView.h"
#include "PlateDelivery.h"

namespace kitchen {
    using cocos2d::Sprite;
    using cocos2d::Vec2;

    const char* foodImagePath(const Food& food) {
        switch (food.type()) {
            case FoodType::Lettuce:
                return food.isCut() ? "KitchenArt/Food/lettuce_chopped.png"
                                    : "KitchenArt/Food/lettuce_raw.png";
            case FoodType::Tomato:
                if (food.heatState() == HeatState::Burnt) {
                    return "KitchenArt/Food/tomato_burnt.png";
                }
                if (food.heatState() == HeatState::Cooked) {
                    return "KitchenArt/Food/tomato_cooked.png";
                }
                return food.isCut() ? "KitchenArt/Food/tomato_chopped.png"
                                    : "KitchenArt/Food/tomato_raw.png";
            case FoodType::Meat:
                if (food.heatState() == HeatState::Burnt) {
                    return "KitchenArt/Food/beef_burnt.png";
                }
                if (food.heatState() == HeatState::Cooked) {
                    return "KitchenArt/Food/beef_cooked.png";
                }
                return food.isCut() ? "KitchenArt/Food/beef_chopped.png"
                                    : "KitchenArt/Food/beef_raw.png";
        }
        return "";
    }

    bool PlateView::init() {
        if (!Node::init()) {
            return false;
        }
        base_ = Sprite::create("KitchenArt/Items/plate.png");
        if (!base_) {
            return false;
        }
        base_->setScale(2.5f);
        addChild(base_);
        for (int i = 0; i < Plate::kMaxFoodCount; ++i) {
            layers_[i] = Sprite::create();
            if (!layers_[i]) {
                return false;
            }
            addChild(layers_[i], i + 1);
        }
        setVisible(false);
        return true;
    }

    void PlateView::stack(int count, bool dirty) {
        using namespace cocos2d;
        stacked_ = true;
        setVisible(count > 0);
        base_->setVisible(false);
        for (auto layer : layers_) {
            layer->setVisible(false);
        }
        //每多一只盘子就向上错开5个像素，盘子变少时隐藏多余的贴图，留着下次用
        while (static_cast<int>(pile_.size()) < count) {
            auto plate = Sprite::create("KitchenArt/Items/plate.png");
            plate->setScale(2.5f);
            plate->setPositionY(5.f * pile_.size());
            addChild(plate, static_cast<int>(pile_.size()) + 1);
            pile_.push_back(plate);
        }
        for (int i = 0; i < static_cast<int>(pile_.size()); ++i) {
            pile_[i]->setVisible(i < count);
            pile_[i]->setColor(!dirty           ? Color3B::WHITE
                               : i == count - 1 ? Color3B(252, 213, 162)
                                                : Color3B(199, 157, 121));
        }
        //污渍只画一次，盘子数量变化时把它移到最上面那一只
        if (!stains_) {
            stains_ = DrawNode::create();
            addChild(stains_, 20);
            auto patch = [this](int x, int y, int w, int h, Color4B c) {
                stains_->drawSolidRect(Vec2(x, y), Vec2(x + w, y + h), Color4F(c));
            };
            patch(-9, -2, 10, 5, {136, 59, 29, 255});
            patch(-6, 2, 5, 2, {183, 76, 32, 255});
            patch(-4, -4, 8, 3, {183, 76, 32, 255});
            patch(4, 1, 5, 3, {74, 111, 40, 255});
            patch(6, 3, 3, 2, {114, 155, 55, 255});
            patch(7, -4, 3, 2, {137, 64, 32, 255});
        }
        stains_->setVisible(dirty && count > 0);
        stains_->setPositionY(5.f * (count - 1));
    }

    void PlateView::refresh(const Plate* plate) {
        //从一叠脏盘换回单个餐盘时，先把叠放的盘子和污渍一起隐藏
        if (stacked_) {
            stacked_ = false;
            for (auto sprite : pile_) {
                sprite->setVisible(false);
            }
            stains_->setVisible(false);
            base_->setVisible(true);
            setVisible(false);
        }
        if (!plate) {
            setVisible(false);
            return;
        }

        //只缓存贴图路径，不持有餐盘或食材。台面每帧刷新时避免重复识别菜谱。
        std::array<const char*, Plate::kMaxFoodCount> paths{};
        for (int i = 0; i < plate->size(); ++i) {
            paths[i] = foodImagePath(plate->foodAt(i));
        }
        base_->setColor(plate->dirty() ? cocos2d::Color3B(180, 118, 66) : cocos2d::Color3B::WHITE);
        if (isVisible() && paths == previous_) {
            return;
        }
        previous_ = paths;
        setVisible(true);

        const char* image = "KitchenArt/Items/plate.png";
        int count = plate->size();
        restaurant::Dish dish{};
        if (restaurant::tryIdentifyKitchenDish(*plate, dish)) {
            if (dish == restaurant::Dish::Salad) {
                image = "KitchenArt/Dishes/dish_vegetable_salad.png";
                count = 0;
            } else if (dish == restaurant::Dish::TomatoMeatPlatter) {
                image = "KitchenArt/Dishes/dish_tomato_meat.png";
                count = 0;
            }
            //单份煎肉沿用空盘叠熟肉。
        }
        base_->setTexture(image);

        //按 40 × 40 的餐盘排布，上排先画，下排压在前面。
        static_assert(Plate::kMaxFoodCount == 4, "Update plate layout when capacity changes");
        static const float kScales[] = {0, 2.1f, 1.65f, 1.45f, 1.25f};
        static const Vec2 kOffsets[5][4] = {{},
                                            {{0, 4}},
                                            {{-5, 6}, {5, -2}},
                                            {{0, 8}, {-7, -2}, {7, -2}},
                                            {{-6, 6}, {6, 6}, {-6, -4}, {6, -4}}};
        for (int i = 0; i < Plate::kMaxFoodCount; ++i) {
            auto layer = layers_[i];
            layer->setVisible(i < count);
            if (i >= count) {
                continue;
            }
            layer->setTexture(paths[i]);
            layer->setPosition(kOffsets[count][i]);
            layer->setScale(kScales[count]);
        }
    }
}
