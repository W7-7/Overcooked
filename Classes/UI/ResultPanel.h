#pragma once

#include "cocos2d.h"

class ResultPanel {
public:
    void show(cocos2d::Node& parent, bool success, const cocos2d::Vec2& origin,
              const cocos2d::Size& size);
    void hide();

private:
    cocos2d::Sprite* overlay_ = nullptr;
};
