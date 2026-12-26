#pragma once

#include "cocos2d.h"
#include "Order.h"

class OrderPanel {
public:
    static void draw(cocos2d::Node& parent,
                     const restaurant::OrderQueue& orders,
                     float visibleHeight, bool mixed);
};