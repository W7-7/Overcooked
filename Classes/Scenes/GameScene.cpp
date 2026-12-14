
#include "GameScene.h"

#include <cmath>
#include <string>
#include <utility>

USING_NS_CC;

// ================================
// 初始化场景
// ================================
bool GameScene::init() {
  if (!Scene::init()) {
    return false;
  }

  auto visibleSize = Director::getInstance()->getVisibleSize();

  auto origin = Director::getInstance()->getVisibleOrigin();

  // 背景
  auto background = LayerColor::create(Color4B(35, 40, 48, 255),
                                       visibleSize.width, visibleSize.height);

  background->setPosition(origin);
  addChild(background, -1);

  // 世界容器
  _world = Node::create();

  float mapWidth = KitchenMap::COLS * KitchenMap::TILE_SIZE;

  float mapHeight = KitchenMap::ROWS * KitchenMap::TILE_SIZE;

  _world->setPosition(origin.x + (visibleSize.width - mapWidth) / 2,
                      origin.y + (visibleSize.height - mapHeight) / 2);

  addChild(_world, 0);

  // 地图
  _map = KitchenMap::create();

  if (_map == nullptr) {
    return false;
  }

  _world->addChild(_map, 0);

  // 玩家
  _player = Player::create();

  if (_player == nullptr) {
    return false;
  }

  _player->setKitchenMap(_map);
  _player->setGameScene(this);
  _player->setPosition(_map->getSpawnPosition());

  _world->addChild(_player, 10);

  // 关卡标题
  _levelLabel =
      Label::createWithTTF("Level 1 - Beginner Kitchen", "fonts/arial.ttf", 28);

  if (_levelLabel) {
    _levelLabel->setPosition(origin.x + visibleSize.width / 2,
                             origin.y + visibleSize.height - 45);

    addChild(_levelLabel, 20);
  }

  // 操作说明
  // 操作说明
  auto tips = Label::createWithTTF("WASD / Arrows: Move    F1 / 7: Level 1    "
                                   "F2 / 8: Level 2    E: Interact",
                                   "fonts/arial.ttf", 16);

  if (tips) {
    tips->setPosition(origin.x + visibleSize.width / 2, origin.y + 35);

    addChild(tips, 20);
  }

  // 订单信息
  _orderLabel = Label::createWithTTF("", "fonts/arial.ttf", 18);

  if (_orderLabel) {
    _orderLabel->setPosition(origin.x + visibleSize.width / 2,
                             origin.y + visibleSize.height - 93);

    addChild(_orderLabel, 20);
  }

  // 初始化厨房设施
  rebuildStations();
  _roundTimeBar = DrawNode::create();
  if (_roundTimeBar) {
      _roundTimeBar->setPosition(origin.x + visibleSize.width / 2.0f,
          origin.y + visibleSize.height - 72.0f);
      
      addChild(_roundTimeBar, 20);
  }
  // 初始化订单
  resetOrders(_map->getCurrentLevel());

  setupKeyboard();

  // 开启每帧更新
  scheduleUpdate();

  return true;
}

// ================================
// 初始化当前关卡的所有厨房设施
// ================================
void GameScene::rebuildStations() {
  // 清除上一关设施
  _stations.clear();

  for (int row = 0; row < KitchenMap::ROWS; ++row) {
    for (int col = 0; col < KitchenMap::COLS; ++col) {

      const char tile = _map->getTile(row, col);

      StationSlot slot;
      slot.row = row;
      slot.col = col;
      slot.type = tile;

      switch (tile) {

      case 'L':
        slot.source = std::make_unique<kitchen::IngredientSource>(
            kitchen::FoodType::Lettuce);
        break;

      case 'T':
        slot.source = std::make_unique<kitchen::IngredientSource>(
            kitchen::FoodType::Tomato);
        break;

      case 'M':
        slot.source = std::make_unique<kitchen::IngredientSource>(
            kitchen::FoodType::Meat);
        break;

      case 'P':
        slot.plateRack = std::make_unique<kitchen::PlateRack>();
        break;

      case 'C':
        slot.cutting = std::make_unique<kitchen::CuttingStation>();
        break;

      case 'H':
        slot.stove = std::make_unique<kitchen::Stove>();
        break;

      case 'B':
      case 'A':
        slot.worktop = std::make_unique<kitchen::Worktop>();
        break;

      case 'G':
        slot.trash = std::make_unique<kitchen::TrashBin>();
        break;

      default:
        continue;
      }

      _stations.push_back(std::move(slot));
    }
  }

  CCLOG("Kitchen stations initialized: %d", static_cast<int>(_stations.size()));
}

