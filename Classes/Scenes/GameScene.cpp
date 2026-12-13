
#include "GameScene.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <utility>
USING_NS_CC;

namespace {

// 获取食材对应的图片路径
std::string getFoodImagePath(const kitchen::Food &food) {

  using kitchen::FoodType;
  using kitchen::HeatState;

  switch (food.type()) {

  case FoodType::Lettuce:
    return food.isCut() ? "KitchenArt/Food/lettuce_chopped.png"
                        : "KitchenArt/Food/lettuce_raw.png";

  case FoodType::Tomato:

    if (food.heatState() == HeatState::Burnt)
      return "KitchenArt/Food/tomato_burnt.png";

    if (food.heatState() == HeatState::Cooked)
      return "KitchenArt/Food/tomato_cooked.png";

    return food.isCut() ? "KitchenArt/Food/tomato_chopped.png"
                        : "KitchenArt/Food/tomato_raw.png";

  case FoodType::Meat:

    if (food.heatState() == HeatState::Burnt)
      return "KitchenArt/Food/beef_burnt.png";

    if (food.heatState() == HeatState::Cooked)
      return "KitchenArt/Food/beef_cooked.png";

    return food.isCut() ? "KitchenArt/Food/beef_chopped.png"
                        : "KitchenArt/Food/beef_raw.png";
  }

  return "";
}

// 修改已有 Sprite 的图片，不重复创建节点
bool setSpriteImage(cocos2d::Sprite *sprite, const std::string &path) {

  if (sprite == nullptr || path.empty()) {
    return false;
  }

  auto texture =
      cocos2d::Director::getInstance()->getTextureCache()->addImage(path);

  if (texture == nullptr) {
    CCLOG("Cannot load image: %s", path.c_str());
    return false;
  }

  sprite->setTexture(texture);

  sprite->setTextureRect(cocos2d::Rect(0, 0, texture->getContentSize().width,
                                       texture->getContentSize().height));

  sprite->setVisible(true);

  return true;
}

} // namespace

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
                             origin.y + visibleSize.height - 78);

    addChild(_orderLabel, 20);
  }

  // 初始化厨房设施
  rebuildStations();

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

  // 清理旧图片
  for (auto &station : _stations) {

    if (station.baseSprite)
      station.baseSprite->removeFromParent();

    if (station.itemSprite)
      station.itemSprite->removeFromParent();

    if (station.itemOverlaySprite)
      station.itemOverlaySprite->removeFromParent();
  }

  _stations.clear();

  for (int row = 0; row < KitchenMap::ROWS; ++row) {

    for (int col = 0; col < KitchenMap::COLS; ++col) {

      const char tile = _map->getTile(row, col);

      StationSlot slot;

      slot.row = row;
      slot.col = col;
      slot.type = tile;

      std::string basePath;
      std::string initialItemPath;

      // 创建原有逻辑对象
      switch (tile) {

      case 'L':
        slot.source = std::make_unique<kitchen::IngredientSource>(
            kitchen::FoodType::Lettuce);

        basePath = "KitchenArt/Stations/ingredient_crate_v2.png";
        initialItemPath = "KitchenArt/Food/lettuce_raw.png";
        break;

      case 'T':
        slot.source = std::make_unique<kitchen::IngredientSource>(
            kitchen::FoodType::Tomato);

        basePath = "KitchenArt/Stations/ingredient_crate_v2.png";
        initialItemPath = "KitchenArt/Food/tomato_raw.png";
        break;

      case 'M':
        slot.source = std::make_unique<kitchen::IngredientSource>(
            kitchen::FoodType::Meat);

        basePath = "KitchenArt/Stations/ingredient_crate_v2.png";
        initialItemPath = "KitchenArt/Food/beef_raw.png";
        break;

      case 'P':
        slot.plateRack = std::make_unique<kitchen::PlateRack>();

        basePath = "KitchenArt/Stations/plate_rack.png";
        break;

      case 'C':
        slot.cutting = std::make_unique<kitchen::CuttingStation>();

        basePath = "KitchenArt/Stations/cutting_board.png";
        break;

      case 'H':
        slot.stove = std::make_unique<kitchen::Stove>();

        basePath = "KitchenArt/Stations/stove_off.png";
        break;

      case 'B':
      case 'A':
        slot.worktop = std::make_unique<kitchen::Worktop>();

        basePath = "KitchenArt/Stations/counter_single.png";
        break;

      case 'G':
        slot.trash = std::make_unique<kitchen::TrashBin>();

        basePath = "KitchenArt/Stations/trash_bin.png";
        break;

      case 'O':
        basePath = "KitchenArt/Stations/serving_pass.png";
        break;

      default:
        continue;
      }

      const Vec2 center = _map->tileToPosition(row, col);

      // ================================
      // 1. 设施底图
      // ================================

      slot.baseSprite = Sprite::create(basePath);

      if (slot.baseSprite) {

        const Size size = slot.baseSprite->getContentSize();

        float scale;

        if (tile == 'B' || tile == 'A' || tile == 'C' || tile == 'H') {

          // 16×32 素材：高度严格为 64
          scale = KitchenMap::TILE_SIZE / size.height;

        } else if (tile == 'L' || tile == 'T' || tile == 'M') {

          // 食材箱缩小一些，留出食材图标空间
          scale = 2.8f;

        } else {

          // 其他 16×16 设施
          scale = 3.0f;
        }

        slot.baseSprite->setScale(scale);

        slot.baseSprite->setAnchorPoint(Vec2(0.5f, 0.5f));

        slot.baseSprite->setPosition(center);

        _world->addChild(slot.baseSprite, 5);

      } else {

        CCLOG("Cannot create station: %s", basePath.c_str());
      }

      // ================================
      // 2. 创建台面物品图片
      // ================================

      slot.itemSprite = Sprite::create("KitchenArt/Items/plate.png");

      if (slot.itemSprite) {

        slot.itemSprite->setScale(1.5f);

        slot.itemSprite->setPosition(center + Vec2(0, 9));

        slot.itemSprite->setVisible(false);

        _world->addChild(slot.itemSprite, 6);
      }

      // ================================
      // 3. 创建餐盘内食材叠加图片
      // ================================

      slot.itemOverlaySprite =
          Sprite::create("KitchenArt/Food/lettuce_raw.png");

      if (slot.itemOverlaySprite) {

        slot.itemOverlaySprite->setScale(1.3f);

        slot.itemOverlaySprite->setPosition(center + Vec2(0, 13));

        slot.itemOverlaySprite->setVisible(false);

        _world->addChild(slot.itemOverlaySprite, 7);
      }

      // 保存设施
      _stations.push_back(std::move(slot));
    }
  }

  // 初始化图片状态
  updateStationVisuals();

  CCLOG("Kitchen stations initialized: %d", static_cast<int>(_stations.size()));
}

