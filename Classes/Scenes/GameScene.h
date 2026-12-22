
#pragma once

#include "cocos2d.h"

#include "Map/KitchenMap.h"
#include "PlateDelivery.h"
#include "Player/Player.h"

// 厨房设施
#include "Kitchen/CuttingStation.h"
#include "Kitchen/Food.h"
#include "Kitchen/IngredientSource.h"
#include "Kitchen/Plate.h"
#include "Kitchen/PlateCycle.h"
#include "Kitchen/StationProgressBar.h"
#include "Kitchen/PlateView.h"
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

  void switchLevel(int level);

  bool servePlate(kitchen::Plate &plate);
  void startRound();
  bool hasRoundStarted() const { return _roundStarted; }
  int playerCount() const { return _playerCount; }

  void interactPlayer(Player &player);
  bool transferPlayerItem(Player& sender);
  bool canPlayerOccupy(const Player &player, const cocos2d::Vec2 &position) const;

  // 当前回合是否已经结束；供 Player 禁止移动和交互
  bool isRoundFinished() const { return _roundFinished; }
  bool isGamePaused() const { return _gamePaused; }

private:
  // ================================
  // 厨房设施
  // ================================

  bool applyDelivery(const restaurant::DeliveryResult& result);
  struct StationSlot {
    std::unique_ptr<kitchen::PackingStation> packing;
    kitchen::Box box;
    kitchen::BoxView* boxView = nullptr;
    kitchen::StationProgressBar *progressBar = nullptr;

    int row = 0;
    int col = 0;

    char type = '\0';

    std::unique_ptr<kitchen::IngredientSource> source;
    cocos2d::Label *caption = nullptr;

    //每个灶台单独记录动画时间，灭火后还要等残烟散去
    float effectTime = 0, mist = 0;
    int spraying = 0; //正在喷射的玩家编号，0表示无人喷射

    cocos2d::Sprite *smoke = nullptr, *jet = nullptr;
    cocos2d::Sprite* fireIcon = nullptr;
    cocos2d::Sprite* extinguisherIcon = nullptr;

    std::unique_ptr<kitchen::CuttingStation> cutting;
    std::unique_ptr<kitchen::Stove> stove;
    std::unique_ptr<kitchen::Worktop> worktop;
    std::unique_ptr<kitchen::TrashBin> trash;
    std::string currentBasePath;
    std::string currentItemPath;
    // 设施底图
    cocos2d::Sprite *baseSprite = nullptr;

    // 台面物品或食材图
    cocos2d::Sprite *itemSprite = nullptr;

    // 餐盘内的食材叠加图
    kitchen::PlateView *plateView = nullptr;
  };

  // ================================
  // 场景与地图
  // ================================

  cocos2d::Node *_world = nullptr;

  KitchenMap *_map = nullptr;

  std::vector<Player *> _players;
  bool rebuildPlayers();
  Player *findPlayer(int playerId) const;
  void stopAllPlayers();
  void resetPlayers();
  cocos2d::Label *_controlsLabel = nullptr;
  std::unique_ptr<kitchen::PlateCycle> _plates;

  cocos2d::Label *_levelLabel = nullptr;
  // Result image overlay, covering only the kitchen map.
  cocos2d::Sprite *_resultOverlay = nullptr;
  cocos2d::LayerColor *_pauseBackground = nullptr;
  cocos2d::Label *_pauseLabel = nullptr;
  cocos2d::LayerColor* _startBackground = nullptr;
  cocos2d::Label* _startLabel = nullptr;
  bool _gamePaused = false;

  std::vector<StationSlot> _stations;

  // ================================
  // 订单和结算
  // ================================

  restaurant::OrderQueue _orders;

  //灭火器放在地上或台上时，记录它所在的格子
  cocos2d::Sprite* _looseBottle = nullptr;
  int _bottleRow = -1, _bottleCol = -1;

  //得分提示单独放在一层，重开时一起清除
  cocos2d::Node* _scoreEffects = nullptr;
  void showScoreChange(int amount, const char* zeroMessage = "");

  int _score = 0;
  int _deliveredCount = 0;
  int _expiredCount = 0;
  int _totalTips = 0;
  int _timeoutPointsLost = 0;
  int _burntPointsLost = 0;
  int _targetScore = 300;
  int _roundSecondsLeft = 180;
  cocos2d::DrawNode* _roundTimeBar = nullptr;
 
  void refreshRoundTimeBar();
  bool _roundFinished = false;
  bool _roundStarted = false;
  int _playerCount = 1;
  void refreshStartPrompt();

  std::string _deliveryFeedback;

  cocos2d::Label *_orderLabel = nullptr;
  cocos2d::Label* _currentScoreLabel = nullptr;
  cocos2d::Label* _targetScoreLabel = nullptr;
  cocos2d::Label* _orderStatsLabel = nullptr;
  // ================================
  // 设施管理
  // ================================

  void rebuildStations();

  StationSlot *findStation(int row, int col);

  // 刷新所有设施上的动态图片
  void updateStationVisuals();

  // ================================
  // 订单管理
  // ================================

  void resetOrders(int level);

  void refreshOrderLabel();

  // ================================
  // 输入与更新
  // ================================

  void setupKeyboard();
  void togglePause();
  void restartCurrentLevel();
  void showRoundResult(bool success);

  void update(float dt) override;
};
