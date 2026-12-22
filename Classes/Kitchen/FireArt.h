#pragma once
#include "cocos2d.h"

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

    //缩放时保留像素边缘
    inline cocos2d::Sprite* make(int index, float scale) {
        auto sprite = cocos2d::Sprite::create("KitchenArt/fire_sheet.png", region(index));
        if (sprite) {
            sprite->getTexture()->setAliasTexParameters();
            sprite->setScale(scale);
        }
        return sprite;
    }
}
