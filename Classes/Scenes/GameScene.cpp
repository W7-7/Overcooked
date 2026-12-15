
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
  auto tips = Label::createWithTTF(
      "WASD / Arrows: Move    E: Interact    Space: Pause / Resume    R: Restart Level\n"
      "F1 / 7: Level 1    F2 / 8: Level 2",
      "fonts/arial.ttf", 14);
  if (tips) {
    tips->setAlignment(TextHAlignment::CENTER);
    tips->setPosition(origin.x + visibleSize.width / 2, origin.y + 35);
    addChild(tips, 20);
  }

  // Semi-transparent black panel behind the pause message.
  const Vec2 pauseCenter(origin.x + visibleSize.width / 2,
                         origin.y + visibleSize.height / 2);
  _pauseBackground = LayerColor::create(Color4B(0, 0, 0, 175), 380.0f, 132.0f);
  if (_pauseBackground) {
    _pauseBackground->setIgnoreAnchorPointForPosition(false);
    _pauseBackground->setAnchorPoint(Vec2(0.5f, 0.5f));
    _pauseBackground->setPosition(pauseCenter);
    _pauseBackground->setVisible(false);
    addChild(_pauseBackground, 999);
  }

  _pauseLabel = Label::createWithSystemFont("\xE5\xB7\xB2\xE6\x9A\x82\xE5\x81\x9C", "Microsoft YaHei", 64);
  if (_pauseLabel) {
    _pauseLabel->setPosition(pauseCenter);
    _pauseLabel->setTextColor(Color4B::WHITE);
    _pauseLabel->enableOutline(Color4B::BLACK, 3);
    _pauseLabel->setVisible(false);
    addChild(_pauseLabel, 1000);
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

  // 清理旧图片
  for (auto &station : _stations) {

    if (station.progressBar) station.progressBar->removeFromParent();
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

        // Fit the sprite canvas to one tile without changing collision or player scale.
        slot.baseSprite->setScaleX(KitchenMap::TILE_SIZE / size.width);
        slot.baseSprite->setScaleY(KitchenMap::TILE_SIZE / size.height);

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

        slot.itemSprite->setScale(2.0f);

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

        slot.itemOverlaySprite->setScale(slot.worktop ? 2.1f : 1.75f);

        slot.itemOverlaySprite->setPosition(center + Vec2(0, slot.worktop ? 20.0f : 13.0f));

        slot.itemOverlaySprite->setVisible(false);

        _world->addChild(slot.itemOverlaySprite, 7);
      }

      // 保存设施
      if (slot.cutting || slot.stove) {
        slot.progressBar = kitchen::StationProgressBar::create();
        if (slot.progressBar) {
          slot.progressBar->setScale(3.0f);
          slot.progressBar->setPosition(center + Vec2(0, 29));
          _world->addChild(slot.progressBar, 12);
        }
      }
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
            if (station.worktop) {
              const bool plated = station.worktop->plate() != nullptr;
              const Vec2 center = _map->tileToPosition(station.row, station.col);
              station.itemSprite->setScale(plated ? 2.5f : 2.0f);
              station.itemSprite->setPosition(center + Vec2(0, plated ? 16.0f : 9.0f));
            }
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
static void playerCell(const Player& player, int& playerRow, int& playerCol) {
  const Vec2 pos = player.getPosition();

  playerCol =
      static_cast<int>(std::floor(pos.x / KitchenMap::TILE_SIZE));

  playerRow =
      KitchenMap::ROWS - 1 -
      static_cast<int>(std::floor(pos.y / KitchenMap::TILE_SIZE));
}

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
  int playerRow, playerCol;
  playerCell(player, playerRow, playerCol);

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
  StationSlot *station = findStation(targetRow, targetCol);
  for (auto &slot : _stations) {
    if (station && station != &slot && slot.cutting && slot.cutting->isCutting()) {
      slot.cutting->pauseCutting();
    }
  }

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
      if (station->cutting->tryPlate(heldPlate)) {
        player.refreshHeldItemView();
        player.showInteractionMessage("Food Plated!");
      } else if (!station->cutting->food()) {
        player.showInteractionMessage("Board empty!");
      } else if (station->cutting->isCutting()) {
        player.showInteractionMessage("Still cutting!");
      } else if (!station->cutting->food()->isCut()) {
        player.showInteractionMessage("Cut first!");
      } else if (heldPlate->size() >= kitchen::Plate::MaxFoodCount) {
        player.showInteractionMessage("Plate full!");
      } else {
        player.showInteractionMessage("Cannot plate!");
      }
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
    const bool resuming = station->cutting->isPaused();
    if (station->cutting->tryStartCutting(true)) {
      player.showInteractionMessage(resuming ? "Resuming..." : "Cutting...");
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

    // A plate can supply an empty pot or collect its contents.
    if (heldPlate) {
      const auto* food = station->stove->food();
      if (!food) {
        if (station->stove->tryPlaceFromPlate(heldPlate)) {
          player.refreshHeldItemView();
          player.showInteractionMessage("Cooking...");
        } else if (heldPlate->size() == 0) {
          player.showInteractionMessage("Pot is empty!");
        } else {
          player.showInteractionMessage("Nothing to cook!");
        }
        return;
      }

      const auto heat = food->heatState();
      if (heat == kitchen::HeatState::Unheated) {
        player.showInteractionMessage("Still cooking!");
      } else if (station->stove->tryPlate(heldPlate)) {
        player.refreshHeldItemView();
        player.showInteractionMessage(heat == kitchen::HeatState::Burnt
                                          ? "Take to trash!" : "Food Plated!");
      } else if (heat == kitchen::HeatState::Burnt) {
        player.showInteractionMessage("Use empty plate!");
      } else {
        player.showInteractionMessage("Cannot plate!");
      }
      return;
    }

    if (station->stove->tryTakeBurnt(heldFood)) {
      player.refreshHeldItemView();
      player.showInteractionMessage("Take to trash!");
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
  if (_gamePaused) {
    return;
  }
  // 回合结束后冻结切菜、烹饪和设施状态。
  // 关卡切换由独立键盘监听处理，不受此限制。
  if (_roundFinished) {
    return;
  }

  // ================================
  // 1. 更新切菜和烹饪逻辑
  // ================================

  if (!_player) return;
  int playerRow, playerCol;
  playerCell(*_player, playerRow, playerCol);
  for (auto &station : _stations) {
    if (station.cutting) {
      const int distance = std::abs(station.row - playerRow) + std::abs(station.col - playerCol);
      if (station.cutting->isCutting() && (distance != 1 || !_player->isHandsEmpty())) {
        station.cutting->pauseCutting();
        _player->showInteractionMessage("Cutting paused");
      }
      station.cutting->update(dt);
      if (station.progressBar) station.progressBar->refresh(*station.cutting);
    }

    if (station.stove) {
      station.stove->update(dt);
      if (station.progressBar) station.progressBar->refresh(*station.stove);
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
  _gamePaused = false;
  if (_pauseBackground) _pauseBackground->setVisible(false);
  if (_pauseLabel) _pauseLabel->setVisible(false);
  _player->resetMovementState();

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
  _gamePaused = false;
  if (_pauseBackground) _pauseBackground->setVisible(false);
  if (_pauseLabel) _pauseLabel->setVisible(false);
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
        if (_gamePaused || _roundFinished) {
          return;
        }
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

void GameScene::togglePause() {
  if (_roundFinished) return;
  _gamePaused = !_gamePaused;
  if (_pauseBackground) _pauseBackground->setVisible(_gamePaused);
  if (_pauseLabel) _pauseLabel->setVisible(_gamePaused);
  if (_gamePaused && _player) _player->resetMovementState();
}

void GameScene::restartCurrentLevel() {
  if (!_map || !_player) return;
  const int level = _map->getCurrentLevel();
  _gamePaused = false;
  if (_pauseBackground) _pauseBackground->setVisible(false);
  if (_pauseLabel) _pauseLabel->setVisible(false);
  _player->resetMovementState();
  _player->clearHeldItem();
  _player->setPosition(_map->getSpawnPosition());
  rebuildStations();
  resetOrders(level);
  CCLOG("Restarted level %d", level);
}

void GameScene::setupKeyboard() {

  auto listener = EventListenerKeyboard::create();

  listener->onKeyPressed = [this](EventKeyboard::KeyCode keyCode,
                                  Event *event) {
    switch (keyCode) {
    case EventKeyboard::KeyCode::KEY_SPACE:
      togglePause();
      break;

    case EventKeyboard::KeyCode::KEY_R:
      restartCurrentLevel();
      break;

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
