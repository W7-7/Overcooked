
#pragma once

#include "cocos2d.h"

#include "Map/KitchenMap.h"
#include "Player/Player.h"

#include "PlateDelivery.h"

// 厨房设施
#include "Kitchen/CuttingStation.h"
#include "Kitchen/Food.h"
#include "Kitchen/IngredientSource.h"
#include "Kitchen/Plate.h"
#include "Kitchen/PlateRack.h"
#include "Kitchen/Stove.h"
#include "Kitchen/TrashBin.h"
#include "Kitchen/Worktop.h"

#include <memory>
#include <string>
#include <vector>

class GameScene : public cocos2d::Scene {
public:
  CREATE_FUNC(GameScene);

  bool init() override;

  // 关卡切换
  void switchLevel(int level);

  // 出餐
  bool servePlate(kitchen::Plate &plate);
  bool isRoundFinished() const { return _roundFinished; }
  // 玩家交互：由 Player 按 E 时调用
  void interactPlayer(Player &player);

private:
  // =========================
  // 厨房设施槽位
  // =========================

  struct StationSlot {

    int row = 0;
    int col = 0;

    char type = '\0';

    std::unique_ptr<kitchen::IngredientSource> source;

    std::unique_ptr<kitchen::PlateRack> plateRack;

    std::unique_ptr<kitchen::CuttingStation> cutting;

    std::unique_ptr<kitchen::Stove> stove;

    std::unique_ptr<kitchen::Worktop> worktop;

    std::unique_ptr<kitchen::TrashBin> trash;
  };

  // =========================
  // 场景与地图
  // =========================

  cocos2d::Node *_world = nullptr;

  KitchenMap *_map = nullptr;

  Player *_player = nullptr;

  cocos2d::Label *_levelLabel = nullptr;

  // 所有关卡设施
  std::vector<StationSlot> _stations;

  // =========================
  // 订单与结算系统
  // =========================

  restaurant::OrderQueue _orders;

  int _score = 0;

  int _deliveredCount = 0;

  int _expiredCount = 0;

  int _targetScore = 300;

  int _roundSecondsLeft = 180;
  cocos2d::DrawNode* _roundTimeBar = nullptr;
  void refreshRoundTimeBar();
  bool _roundFinished = false;

  std::string _deliveryFeedback;

  cocos2d::Label *_orderLabel = nullptr;

  // =========================
  // 厨房设施管理
  // =========================

  // 根据当前地图重新创建厨房设施
  void rebuildStations();

  // 根据地图坐标寻找设施
  StationSlot *findStation(int row, int col);

  // =========================
  // 订单管理
  // =========================

  void resetOrders(int level);

  void refreshOrderLabel();

  // =========================
  // 输入与更新
  // =========================

  void setupKeyboard();

  // 每帧更新切菜和烹饪进度
  void update(float dt) override;
};