// ================================
// 查找指定坐标的设施
// ================================
GameScene::StationSlot *GameScene::findStation(int row, int col) {

  for (auto &station : _stations) {
    if (station.row == row && station.col == col) {
      return &station;
    }
  }

  return nullptr;
}

// ================================
// 玩家 E 键交互
// ================================
void GameScene::interactPlayer(Player &player) {
  if (_roundFinished) {
        return;
  }

  if (_map == nullptr) {
    return;
  }

  // 玩家坐标
  const Vec2 pos = player.getPosition();

  const int playerCol =
      static_cast<int>(std::floor(pos.x / KitchenMap::TILE_SIZE));

  const int playerRow =
      KitchenMap::ROWS - 1 -
      static_cast<int>(std::floor(pos.y / KitchenMap::TILE_SIZE));

  // 面前格子
  int targetRow = playerRow;
  int targetCol = playerCol;

  switch (player.getFacing()) {

  case Player::Facing::Up:
    --targetRow;
    break;

  case Player::Facing::Down:
    ++targetRow;
    break;

  case Player::Facing::Left:
    --targetCol;
    break;

  case Player::Facing::Right:
    ++targetCol;
    break;
  }

  const char tile = _map->getTile(targetRow, targetCol);

  auto &heldFood = player.heldFoodRef();
  auto &heldPlate = player.heldPlateRef();

  // ================================
  // 1. 出餐口
  // ================================
  if (tile == 'O') {

    if (!heldPlate) {
      player.showInteractionMessage("Need a Plate!");
      return;
    }

    if (servePlate(*heldPlate)) {
      player.refreshHeldItemView();
      player.showInteractionMessage("Order Served!");
    } else {
      player.showInteractionMessage("Delivery Failed!");
    }

    return;
  }

  // ================================
  // 2. 查找厨房设施
  // ================================
  StationSlot *station = findStation(targetRow, targetCol);

  if (station == nullptr) {
    player.showInteractionMessage("Nothing to interact!");
    return;
  }

  // ================================
  // 3. 食材取料台
  // ================================
  if (station->source) {

    if (station->source->tryTake(heldFood, heldPlate)) {

      player.refreshHeldItemView();
      player.showInteractionMessage("Picked up Ingredient!");
    } else {
      player.showInteractionMessage("Hands Full!");
    }

    return;
  }

  // ================================
  // 4. 餐盘架
  // ================================
  if (station->plateRack) {

    if (station->plateRack->tryTake(heldFood, heldPlate)) {

      player.refreshHeldItemView();
      player.showInteractionMessage("Picked up Plate!");
    } else {
      player.showInteractionMessage("Hands Full!");
    }

    return;
  }

  // ================================
  // 5. 普通操作台 / 装配台
  // ================================
  if (station->worktop) {

    if (station->worktop->tryInteract(heldFood, heldPlate)) {

      player.refreshHeldItemView();
      player.showInteractionMessage("Worktop Updated!");
    } else {
      player.showInteractionMessage("Cannot Use Worktop!");
    }

    return;
  }

  // ================================
  // 6. 切配台
  // ================================
  if (station->cutting) {

    // 手里拿着食材：放到切配台
    if (heldFood) {

      if (station->cutting->tryPlace(heldFood)) {
        player.refreshHeldItemView();
        player.showInteractionMessage("Food Placed!");
      } else {
        player.showInteractionMessage("Cannot Place Food!");
      }

      return;
    }

    // 手里拿着餐盘
    if (heldPlate) {
      player.showInteractionMessage("Hands Full!");
      return;
    }

    const kitchen::Food *food = station->cutting->food();

    // 已切好的食材可以拿回
    if (food != nullptr && food->isCut()) {

      if (station->cutting->tryTake(heldFood)) {
        player.refreshHeldItemView();
        player.showInteractionMessage("Food Ready!");
      }

      return;
    }

    // 空手时开始切配
    if (station->cutting->tryStartCutting(true)) {
      player.showInteractionMessage("Cutting...");
    } else if (station->cutting->isCutting()) {
      player.showInteractionMessage("Cutting...");
    } else {
      player.showInteractionMessage("No Food to Cut!");
    }

    return;
  }

  // ================================
  // 7. 灶台
  // ================================
  if (station->stove) {

    // 手持食材：放入灶台
    if (heldFood) {

      if (station->stove->tryPlace(heldFood)) {
        player.refreshHeldItemView();
        player.showInteractionMessage("Cooking...");
      } else {
        player.showInteractionMessage("Cannot Cook This!");
      }

      return;
    }

    // 手持餐盘：盛出熟食
    if (heldPlate) {

      if (station->stove->tryPlate(heldPlate)) {
        player.refreshHeldItemView();
        player.showInteractionMessage("Food Plated!");
      } else {
          const auto* food = station->stove->food();
          if (food == nullptr) {
              player.showInteractionMessage("Pot is empty!");
          }
          else if (food->heatState() == kitchen::HeatState::Burnt) {
              player.showInteractionMessage("Food is burnt!");
          }
          else if (food->heatState() != kitchen::HeatState::Cooked) {
              player.showInteractionMessage("Still cooking!");
          }
          else {
              player.showInteractionMessage("Plate cannot take more food!");
          }
      }

      return;
    }

    // 空手：清理烧焦物
    if (station->stove->tryClearBurnt()) {
      player.showInteractionMessage("Stove Cleaned!");
    } else {
      player.showInteractionMessage("Nothing to Collect!");
    }

    return;
  }

  // ================================
  // 8. 垃圾桶
  // ================================
  if (station->trash) {

    if (station->trash->tryDiscard(heldFood, heldPlate)) {

      player.refreshHeldItemView();
      player.showInteractionMessage("Discarded!");
    } else {
      player.showInteractionMessage("Nothing to Discard!");
    }

    return;
  }

  player.showInteractionMessage("Nothing to interact!");
}

