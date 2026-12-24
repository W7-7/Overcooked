#include "OrderPanel.h"
#include "GameTexture.h"

USING_NS_CC;

void OrderPanel::draw(Node& parent, const restaurant::OrderQueue& orders,
                      float visibleHeight, bool mixed) {
    const Color4F green(0.30f, 0.82f, 0.55f, 1.0f);

    float cardTop = visibleHeight - (mixed ? 136.0f : 112.0f);
    for (const auto& order : orders.orders()) {
        if (!order.isActive()) {
            continue;
        }

        const char* path = nullptr;
        const char* recipe = nullptr;
        switch (order.dish()) {
            case restaurant::Dish::Salad:
                path = "KitchenArt/UI/order_vegetable_salad.png";
                recipe = "Salad\nChop lettuce\nChop tomato";
                break;
            case restaurant::Dish::PanFriedMeat:
                path = "KitchenArt/UI/order_pan_fried_meat.png";
                recipe = "Pan-fried meat\nCook meat";
                break;
            case restaurant::Dish::TomatoMeatPlatter:
                path = "KitchenArt/UI/order_tomato_meat.png";
                recipe = "Tomato & meat\nChop + cook tomato\nCook meat";
                break;
        }

        if (!path) {
            continue;
        }
        //缺图时沿用原卡片的位置和倒计时，交单和超时仍由订单队列处理
        auto texture = gameart::load(path, 400, 300);
        auto card = texture ? Sprite::createWithTexture(texture) : nullptr;
        if (card) {
            texture->setAliasTexParameters();
        } else {
            card = Sprite::create();
            card->setContentSize(Size(400, 300));

            auto panel = DrawNode::create();
            panel->drawSolidRect({0, 0}, {400, 300}, Color4F(.12f, .16f, .22f, 1));
            panel->drawSolidRect({26, 35}, {374, 54}, Color4F(.4f, .42f, .46f, 1));
            card->addChild(panel);

            std::string lines = mixed ? "" : "DINE IN\n";
            auto label = Label::createWithSystemFont(lines + recipe, "Arial", 30);
            if (label) {
                label->setPosition(200, 178);
                card->addChild(label, 2);
            }
        }

        card->setAnchorPoint(Vec2(0.0f, 1.0f));
        card->setPosition(12.0f, cardTop);
        card->setScale(0.5f);
        parent.addChild(card);

        auto* fill = DrawNode::create();
        const float remaining = static_cast<float>(order.remainingSeconds()) / order.duration();
        if (mixed) {
            const bool go = order.takeaway();
            const auto ink = go ? Color4F(0.65f, 0.24f, 0.04f, 1) : Color4F(0.10f, 0.29f, 0.48f, 1);
            fill->drawSolidRect(Vec2(4, 300), Vec2(396, 344), ink);
            fill->drawSolidRect(Vec2(4, 16), Vec2(10, 300), ink);
            auto text = Label::createWithTTF(go ? "TO GO   /   PACK +20" : "DINE IN   /   PLATE",
                                             "fonts/arial.ttf", 28);
            if (text) {
                text->setPosition(200, 322);
                card->addChild(text, 2);
            }
        }
        fill->drawSolidRect(Vec2(26.0f, 35.0f), Vec2(26.0f + 348.0f * remaining, 54.0f), green);
        card->addChild(fill, 1);

        cardTop -= mixed ? 183.0f : 166.0f;
    }
}