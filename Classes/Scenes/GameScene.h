#pragma once

#include "Map/KitchenMap.h"
#include "Player/Player.h"
#include "cocos2d.h"
#include "PlateDelivery.h"
#include <string>

class GameScene : public cocos2d::Scene {
public:
  CREATE_FUNC(GameScene);

  bool init() override;

  void switchLevel(int level);
  bool servePlate(kitchen::Plate& plate);

private:
  cocos2d::Node *_world = nullptr;

  KitchenMap *_map = nullptr;

  Player *_player = nullptr;

  cocos2d::Label *_levelLabel = nullptr;
  restaurant::OrderQueue _orders;
  int _score = 0;
  int _deliveredCount = 0;
  int _expiredCount = 0;
  int _targetScore = 300;
  int _roundSecondsLeft = 180;
  bool _roundFinished = false;
  std::string _deliveryFeedback;
  cocos2d::Label* _orderLabel = nullptr;

  void resetOrders(int level);
  void refreshOrderLabel();
  void setupKeyboard();

};