// ================================
// 每帧更新厨房加工
// ================================
void GameScene::update(float dt) {
  if (_roundFinished) {
        return;
  }

  for (auto &station : _stations) {

    if (station.cutting) {
      station.cutting->update(dt);
    }

    if (station.stove) {
      station.stove->update(dt);
    }
  }
}

// ================================
// 切换关卡
// ================================

void GameScene::switchLevel(int level) {
  // 防止空指针
  if (_map == nullptr || _player == nullptr) {
    CCLOG("Cannot switch level: map or player is null!");
    return;
  }

  // 已经是当前关卡，不重复切换
  if (level == _map->getCurrentLevel()) {
    return;
  }

  // 加载新关卡，失败则不改变玩家状态
  if (!_map->loadLevel(level)) {
    CCLOG("Failed to load level %d", level);
    return;
  }
  rebuildStations();

  // 1. 清空玩家手持食材和餐盘
  _player->clearHeldItem();

  // 2. 重置玩家位置
  _player->setPosition(_map->getSpawnPosition());

  // 3. 重置订单
  resetOrders(level);

  // 4. 更新关卡标题
  if (_levelLabel) {
    if (level == 1) {
      _levelLabel->setString("Level 1 - Beginner Kitchen");
    } else {
      _levelLabel->setString("Level 2 - Divided Kitchen");
    }
  }

  CCLOG("Successfully switched to level %d. Player items cleared.", level);
}