void GameScene::updateStationVisuals() {

  using kitchen::HeatState;

  for (auto &station : _stations) {

    std::string basePath;
    std::string itemPath;
    std::string overlayPath;

    // ================================
    // 1. 三种食材箱
    // ================================

    if (station.type == 'L') {
      itemPath = "KitchenArt/Food/lettuce_raw.png";
    } else if (station.type == 'T') {
      itemPath = "KitchenArt/Food/tomato_raw.png";
    } else if (station.type == 'M') {
      itemPath = "KitchenArt/Food/beef_raw.png";
    }

    // ================================
    // 2. 切菜板
    // ================================

    if (station.cutting) {

      const kitchen::Food *food = station.cutting->food();

      if (food != nullptr) {

        basePath = (food->isCut() || station.cutting->isCutting())
                       ? "KitchenArt/Stations/cutting_board_chop.png"
                       : "KitchenArt/Stations/cutting_board.png";

        itemPath = getFoodImagePath(*food);

      } else {

        basePath = "KitchenArt/Stations/cutting_board.png";
      }
    }

    // ================================
    // 3. 灶台
    // ================================

    if (station.stove) {

      const kitchen::Food *food = station.stove->food();

      if (food == nullptr) {

        basePath = "KitchenArt/Stations/stove_off.png";

      } else {

        const double elapsed = station.stove->elapsedSeconds();

        if (food->heatState() == HeatState::Burnt) {

          // 目前素材没有单独的烧焦灶台
          basePath = "KitchenArt/Stations/stove_on_3.png";

        } else if (food->heatState() == HeatState::Cooked) {

          basePath = "KitchenArt/Stations/stove_on_3.png";

        } else if (elapsed < 2.0) {

          basePath = "KitchenArt/Stations/stove_on_1.png";

        } else if (elapsed < 4.0) {

          basePath = "KitchenArt/Stations/stove_on_2.png";

        } else {

          basePath = "KitchenArt/Stations/stove_on_3.png";
        }

        itemPath = getFoodImagePath(*food);
      }
    }

    // ================================
    // 4. 操作台和装配台
    // ================================

    if (station.worktop) {

      const kitchen::Food *food = station.worktop->food();

      const kitchen::Plate *plate = station.worktop->plate();

      if (food != nullptr) {

        // 台面上是散装食材
        itemPath = getFoodImagePath(*food);
      } else if (plate != nullptr) {

        // 优先识别完整菜品，避免装配台只显示盘内第一份食材。
        // 与 Player 手持餐盘的显示逻辑保持一致。
        restaurant::Dish dish{};
        const bool identified =
            restaurant::tryIdentifyKitchenDish(*plate, dish);

        if (identified) {
          switch (dish) {
          case restaurant::Dish::Salad:
            itemPath = "KitchenArt/Dishes/dish_vegetable_salad.png";
            break;

          case restaurant::Dish::TomatoMeatPlatter:
            itemPath = "KitchenArt/Dishes/dish_tomato_meat.png";
            break;

          case restaurant::Dish::PanFriedMeat:
            // 煎肉使用餐盘底图，并叠加熟肉图片。
            itemPath = "KitchenArt/Items/plate.png";
            overlayPath = "KitchenArt/Food/beef_cooked.png";
            break;
          }
        } else {
          // 尚未组成完整菜品时，保留原有的半成品显示方式。
          itemPath = "KitchenArt/Items/plate.png";

          if (plate->size() > 0) {
            overlayPath = getFoodImagePath(plate->foodAt(0));
          }
        }
      }
    }

    // ================================
    // 5. 更新设施底图
    // ================================

    if (!basePath.empty() && station.baseSprite != nullptr &&
        station.currentBasePath != basePath) {

      if (setSpriteImage(station.baseSprite, basePath)) {

        station.currentBasePath = basePath;
      }
    }

    // ================================
    // 6. 更新台面物品
    // ================================

    if (station.itemSprite != nullptr) {

      if (!itemPath.empty()) {

        if (station.currentItemPath != itemPath) {

          if (setSpriteImage(station.itemSprite, itemPath)) {

            station.currentItemPath = itemPath;
          }
        }

        station.itemSprite->setVisible(true);

      } else {

        station.itemSprite->setVisible(false);

        station.currentItemPath.clear();
      }
    }

    // ================================
    // 7. 更新餐盘里的食材
    // ================================

    if (station.itemOverlaySprite != nullptr) {

      if (!overlayPath.empty()) {

        if (station.currentOverlayPath != overlayPath) {

          if (setSpriteImage(station.itemOverlaySprite, overlayPath)) {

            station.currentOverlayPath = overlayPath;
          }
        }

        station.itemOverlaySprite->setVisible(true);

      } else {

        station.itemOverlaySprite->setVisible(false);

        station.currentOverlayPath.clear();
      }
    }
  }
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

  // 回合结束后禁止继续使用厨房设施或出餐。
  if (_roundFinished) {
    player.showInteractionMessage("Round Finished!");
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
        player.showInteractionMessage("Food Not Ready!");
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

  // 回合结束后冻结切菜、烹饪和设施状态。
  // 关卡切换由独立键盘监听处理，不受此限制。
  if (_roundFinished) {
    return;
  }

  // ================================
  // 1. 更新切菜和烹饪逻辑
  // ================================

  for (auto &station : _stations) {

    if (station.cutting) {
      station.cutting->update(dt);
    }

    if (station.stove) {
      station.stove->update(dt);
    }
  }

  // ================================
  // 2. 根据最新状态刷新设施贴图
  // ================================

  updateStationVisuals();
}

// ================================
// 切换关卡
// ================================

void GameScene::switchLevel(int level) {

  if (_map == nullptr || _player == nullptr) {
    return;
  }

  if (level == _map->getCurrentLevel()) {
    return;
  }

  if (!_map->loadLevel(level)) {
    CCLOG("Failed to load level %d", level);
    return;
  }

  // 新关卡只重建设施一次
  rebuildStations();

  // 清空玩家手持物
  _player->clearHeldItem();

  // 重置出生位置
  _player->setPosition(_map->getSpawnPosition());

  // 重置订单
  resetOrders(level);

  // 更新关卡标题
  if (_levelLabel) {
    if (level == 1) {
      _levelLabel->setString("Level 1 - Beginner Kitchen");
    } else {
      _levelLabel->setString("Level 2 - Divided Kitchen");
    }
  }

  CCLOG("Successfully switched to level %d", level);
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
void GameScene::refreshOrderLabel() {

  std::string orderText = "Time: " + std::to_string(_roundSecondsLeft) +
                          "s | Score: " + std::to_string(_score) + " / " +
                          std::to_string(_targetScore) + " | Orders";

  for (const auto &order : _orders.orders()) {

    if (!order.isActive()) {
      continue;
    }

    orderText += " | ";

    switch (order.dish()) {

    case restaurant::Dish::Salad:
      orderText += "Salad";
      break;

    case restaurant::Dish::PanFriedMeat:
      orderText += "Pan-fried meat";
      break;

    case restaurant::Dish::TomatoMeatPlatter:
      orderText += "Tomato-meat platter";
      break;
    }

    orderText += " (" + std::to_string(order.remainingSeconds()) + "s)";
  }

  if (_orderLabel) {

    if (!_deliveryFeedback.empty()) {
      orderText += "\n" + _deliveryFeedback;
    }

    _orderLabel->setString(orderText);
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
