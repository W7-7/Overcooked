#pragma once
#include "ResourcePaths.h"
#include "GameTexture.h"

namespace fireart {

    //前四格是灭火器和架子，后面每组动画各占四格
    enum Frame { Bottle, Tilt, Rack, Loaded, Flame, Light = 8, Dark = 12, Foam = 16 };

    //同一组的四帧按底边对齐，切换时火焰和烟雾不会上下跳动
    inline cocos2d::Rect region(int index) {
        static const cocos2d::Rect kFrames[] = {
            //手持、喷射、空架、满架
            {100, 44, 150, 246},
            {348, 69, 250, 221},
            {672, 96, 204, 196},
            {970, 17, 204, 275},

            //火焰
            {45, 302, 250, 240},
            {332, 302, 250, 240},
            {649, 302, 250, 240},
            {947, 302, 250, 240},

            //浅烟
            {77, 556, 174, 197},
            {372, 556, 174, 197},
            {656, 556, 174, 197},
            {1002, 556, 174, 197},

            //浓烟
            {42, 754, 252, 250},
            {336, 754, 252, 250},
            {644, 754, 252, 250},
            {938, 754, 252, 250},

            //泡沫
            {58, 1020, 220, 220},
            {320, 1020, 260, 220},
            {612, 1020, 302, 220},
            {932, 1020, 286, 220},
        };
        return kFrames[index];
    }

    //图集缺失时用文字标出火源和灭火器，空架和满架也要能区分
    inline void setFrame(cocos2d::Sprite* sprite, int index) {
        if (auto marker = sprite->getChildByName("fireMarker")) {
            auto label = static_cast<cocos2d::Label*>(marker);
            label->setString(index >= Flame ? "FIRE" : index == Rack ? "EMPTY" : "EXT");
            const auto size = region(index).size;
            sprite->setContentSize(size);
            label->setPosition(size.width / 2, size.height / 2);
            return;
        }

        sprite->setTextureRect(region(index));
    }

    inline cocos2d::Sprite* make(int index, float scale) {
        using namespace cocos2d;
        auto texture = gameart::load(kitchenart::kFireSheet, 1218, 1240);
        if (texture) {
            texture->setAliasTexParameters();
            auto sprite = Sprite::createWithTexture(texture, region(index));
            if (sprite) {
                sprite->setScale(scale);
            }
            return sprite;
        }

        //烟雾和泡沫只起装饰作用，缺图时跳过这两组动画
        if (index >= Light) {
            return nullptr;
        }

        auto sprite = Sprite::create();
        auto label = Label::createWithSystemFont("", "Arial", 16.f / scale);
        if (!sprite || !label) {
            return nullptr;
        }

        label->setTextColor(index >= Flame ? Color4B::RED : Color4B::WHITE);
        label->enableShadow(Color4B::BLACK, Size(1 / scale, -1 / scale), 0);
        sprite->addChild(label, 1, "fireMarker");
        sprite->setScale(scale);
        setFrame(sprite, index);
        return sprite;
    }
}