// ================================
// 订单初始化
// ================================
void GameScene::resetOrders(int level) {

  _orders = restaurant::OrderQueue{};

  _score = 0;
  _deliveredCount = 0;
  _expiredCount = 0;

  _targetScore = level == 2 ? 450 : 300;

  _roundFinished = false;
  _roundSecondsLeft = 180;
  

  _deliveryFeedback.clear();

  _orders.addOrder(60, restaurant::Dish::Salad);
  _orders.addOrder(60, restaurant::Dish::PanFriedMeat);

  if (level == 2) {
    _orders.addOrder(60, restaurant::Dish::TomatoMeatPlatter);
  }

  refreshOrderLabel();

  const int spawnInterval = level == 2 ? 15 : 20;

  const std::size_t maxActiveOrders = level == 2 ? 3 : 2;

  int elapsedSeconds = 0;

  std::size_t nextDish = level == 2 ? 0 : 2;

  unschedule("order-countdown");

  schedule(
      [this, spawnInterval, maxActiveOrders, elapsedSeconds,
       nextDish](float) mutable {
        const restaurant::Dish rotation[] = {
            restaurant::Dish::Salad, restaurant::Dish::PanFriedMeat,
            restaurant::Dish::TomatoMeatPlatter};

        const int newlyExpired = _orders.tickOneSecond();

        _expiredCount += newlyExpired;

        if (newlyExpired > 0) {
          _deliveryFeedback =
              "Orders timed out: " + std::to_string(newlyExpired);
        }

        ++elapsedSeconds;

        _roundSecondsLeft = 180 - elapsedSeconds;
        

        if (elapsedSeconds >= 180) {

          _roundFinished = true;
          refreshRoundTimeBar();

          int unfinishedCount = 0;

          for (const auto &order : _orders.orders()) {
            if (order.isActive()) {
              ++unfinishedCount;
            }
          }

          if (_orderLabel) {
            _orderLabel->setString(
                "Time's up | Score: " + std::to_string(_score) + " / " +
                std::to_string(_targetScore) +
                (_score >= _targetScore ? " | Passed" : " | Not passed") +
                "\nDelivered: " + std::to_string(_deliveredCount) +
                " | Timed out: " + std::to_string(_expiredCount) +
                " | Unfinished: " + std::to_string(unfinishedCount));
          }

          unschedule("order-countdown");
          return;
        }

        if (elapsedSeconds % spawnInterval == 0 &&
            _orders.tryAddOrder(maxActiveOrders, 60, rotation[nextDish])) {

          nextDish = (nextDish + 1) % 3;
        }

        refreshOrderLabel();
      },
      1.0f, "order-countdown");
}

// ================================
// 出餐与计分
// ================================
bool GameScene::servePlate(kitchen::Plate &plate) {

  if (_roundFinished) {
    return false;
  }

  const auto result = restaurant::submitKitchenPlate(_orders, plate);

  switch (result.status) {

  case restaurant::DeliveryStatus::Served:
    _score += result.points;
    ++_deliveredCount;

    _deliveryFeedback = "Served: +" + std::to_string(result.points);
    break;

  case restaurant::DeliveryStatus::BurntFood:
    _deliveryFeedback = "Cannot serve burnt food";
    break;

  case restaurant::DeliveryStatus::InvalidRecipe:
    _deliveryFeedback = "Plate does not match a recipe";
    break;

  case restaurant::DeliveryStatus::NoActiveOrder:
    _deliveryFeedback = "No matching active order";
    break;
  }

  refreshOrderLabel();

  return result.status == restaurant::DeliveryStatus::Served;
}

