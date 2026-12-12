#pragma once

#include "Map/KitchenMap.h"
#include "Player/Player.h"
#include "cocos2d.h"
#include "Order.h"

class GameScene : public cocos2d::Scene {
public:
  CREATE_FUNC(GameScene);

  bool init() override;

  void switchLevel(int level);

private:
  cocos2d::Node *_world = nullptr;

  KitchenMap *_map = nullptr;

  Player *_player = nullptr;

  cocos2d::Label *_levelLabel = nullptr;
  restaurant::OrderQueue _orders;
  cocos2d::Label* _orderLabel = nullptr;

  void resetOrders(int level);
  void refreshOrderLabel();
  void setupKeyboard();

};