// ================================
// 刷新订单文字
// ================================
void GameScene::refreshRoundTimeBar() {
    if (!_roundTimeBar) {
        return;
    }

    _roundTimeBar->clear();
    _roundTimeBar->removeAllChildren();

    if (_roundFinished) {
        return;
    }

    auto* director = Director::getInstance();
    const auto size = director->getVisibleSize();
    _roundTimeBar->setPosition(director->getVisibleOrigin());

    const cocos2d::Color4F green(0.30f, 0.82f, 0.55f, 1.0f);

    // 顶部显示整局剩余时间和进度条。
    auto* timeLabel = Label::createWithSystemFont(
        "Time: " + std::to_string(_roundSecondsLeft) + "s", "Arial", 16);
    const float timeY = size.height - 72.0f;
    const float barWidth = 100.0f;
    const float textWidth = timeLabel->getContentSize().width;
    const float timeX = (size.width - textWidth - 8.0f - barWidth) / 2.0f;
    const float barX = timeX + textWidth + 8.0f;

    timeLabel->setAnchorPoint(Vec2(0.0f, 0.5f));
    timeLabel->setPosition(timeX, timeY);
    _roundTimeBar->addChild(timeLabel);

    _roundTimeBar->drawSolidRect(
        Vec2(barX, timeY - 4.0f), Vec2(barX + barWidth, timeY + 4.0f),
        cocos2d::Color4F(0.25f, 0.29f, 0.34f, 1.0f));
    _roundTimeBar->drawSolidRect(
        Vec2(barX, timeY - 4.0f),
        Vec2(barX + barWidth * (_roundSecondsLeft / 180.0f), timeY + 4.0f),
        green);

    // 左侧显示仍有效的订单，每张卡使用自己的剩余时间。
    float cardTop = size.height - 112.0f;
    for (const auto& order : _orders.orders()) {
        if (!order.isActive()) {
            continue;
        }

        const char* path = nullptr;
        switch (order.dish()) {
            case restaurant::Dish::Salad:
                path = "KitchenArt/UI/order_vegetable_salad.png";
                break;
            case restaurant::Dish::PanFriedMeat:
                path = "KitchenArt/UI/order_pan_fried_meat.png";
                break;
            case restaurant::Dish::TomatoMeatPlatter:
                path = "KitchenArt/UI/order_tomato_meat.png";
                break;
        }

        if (!path) {
            continue;
        }
        auto* card = Sprite::create(path);
        if (!card) {
            CCLOG("Cannot load order card: %s", path);
            continue;
        }

        card->setAnchorPoint(Vec2(0.0f, 1.0f));
        card->setPosition(12.0f, cardTop);
        card->setScale(0.5f);
        card->getTexture()->setAliasTexParameters();
        _roundTimeBar->addChild(card);

        auto* fill = DrawNode::create();
        const float remaining = order.remainingSeconds() / 60.0f;
        fill->drawSolidRect(
            Vec2(26.0f, 35.0f), Vec2(26.0f + 348.0f * remaining, 54.0f), green);
        card->addChild(fill, 1);

        cardTop -= 166.0f;
    }
}
void GameScene::refreshOrderLabel() {
    refreshRoundTimeBar();

    if (_orderLabel) {
        std::string text = "Score: " + std::to_string(_score) +
            " / " + std::to_string(_targetScore);

        if (!_deliveryFeedback.empty()) {
            text += " | " + _deliveryFeedback;
        }

        _orderLabel->setString(text);
    }
}

// ================================
// 关卡切换键盘
// ================================

void GameScene::setupKeyboard() {

  auto listener = EventListenerKeyboard::create();

  listener->onKeyPressed = [this](EventKeyboard::KeyCode keyCode,
                                  Event *event) {
    switch (keyCode) {

    // F1 或数字键 7：切换第一关
    case EventKeyboard::KeyCode::KEY_F1:
    case EventKeyboard::KeyCode::KEY_7:
      switchLevel(1);
      break;

    // F2 或数字键 8：切换第二关
    case EventKeyboard::KeyCode::KEY_F2:
    case EventKeyboard::KeyCode::KEY_8:
      switchLevel(2);
      break;

    default:
      break;
    }
  };

  _eventDispatcher->addEventListenerWithSceneGraphPriority(listener, this);
}
