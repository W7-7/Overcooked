#include "Kitchen/FireArt.h"

#include "GameScene.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <utility>
USING_NS_CC;

namespace {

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

//下方还有相连的柜台时，前面的台面会挡住这一格的柜门
bool hideCabinet(const KitchenMap& map, int row, int col) {
  const std::string cabinets = "ABVCH";
  return cabinets.find(map.getTile(row, col)) != std::string::npos &&
         cabinets.find(map.getTile(row + 1, col)) != std::string::npos;
}

//操作台、切配台和灶台的上半张贴图是台面，下半张是柜门
void showTopOnly(Sprite* sprite) {
  const auto size = sprite->getTexture()->getContentSize();
  sprite->setTextureRect(Rect(0, 0, size.width, size.height / 2));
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

  _map->loadLevel(1);
  _world->addChild(_map, 0);

  // Initially create P1; Enter confirms the selected number of players.
  if (!rebuildPlayers()) return false;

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
  _controlsLabel = Label::createWithTTF(
      "WASD / Arrows: Move    E: Interact    Enter: Start    Space: Pause / Resume    R: Restart Level\n"
      "F1 / 7: Level 1    F2 / 8: Level 2    F3 / 9: Level 3",
      "fonts/arial.ttf", 14);
  if (_controlsLabel) {
    _controlsLabel->setAlignment(TextHAlignment::CENTER);
    _controlsLabel->setPosition(origin.x + visibleSize.width / 2, origin.y + 35);
    addChild(_controlsLabel, 20);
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
  _startBackground = LayerColor::create(
      Color4B(0, 0, 0, 175), 440.0f, 132.0f);
  if (_startBackground) {
      _startBackground->setIgnoreAnchorPointForPosition(false);
      _startBackground->setAnchorPoint(Vec2(0.5f, 0.5f));
      _startBackground->setPosition(pauseCenter);
      addChild(_startBackground, 999);
  }

  _startLabel = Label::createWithSystemFont(
      u8"\u6309 Enter \u5F00\u59CB\u6E38\u620F", "Microsoft YaHei", 26);
  if (_startLabel) {
      _startLabel->setPosition(pauseCenter);
      _startLabel->setTextColor(Color4B::WHITE);
      addChild(_startLabel, 1000);
  }
  // 订单信息
  _orderLabel = Label::createWithTTF("", "fonts/arial.ttf", 18);

  if (_orderLabel) {
    _orderLabel->setPosition(origin.x + visibleSize.width / 2,
                             origin.y + visibleSize.height - 93);

    addChild(_orderLabel, 20);
  }
  auto* scoreCard = Sprite::create("KitchenArt/UI/score_panel_tall.png");
  if (scoreCard) {
      auto* panel = Node::create();
      panel->setPosition(_world->getPositionX() + mapWidth + 12.0f,
          _world->getPositionY() + mapHeight);
      addChild(panel, 20);

      const auto artSize = scoreCard->getContentSize();
      scoreCard->setAnchorPoint(Vec2(0.0f, 1.0f));
      scoreCard->setScaleX(200.0f / artSize.width);
      scoreCard->setScaleY(320.0f / artSize.height);
      panel->addChild(scoreCard);

      auto createStatLabel = [panel](float y) {
          auto* label = Label::createWithSystemFont("", "Arial", 18);
          label->setTextColor(Color4B(72, 36, 23, 255));
          label->setHorizontalAlignment(TextHAlignment::CENTER);
          label->setPosition(100.0f, y);
          panel->addChild(label, 1);
          return label;
          };

      _currentScoreLabel = createStatLabel(-67.0f);

      _scoreEffects = Node::create();
      panel->addChild(_scoreEffects, 3);

      _targetScoreLabel = createStatLabel(-136.0f);
      _orderStatsLabel = createStatLabel(-240.0f);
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

bool GameScene::rebuildPlayers() {
  if (!_world || !_map) return false;

  // Prepare all new players first. If a character fails to load, keep
  // the current scene intact and do not start the countdown.
  std::vector<Player *> nextPlayers;
  for (int id = 1; id <= _playerCount; ++id) {
    auto *player = Player::create();
    if (!player) return false;
    player->setKitchenMap(_map);
    player->setGameScene(this);
    player->configurePlayer(id, _playerCount == 2);
    player->setPosition(_map->getSpawnPosition(id));
    nextPlayers.push_back(player);
  }
  for (auto *player : _players) player->removeFromParent();
  _players = std::move(nextPlayers);
  for (auto *player : _players) _world->addChild(player, 10);
  return true;
}

Player *GameScene::findPlayer(int playerId) const {
  for (auto *player : _players) {
    if (player->playerId() == playerId) return player;
  }
  return nullptr;
}

//地上的灭火器以瓶身为中心，放下和走动时都按24×24判断
static Vec2 bottleCenter(const KitchenMap& map, int row, int col) {
  return map.tileToPosition(row, col);
}

static bool overlapsBottle(const Player& player, const Vec2& pos, const Vec2& bottlePos) {
  return std::abs(pos.x - bottlePos.x) < 12.f + player.collisionHalfWidth() &&
         std::abs(pos.y - bottlePos.y) < 12.f + player.collisionHalfHeight();
}

bool GameScene::transferPlayerItem(Player& sender) {
  if (_playerCount != 2 || !hasRoundStarted() || _gamePaused ||
      _roundFinished || !_map || _players.size() != 2) {
    return false;
  }

  if (findPlayer(sender.playerId()) != &sender) return false;
  Player* receiver = findPlayer(sender.playerId() == 1 ? 2 : 1);
  if (!receiver) return false;

  if (sender.isHandsEmpty()) {
    sender.showInteractionMessage("Nothing to pass");
    return false;
  }
  if (!receiver->isHandsEmpty()) {
    sender.showInteractionMessage("Other player hands full");
    return false;
  }

  const Vec2 from = sender.getPosition();
  const Vec2 to = receiver->getPosition();
  const Vec2 delta = to - from;
  const float distanceSquared = delta.lengthSquared();
  constexpr float maxPassDistance = 56.0f;
  if (distanceSquared > maxPassDistance * maxPassDistance) {
    sender.showInteractionMessage("Move closer to pass");
    return false;
  }

  // Sample the segment to prevent passing through walls or workstations.
  const float distance = std::sqrt(distanceSquared);
  const int samples = std::max(1, static_cast<int>(std::ceil(distance / 8.0f)));
  for (int i = 1; i < samples; ++i) {
    const float t = static_cast<float>(i) / samples;
    const Vec2 point = from + delta * t;
    if (!_map->canOccupy(point, 1.0f, 1.0f)) {
      sender.showInteractionMessage("Path blocked");
      return false;
    }
  }

  if (!sender.transferHeldItemTo(*receiver)) {
    sender.showInteractionMessage("Cannot pass item");
    return false;
  }
  return true;
}

bool GameScene::canPlayerOccupy(const Player& player, const Vec2& position) const {

  //只检查地上的灭火器，台上的沿用操作台碰撞范围
  if (_looseBottle && _map->isWalkable(_bottleRow, _bottleCol) &&
      overlapsBottle(player, position, bottleCenter(*_map, _bottleRow, _bottleCol)))
    return false;

  for (auto* other : _players) {
    if (other == &player) continue;
    const Vec2 delta = position - other->getPosition();
    if (std::abs(delta.x) < player.collisionHalfWidth() + other->collisionHalfWidth() &&
        std::abs(delta.y) < player.collisionHalfHeight() + other->collisionHalfHeight()) {
      return false;
    }
  }
  return true;
}

void GameScene::stopAllPlayers() {
  for (auto *player : _players) player->resetMovementState();
}

void GameScene::resetPlayers() {
  stopAllPlayers();
  for (auto *player : _players) {
    player->clearHeldItem();
    player->setPosition(_map->getSpawnPosition(player->playerId()));
  }
}

void GameScene::rebuildStations() {
  if (_looseBottle)
    _looseBottle->removeFromParent();
  _looseBottle = nullptr;
  _bottleRow = _bottleCol = -1;

  // 清理旧图片
  for (auto &station : _stations) {

    if (station.boxView) station.boxView->removeFromParent();
    if (station.caption) station.caption->removeFromParent();
    if (station.smoke) station.smoke->removeFromParent();
    if (station.jet) station.jet->removeFromParent();
    if (station.fireIcon) station.fireIcon->removeFromParent();
    if (station.extinguisherIcon) station.extinguisherIcon->removeFromParent();
    if (station.progressBar) station.progressBar->removeFromParent();
    if (station.baseSprite)
      station.baseSprite->removeFromParent();

    if (station.itemSprite)
      station.itemSprite->removeFromParent();

    if (station.plateView)
      station.plateView->removeFromParent();
  }

  _stations.clear();
  _plates = std::make_unique<kitchen::PlateCycle>(_map->getCurrentLevel() == 1 ? 4 : 5);

  for (int row = 0; row < KitchenMap::ROWS; ++row) {

    for (int col = 0; col < KitchenMap::COLS; ++col) {

      const char tile = _map->getTile(row, col);

      StationSlot slot;

      slot.row = row;
      slot.col = col;
      slot.type = tile;

      if (tile == 'E') {
        slot.extinguisherIcon = fireart::make(fireart::Loaded, .33f);
        if (slot.extinguisherIcon) {
          slot.extinguisherIcon->setAnchorPoint(Vec2(.5f, 0));
          slot.extinguisherIcon->setPosition(_map->tileToPosition(row, col) - Vec2(0, 32));
          _world->addChild(slot.extinguisherIcon, 7);
        }
        _stations.push_back(std::move(slot));
        continue;
      }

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
        basePath = "KitchenArt/Stations/rack_new.png";
        break;

      case 'C':
        slot.cutting = std::make_unique<kitchen::CuttingStation>();

        basePath = "KitchenArt/Stations/cutting_board.png";
        break;

      case 'H':
        slot.stove = std::make_unique<kitchen::Stove>();

        basePath = "KitchenArt/Stations/stove_off.png";
        break;

      case 'K':
        slot.packing = std::make_unique<kitchen::PackingStation>();
        basePath = "KitchenArt/Stations/counter_single.png";
        break;
      case 'X':
        basePath = "KitchenArt/Stations/serving_pass.png";
        break;
      case 'V':
      case 'B':
      case 'A': {
        if (tile != 'V') slot.worktop = std::make_unique<kitchen::Worktop>();
        auto counter = [](char c) { return c == 'B' || c == 'A' || c == 'V'; };
        const bool left = counter(_map->getTile(row, col-1));
        const bool right = counter(_map->getTile(row, col+1));
        const char* part = left ? (right ? "middle" : "right") : (right ? "left" : "single");
        basePath = std::string("KitchenArt/Stations/counter_") + part + ".png";
        break;
      }

      case 'G':
        slot.trash = std::make_unique<kitchen::TrashBin>();

        basePath = "KitchenArt/Stations/trash_bin.png";
        break;

      case 'W':
        basePath = "KitchenArt/Stations/sink_new.png";
        break;
      case 'D':
        basePath = "KitchenArt/Stations/return_new.png";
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

      // Use the visible bounds of each transparent sprite as the tile.
      const bool topOnly = hideCabinet(*_map, row, col);
      slot.baseSprite = Sprite::create(basePath);
      if (slot.baseSprite) {
        if (topOnly) showTopOnly(slot.baseSprite);
        if (tile == 'P') slot.baseSprite->setTextureRect(Rect(89,94,1077,1093));
        if (tile == 'W') slot.baseSprite->setTextureRect(Rect(166,108,922,1078));
        if (tile == 'D') slot.baseSprite->setTextureRect(Rect(110,82,1034,1102));
        const Size size = slot.baseSprite->getContentSize();

        // Fit the sprite canvas to one tile without changing collision or player scale.
        slot.baseSprite->setScaleX(KitchenMap::TILE_SIZE / size.width);
        slot.baseSprite->setScaleY(KitchenMap::TILE_SIZE / size.height);

        slot.baseSprite->setAnchorPoint(Vec2(0.5f, 0.5f));

        slot.baseSprite->setPosition(center);

        _world->addChild(slot.baseSprite, 5);
        if (tile == 'K' || tile == 'X') {
          const bool pack = tile == 'K';
          auto icon = DrawNode::create();
          auto rect = [icon](float x,float y,float w,float h,Color4B color) {
            icon->drawSolidRect(Vec2(x,y),Vec2(x+w,y+h),Color4F(color));
          };
          const Color4B ink(59,38,47,255), gold(254,186,86,255), paper(255,230,174,255);
          if (!pack) {
            rect(25,49,14,9,ink);
            rect(28,49,8,6,paper);
          }
          rect(16,26,32,25,ink);
          rect(19,29,26,19,gold);
          if (pack) {
            rect(19,29,26,8,{197,111,55,255});
            rect(29,34,6,14,paper);
          } else {
            rect(23,37,15,4,ink);
            rect(34,34,5,10,ink);
            rect(39,37,3,4,ink);
          }
          rect(4,4,56,19,ink);
          rect(5,21,54,2,gold);
          auto label = Label::createWithTTF(pack ? "PACK" : "TO GO","fonts/arial.ttf",12);
          label->setPosition(32,13);
          label->setTextColor(paper);
          icon->addChild(label);
          icon->setScaleX(size.width/64.f);
          icon->setScaleY(size.height/64.f);
          slot.baseSprite->addChild(icon);
        }

      } else {

        CCLOG("Cannot create station: %s", basePath.c_str());
      }

      // ================================
      // 2. 创建台面物品图片
      // ================================

      slot.itemSprite = Sprite::create("KitchenArt/Items/plate.png");

      if (slot.itemSprite) {

        slot.itemSprite->setScale(2.0f);

        //只露出台面时，食材和餐盘都放在格子中间
        slot.itemSprite->setPosition(center + Vec2(0, topOnly ? 0 : 9));

        slot.itemSprite->setVisible(false);

        _world->addChild(slot.itemSprite, 6);
      }

      if (tile == 'W') {
        auto badge = Label::createWithTTF("", "fonts/arial.ttf", 13);
        badge->enableOutline(Color4B(25,33,48,255), 2);
        badge->setPosition(center + Vec2(0,-17));
        _world->addChild(badge,8);
        slot.caption = badge;
      }
      if (slot.worktop || slot.packing) {
        slot.boxView = kitchen::BoxView::create();
        slot.boxView->setPosition(center + Vec2(0, topOnly ? 0 : 14));
        _world->addChild(slot.boxView,8);
      }
      if (slot.worktop || slot.packing || tile == 'P' || tile == 'D') {
        slot.plateView = kitchen::PlateView::create();
        if (slot.plateView) {
          slot.plateView->setPosition(center + Vec2(0, topOnly ? 0 : 16));
          _world->addChild(slot.plateView, 7);
        }
      }

      // 保存设施
      if (slot.cutting || slot.stove || slot.packing || tile == 'W') {
        slot.progressBar = kitchen::StationProgressBar::create();
        if (slot.progressBar) {
          slot.progressBar->setScale(3.0f);
          slot.progressBar->setPosition(center + Vec2(0, 29));
          _world->addChild(slot.progressBar, 12);
        }
      }

      if (slot.stove) {
        auto effect = [&](int frame, float scale, int z) {
          auto icon = fireart::make(frame, scale);
          if (icon) {
            icon->setVisible(false);
            _world->addChild(icon, z);
          }
          return icon;
        };

        //所有关卡都能冒烟，只有第二关会起火
        slot.smoke = effect(fireart::Light, .16f, 9);
        if (_map->getCurrentLevel() == 2) {
          slot.fireIcon = effect(fireart::Flame, .21f, 11);
          slot.jet = effect(fireart::Foam, .18f, 13);
          if (slot.fireIcon)
            slot.fireIcon->setPosition(center + Vec2(0, 15));
          if (slot.jet)
            slot.jet->setAnchorPoint(Vec2(0, .5f));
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
    if (station.stove) {
      auto& stove = *station.stove;
      const auto food = stove.food();
      const bool burning = stove.isOnFire();
      const bool burnt = food && food->heatState() == kitchen::HeatState::Burnt;
      const Vec2 center = _map->tileToPosition(station.row, station.col);

      if (station.progressBar)
        station.progressBar->refresh(stove, _map->getCurrentLevel() == 2);

      if (station.fireIcon) {
        station.fireIcon->setVisible(burning);
        if (burning)
          station.fireIcon->setTextureRect(
              fireart::region(fireart::Flame + int(station.effectTime * 8) % 4));
      }

      //烧焦前3秒冒浅烟，烧焦后改为浓烟
      if (auto smoke = station.smoke) {
        bool heavy = burnt && !stove.extinguished();
        bool light = food && !burnt && stove.elapsedSeconds() >= 12;
        smoke->setVisible(heavy || light || station.mist > 0);

        if (smoke->isVisible()) {
          float phase = std::fmod(station.effectTime, 1.f);
          smoke->setTextureRect(
              fireart::region((heavy ? fireart::Dark : fireart::Light) + int(phase * 4)));
          smoke->setScale(heavy ? .155f : .125f);
          smoke->setPosition(center + Vec2(0, (burning ? 45.f : 23.f) + phase * 13));
          smoke->setOpacity((heavy ? 215 : 175) * (1 - phase * .4f) *
                            (station.mist > 0 ? station.mist : 1.f));
        }
      }

      //灭火后的第一秒先喷泡沫，再让残烟慢慢消散
      if (auto jet = station.jet) {
        jet->setVisible(station.mist > .56f);
        if (jet->isVisible()) {
          jet->setTextureRect(
              fireart::region(fireart::Foam + std::min(3, int((1 - station.mist) * 9))));
          jet->setOpacity(std::min(255.f, (station.mist - .56f) * 2100));
        }
      }
    }
    if (station.type == 'P' && station.plateView)
      station.plateView->stack(_plates->clean.available(), false);
    if (station.type == 'D' && station.plateView)
      station.plateView->stack(_plates->returns.returned(), true);
    if (station.caption) {
      const std::string label = _plates->sink.waiting() ? std::to_string(_plates->sink.waiting()) : "";
      if (station.progressBar) station.progressBar->wash(_plates->sink.progress());
      if (station.caption->getString() != label) station.caption->setString(label);
    }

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

        itemPath = kitchen::foodImagePath(*food);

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

        itemPath = kitchen::foodImagePath(*food);
      }
    }

    // ================================
    // 4. 操作台和装配台
    // ================================

    if (station.boxView)
      station.boxView->refresh(station.packing ? station.packing->ready() : station.box.get());
    if (station.packing) {
      if (station.plateView) station.plateView->refresh(station.packing->plate());
      if (station.progressBar) station.progressBar->wash(station.packing->progress());
    }
    if (station.worktop) {
      if (station.plateView) {
        if (station.worktop->stacked()) station.plateView->stack(station.worktop->stacked(),true);
        else station.plateView->refresh(station.worktop->plate());
      }
      if (const auto* food = station.worktop->food()) {
        itemPath = kitchen::foodImagePath(*food);
      }
    }

    // ================================
    // 5. 更新设施底图
    // ================================

    if (!basePath.empty() && station.baseSprite != nullptr &&
        station.currentBasePath != basePath) {

      if (setSpriteImage(station.baseSprite, basePath)) {

        //切菜或加热时会切换整张贴图，换完后仍然只显示台面
        if (hideCabinet(*_map, station.row, station.col))
          showTopOnly(station.baseSprite);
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
  if (!hasRoundStarted() || _gamePaused) {
    return;
  }
  // 回合结束后禁止继续使用厨房设施或出餐。
  if (_roundFinished) {
    player.showInteractionMessage("Round Finished!");
    return;
  }

  if (!_map || !_plates || findPlayer(player.playerId()) != &player) {
    return;
  }
  const int playerId = player.playerId();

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

  //走到瓶边时人物中心可能已经进了同一格，朝向瓶子仍然可以捡起
  if (_looseBottle && playerRow == _bottleRow && playerCol == _bottleCol) {
    const Vec2 delta = bottleCenter(*_map, playerRow, playerCol) - player.getPosition();
    const Vec2 facing(float(targetCol - playerCol), float(playerRow - targetRow));
    if (delta.dot(facing) >= std::abs(delta.cross(facing))) {
      targetRow = playerRow;
      targetCol = playerCol;
    }
  }
  const char tile = _map->getTile(targetRow, targetCol);
  StationSlot *station = findStation(targetRow, targetCol);
  for (auto &slot : _stations) {
    if (station && station != &slot && slot.packing) slot.packing->pause(playerId);
    if (station && station != &slot && slot.cutting &&
        slot.cutting->operatorId() == playerId) {
      slot.cutting->pauseCutting(playerId);
    }
  }

  auto &heldFood = player.heldFoodRef();
  auto &heldPlate = player.heldPlateRef();
  if (station && tile != 'W') _plates->sink.pause(playerId);
  auto& stack = player.dirtyStack();
  auto& box = player.heldBox();
  auto report = [&](const char* text) {
    player.refreshHeldItemView();
    player.showInteractionMessage(text);
    updateStationVisuals();
  };
  // 地上和台上的灭火器共用一份位置，捡走后才腾出这一格
  if (_looseBottle && targetRow == _bottleRow && targetCol == _bottleCol) {
    if (!player.isHandsEmpty()) {
      report("Empty your hands first");
      return;
    }

    _looseBottle->removeFromParent();
    _looseBottle = nullptr;
    _bottleRow = _bottleCol = -1;
    player.setExtinguisher(true);
    report("Extinguisher picked up");
    return;
  }

  if (station && tile == 'E') {
    if (player.hasExtinguisher()) {
      player.setExtinguisher(false);
      if (station->extinguisherIcon)
        station->extinguisherIcon->setTextureRect(fireart::region(fireart::Loaded));
      report("Extinguisher returned");
    } else {

      //地上、台上和两名玩家手里共用一个灭火器
      bool available = !_looseBottle;
      for (const auto* other : _players) {
        if (other->hasExtinguisher())
          available = false;
      }
      if (!available) {
        report(_looseBottle ? "Rack empty" : "Extinguisher in use");
      } else if (!player.isHandsEmpty()) {
        report("Empty your hands first");
      } else {
        player.setExtinguisher(true);
        if (station->extinguisherIcon)
          station->extinguisherIcon->setTextureRect(fireart::region(fireart::Rack));
        report("Extinguisher picked up");
      }
    }
    return;
  }

  if (player.hasExtinguisher()) {
    if (station && station->stove && station->stove->tryExtinguish()) {
      station->mist = 1;
      station->spraying = playerId;
      player.sprayPose(true);

      //根据手持位置和灶台位置确定泡沫的方向和长度
      if (auto jet = station->jet) {
        Vec2 start = player.getPosition() + Vec2(0, 37);
        Vec2 delta = _map->tileToPosition(station->row, station->col) + Vec2(0, 12) - start;
        jet->setPosition(start);
        jet->setRotation(-CC_RADIANS_TO_DEGREES(delta.getAngle()));
        jet->setScaleX(delta.length() / 280.f);
        jet->setScaleY(.14f);
      }
      report("Fire extinguished");
    } else {
      const bool floor = _map->isWalkable(targetRow, targetCol);
      const auto* table = station ? station->worktop.get() : nullptr;
      if (!floor && !table) {
        report("Face an empty tile or counter");
        return;
      }
      if (table && (table->food() || table->plate() || table->stacked() || station->box)) {
        report("Counter occupied");
        return;
      }

      //放下前检查两名玩家的碰撞范围，避免把人卡住
      const auto bottlePos = bottleCenter(*_map, targetRow, targetCol);
      if (floor) {
        for (auto* other : _players) {
          if (overlapsBottle(*other, other->getPosition(), bottlePos)) {
            report("Tile occupied");
            return;
          }
        }
      }

      auto* bottle = fireart::make(fireart::Bottle, .15f);
      if (!bottle || _looseBottle) {
        report("Cannot place here");
        return;
      }

      _looseBottle = bottle;
      _bottleRow = targetRow;
      _bottleCol = targetCol;

      if (floor) {
        bottle->setAnchorPoint(Vec2(.5f, .5f));
        bottle->setPosition(bottlePos);

        //阴影跟着瓶子一起移除
        auto* shadow = DrawNode::create();
        shadow->drawSolidCircle(Vec2::ZERO, 12.f, 0.f, 32, Color4F(.14f, .09f, .18f, .32f));
        shadow->setScale(1.f / bottle->getScale(), .38f / bottle->getScale());
        shadow->setPosition(bottle->getContentSize().width * .5f, 0);
        bottle->addChild(shadow, -1);
      } else {
        const float lift = hideCabinet(*_map, targetRow, targetCol) ? 0.f : 14.f;
        bottle->setPosition(_map->tileToPosition(targetRow, targetCol) + Vec2(0, lift));
      }

      _world->addChild(bottle, floor ? 4 : 8);
      player.setExtinguisher(false);
      report("Extinguisher placed");
    }
    return;
  }

  if (tile == 'X') {
    if (!box) { report("Pack at PACK first"); return; }
    if (applyDelivery(_orders.submitPlate(box->contents, true))) {
      box.reset();
      report("To go served!");
    } else report("No to-go order");
    return;
  }
  if (station && station->worktop && (box || station->box)) {
    auto& top = *station->worktop;
    if (station->box && player.isHandsEmpty()) {
      box = std::move(station->box);
      report("Take to TO GO");
    } else if (box && !station->box && !top.food() && !top.plate() && !top.stacked()) {
      station->box = std::move(box);
      report("Box placed");
    } else report("No space");
    return;
  }
  if (box) {
    if (tile == 'G') { box.reset(); report("Box discarded"); }
    else report("Use TO GO");
    return;
  }
  if (station && station->packing) {
    auto& pack = *station->packing;
    if (pack.ready()) {
      if (player.isHandsEmpty() && pack.take(box)) report("Take to TO GO");
      else report("Empty hands first");
    } else if (pack.plate()) {
      if (pack.operatorId() == playerId) report("Packing...");
      else if (pack.operatorId()) report("Pack station busy");
      else if (pack.start(playerId, player.isHandsEmpty())) report("Packing...");
      else report("Empty hands first");
    } else if (pack.place(heldPlate)) {
      report(playerId == 1 ? "E: Start packing" : "K: Start packing");
    } else report("Need plated dish");
    return;
  }
  if (!stack.empty() && tile != 'D' && tile != 'W' && !(station && station->worktop)) {
    player.showInteractionMessage("Take to sink");
    return;
  }
  if (tile == 'W' || tile == 'D' || tile == 'P') {
    const char* feedback;
    if (tile == 'W') {
      if (heldFood || heldPlate) {
        feedback = "Hands full";
      } else if (!stack.empty()) {
        _plates->sink.load(stack);
        feedback = playerId == 2 ? "K: Wash plates" : "E: Wash plates";
      } else {
        if (_plates->sink.start(playerId, player.isHandsEmpty())) {
          feedback = "Washing...";
        } else if (_plates->sink.washing()) {
          feedback = _plates->sink.operatorId() == playerId
              ? "Washing..." : "Sink occupied!";
        } else {
          feedback = "Bring dirty plates";
        }
      }
    } else if (tile == 'D') {
      feedback = (heldFood || heldPlate) ? "Hands full" : _plates->returns.collect(stack)
          ? "Take to sink" : _plates->dining.pending() ? "Still dining" : "No dirty plates";
    } else if (heldPlate) {
      feedback = heldPlate->dirty() ? "Wash plate first" : _plates->clean.putBack(heldPlate)
          ? "Plate returned" : "Empty plates only";
    } else {
      feedback = !_plates->clean.available() ? "No clean plates" : _plates->clean.tryTake(heldFood,heldPlate)
          ? "Picked up plate" : "Cannot plate";
    }
    player.refreshHeldItemView();
    player.showInteractionMessage(feedback);
    updateStationVisuals();
    return;
  }
  if (heldPlate && heldPlate->dirty() && station && !station->worktop) {
    player.showInteractionMessage("Wash plate first");
    return;
  }

  // ================================
  // 1. 出餐口
  // ================================
  if (tile == 'O') {

    if (!heldPlate) {
      player.showInteractionMessage("Need a Plate!");
      return;
    }

    if (servePlate(*heldPlate)) {
      _plates->dining.served(heldPlate);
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
  if (station->worktop) {

    bool movingStack = !stack.empty() || station->worktop->stacked();
    if (movingStack ? (!heldFood && !heldPlate && station->worktop->transferStack(stack))
                    : station->worktop->tryInteract(heldFood, heldPlate)) {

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
    const int operatorId = station->cutting->operatorId();
    if (operatorId != 0 && operatorId != playerId) {
      player.showInteractionMessage("Board occupied!");
      return;
    }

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
    if (station->cutting->tryStartCutting(playerId, player.isHandsEmpty())) {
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
      if (station->stove->isOnFire()) {
          player.showInteractionMessage("Stove on fire!");
          return;
      }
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
  if (!hasRoundStarted() || _gamePaused) {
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

  if (_players.empty() || !_plates) return;

  // Each player moves once. Collision queries use the other player's
  // current position, so sequential moves cannot overlap or swap boxes.
  for (auto *player : _players) player->update(dt);

  const auto canContinue = [](Player *player, const StationSlot &slot) {
    if (!player || !player->isHandsEmpty()) return false;
    int row, col;
    playerCell(*player, row, col);
    return std::abs(slot.row - row) + std::abs(slot.col - col) == 1;
  };

  for (auto& slot : _stations) {
    if (!slot.packing || !slot.packing->operatorId()) continue;
    const int id = slot.packing->operatorId();
    auto packer = findPlayer(id);
    if (!canContinue(packer,slot)) {
      slot.packing->pause(id);
      if (packer) packer->showInteractionMessage("Packing paused");
    } else if (slot.packing->update(dt, _plates->clean)) {
      packer->showInteractionMessage(id == 1 ? "E: Take box" : "K: Take box");
    }
  }
  const int sinkId = _plates->sink.operatorId();
  Player *washer = findPlayer(sinkId);
  if (sinkId != 0) {
    bool nearSink = false;
    for (const auto &slot : _stations) {
      if (slot.type == 'W' && canContinue(washer, slot)) nearSink = true;
    }
    if (!nearSink && _plates->sink.pause(sinkId) && washer) {
      washer->showInteractionMessage("Wash paused");
    }
  }

  // Shared plate circulation and washing advance once per frame.
  const bool washing = _plates->sink.washing();
  _plates->update(dt);
  if (washing && !_plates->sink.washing() && washer &&
      _plates->sink.waiting() == 0) {
    washer->showInteractionMessage("Clean plates back on rack");
  }

  for (auto &station : _stations) {
    if (station.cutting) {
      const int cutterId = station.cutting->operatorId();
      Player *cutter = findPlayer(cutterId);
      if (cutterId != 0 && !canContinue(cutter, station) &&
          station.cutting->pauseCutting(cutterId) && cutter) {
        cutter->showInteractionMessage("Cutting paused");
      }
      station.cutting->update(dt);
      if (station.progressBar) station.progressBar->refresh(*station.cutting);
    }

    if (station.stove) {
      const auto* foodBeforeUpdate = station.stove->food();
      const bool wasBurnt =
          foodBeforeUpdate && foodBeforeUpdate->heatState() == kitchen::HeatState::Burnt;

      const bool wasOnFire = station.stove->isOnFire();
      station.stove->update(dt, _map && _map->getCurrentLevel() == 2);

      const auto* foodAfterUpdate = station.stove->food();

      //只在食材刚烧焦的这一帧扣分，分数最低为0
      if (!wasBurnt && foodAfterUpdate &&
          foodAfterUpdate->heatState() == kitchen::HeatState::Burnt) {
        const int deduction = _score < 10 ? _score : 10;
        _score -= deduction;
        _burntPointsLost += deduction;
        showScoreChange(-deduction, "Food burnt!");
        _deliveryFeedback =
            deduction ? "Food burnt | Score -" + std::to_string(deduction) : "Food burnt!";
        refreshOrderLabel();
      }
      if (!wasOnFire && station.stove->isOnFire()) {
        _deliveryFeedback = "Stove on fire!";
        refreshOrderLabel();
      }

      //喷射结束后恢复手持姿势，残烟继续消散
      station.effectTime = std::fmod(station.effectTime + dt, 60.f);
      station.mist = std::max(0.f, station.mist - dt);
      if (station.spraying && station.mist <= .56f) {
        if (auto p = findPlayer(station.spraying))
          p->sprayPose(false);
        station.spraying = 0;
      }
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

  if (_map == nullptr || _players.empty()) {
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
  resetPlayers();
  rebuildStations();

  // 重置订单
  resetOrders(level);

  // 更新关卡标题
  if (_levelLabel) {
    if (level == 1) {
      _levelLabel->setString("Level 1 - Beginner Kitchen");
    } else {
      _levelLabel->setString(level == 2 ? "Level 2 - Divided Kitchen" : "Level 3 - Takeaway Rush");
    }
  }

  CCLOG("Successfully switched to level %d", level);
}

// ================================
// 订单初始化
// ================================
void GameScene::resetOrders(int level) {
  unschedule("order-countdown");
  _roundStarted = false;
  refreshStartPrompt();
  if (_startBackground) {
      _startBackground->setVisible(true);
  }
  if (_startLabel) {
      _startLabel->setVisible(true);
  }
  _orders = restaurant::OrderQueue{};

  if (_scoreEffects) _scoreEffects->removeAllChildren();
  _score = 0;
  _deliveredCount = 0;
  _expiredCount = 0;
  _totalTips = 0;
  _timeoutPointsLost = 0;
  _burntPointsLost = 0;

  _targetScore = level == 3 ? 550 : level == 2 ? 450 : 300;

  _roundFinished = false;
  _gamePaused = false;
  if (_resultOverlay) _resultOverlay->setVisible(false);
  if (_pauseBackground) _pauseBackground->setVisible(false);
  if (_pauseLabel) _pauseLabel->setVisible(false);
  _roundSecondsLeft = 180;
  

  _deliveryFeedback.clear();

  _orders.addOrder(60, restaurant::Dish::Salad);
  _orders.addOrder(level == 3 ? 75 : 60, restaurant::Dish::PanFriedMeat, level == 3);

  if (level >= 2) {
    _orders.addOrder(60, restaurant::Dish::TomatoMeatPlatter);
  }

  refreshOrderLabel();

}

void GameScene::refreshStartPrompt() {
    if (_controlsLabel) {
      _controlsLabel->setString(_playerCount == 2
          ? "P1: WASD Move / E Use / Q Pass    P2: Arrows / K Use / L Pass\n"
            "Enter: Start    Space: Pause    R: Restart    F1/7: L1    F2/8: L2    F3/9: L3"
          : "WASD / Arrows: Move    E: Interact    Enter: Start    Space: Pause / Resume    R: Restart Level\n"
            "F1 / 7: Level 1    F2 / 8: Level 2    F3 / 9: Level 3");
    }
    if (!_startLabel) {
        return;
    }

    const char* text = _playerCount == 2
        ? "SELECT GAME MODE\n"
        "1: Single Player   |   2: Two Players\n"
        "Selected: Two Players\n"
        "Press Enter to start"
        : "SELECT GAME MODE\n"
        "1: Single Player   |   2: Two Players\n"
        "Selected: Single Player\n"
        "Press Enter to start";
    _startLabel->setString(text);
}

void GameScene::startRound() {
  if (!_map || _roundStarted || _roundFinished) {
      return;
  }

  // Confirm mode before starting the one shared timer.
  if (_players.size() != static_cast<std::size_t>(_playerCount)) {
    if (!rebuildPlayers()) {
      CCLOG("Failed to create selected players");
      return;
    }
  }
  stopAllPlayers();
  _roundStarted = true;
  if (_startBackground) {
      _startBackground->setVisible(false);
  }
  if (_startLabel) {
      _startLabel->setVisible(false);
  }
  const int level = _map->getCurrentLevel();

  const int spawnInterval = level >= 2 ? 15 : 20;

  const std::size_t maxActiveOrders = level >= 2 ? 3 : 2;

  int elapsedSeconds = 0;

  std::size_t nextDish = level >= 2 ? 0 : 2;

  unschedule("order-countdown");

  schedule(
      [this, spawnInterval, maxActiveOrders, elapsedSeconds,
       nextDish, level, nextType = 0](float) mutable {
        if (_gamePaused || _roundFinished) {
          return;
        }
        const restaurant::Dish rotation[] = {
            restaurant::Dish::Salad, restaurant::Dish::PanFriedMeat,
            restaurant::Dish::TomatoMeatPlatter};

        const int newlyExpired = _orders.tickOneSecond();

        _expiredCount += newlyExpired;

        if (newlyExpired > 0) {
            const int penalty = 20 * newlyExpired;
            const int deduction = penalty < _score ? penalty : _score;
            _score -= deduction;
            _timeoutPointsLost += deduction;
            showScoreChange(-deduction, "Time out!");

            _deliveryFeedback =
                "Orders timed out: " + std::to_string(newlyExpired) +
                (deduction ? " | Score -" + std::to_string(deduction) : "");
        }

        ++elapsedSeconds;

        _roundSecondsLeft = 180 - elapsedSeconds;
        

        if (elapsedSeconds >= 180) {

          _roundFinished = true;
          refreshOrderLabel();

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

          showRoundResult(_score >= _targetScore);
          unschedule("order-countdown");
          return;
        }

        const bool takeaway = level == 3 && (nextType == 0 || nextType == 3);
        if (elapsedSeconds % spawnInterval == 0 &&
            _orders.tryAddOrder(maxActiveOrders, takeaway ? 75 : 60, rotation[nextDish], takeaway)) {
          nextType = (nextType + 1) % 5;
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

  if (!_roundStarted || _gamePaused || _roundFinished) {
    return false;
  }

  return applyDelivery(restaurant::submitKitchenPlate(_orders, plate));
}

bool GameScene::applyDelivery(const restaurant::DeliveryResult& result) {

  switch (result.status) {

  case restaurant::DeliveryStatus::Served:
      _score += result.points + result.tip;
      showScoreChange(result.points + result.tip);
      _totalTips += result.tip;

    ++_deliveredCount;

    _deliveryFeedback = "Served: +" + std::to_string(result.points) +
        " | Tip: +" + std::to_string(result.tip);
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

  // Only the round countdown decides the final result.


  return result.status == restaurant::DeliveryStatus::Served;
}

// ================================
// 刷新订单文字
// ================================
// Result overlay: cover only the kitchen map, leaving all side UI visible.
void GameScene::showRoundResult(bool success) {
  _roundFinished = true;
  _gamePaused = false;
  unschedule("order-countdown");

  if (_pauseBackground) _pauseBackground->setVisible(false);
  if (_pauseLabel) _pauseLabel->setVisible(false);
  stopAllPlayers();

  const char *imagePath = success
      ? "KitchenArt/UI/result_success.png"
      : "KitchenArt/UI/result_failure.png";

  if (_world == nullptr || _map == nullptr) {
    CCLOG("Cannot show result screen: world or map is null.");
    return;
  }

  if (_resultOverlay == nullptr) {
    _resultOverlay = Sprite::create(imagePath);
    if (_resultOverlay == nullptr) {
      CCLOG("Cannot load result image: %s", imagePath);
      return;
    }
    _resultOverlay->setAnchorPoint(Vec2::ZERO);
    _resultOverlay->getTexture()->setAliasTexParameters();
    addChild(_resultOverlay, 2000);
  } else {
    // Reuse the same sprite after a restart or level switch.
    if (!setSpriteImage(_resultOverlay, imagePath)) {
      CCLOG("Cannot switch result image: %s", imagePath);
      return;
    }
  }

  // KitchenMap is 13 x 9 tiles: 832 x 576 pixels.
  const float mapWidth = KitchenMap::COLS * KitchenMap::TILE_SIZE;
  const float mapHeight = KitchenMap::ROWS * KitchenMap::TILE_SIZE;
  const Size imageSize = _resultOverlay->getContentSize();
  if (imageSize.width <= 0.0f || imageSize.height <= 0.0f) {
    CCLOG("Invalid result image size: %s", imagePath);
    return;
  }

  _resultOverlay->setAnchorPoint(Vec2::ZERO);
  _resultOverlay->setPosition(_world->getPosition());
  _resultOverlay->setScaleX(mapWidth / imageSize.width);
  _resultOverlay->setScaleY(mapHeight / imageSize.height);
  _resultOverlay->setLocalZOrder(2000);
  _resultOverlay->setVisible(true);
}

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
    const bool mixed = _map->getCurrentLevel() == 3;
    float cardTop = size.height - (mixed ? 136.0f : 112.0f);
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
        const float remaining = float(order.remainingSeconds()) / order.duration();
        if (mixed) {
            const bool go = order.takeaway();
            const auto ink = go ? Color4F(0.65f,0.24f,0.04f,1) : Color4F(0.10f,0.29f,0.48f,1);
            fill->drawSolidRect(Vec2(4,300),Vec2(396,344),ink);
            fill->drawSolidRect(Vec2(4,16),Vec2(10,300),ink);
            auto text = Label::createWithTTF(go ? "TO GO   /   PACK +20" : "DINE IN   /   PLATE",
                                             "fonts/arial.ttf",28);
            text->setPosition(200,322);
            card->addChild(text,2);
        }
        fill->drawSolidRect(
            Vec2(26.0f, 35.0f), Vec2(26.0f + 348.0f * remaining, 54.0f), green);
        card->addChild(fill, 1);

        cardTop -= mixed ? 183.0f : 166.0f;
    }
}

void GameScene::showScoreChange(int amount, const char* zeroMessage) {
  if (!_scoreEffects)
    return;

  //分数为0时显示原因，避免出现扣0分的提示
  const std::string text =
      amount == 0 ? std::string(zeroMessage) : (amount > 0 ? "+" : "") + std::to_string(amount);
  if (text.empty())
    return;

  auto* label = Label::createWithSystemFont(text, "Arial", amount ? 23 : 17);
  if (!label)
    return;
  label->setTextColor(amount > 0 ? Color4B(18, 133, 61, 255) : Color4B(202, 36, 38, 255));
  label->enableBold();
  label->enableShadow(Color4B(255, 251, 226, 220), Size(1, -1), 0);

  // 短时间内连续得分或扣分时，先把上一条往上移开
  for (auto* old : _scoreEffects->getChildren()) {
    if (old->getPositionY() < -76)
      old->setPositionY(-76);
  }
  label->setPosition(amount ? 159.f : 100.f, amount ? -86.f : -102.f);
  _scoreEffects->addChild(label);

  //数字上浮1.5秒，最后0.65秒淡出
  label->runAction(Sequence::create(
      Spawn::create(MoveBy::create(1.5f, Vec2(0, amount ? 39.f : 13.f)),
                    Sequence::create(DelayTime::create(.85f), FadeOut::create(.65f), nullptr),
                    nullptr),
      RemoveSelf::create(), nullptr));
}

void GameScene::refreshOrderLabel() {
    refreshRoundTimeBar();

    if (_currentScoreLabel) {
        _currentScoreLabel->setString("Current score\n" + std::to_string(_score));
    }

    if (_targetScoreLabel) {
        _targetScoreLabel->setString("Target score\n" + std::to_string(_targetScore));
    }

    if (_orderStatsLabel) {
        _orderStatsLabel->setString(
            "Delivered: " + std::to_string(_deliveredCount) +
            "\nTips: +" + std::to_string(_totalTips) +
            "\nTimed out: " + std::to_string(_expiredCount) +
            " (-" + std::to_string(_timeoutPointsLost) + ")" +
            "\nBurnt penalty: -" + std::to_string(_burntPointsLost));
    }

    if (_orderLabel) {
        _orderLabel->setString(_deliveryFeedback);
    }
}

// ================================
// 关卡切换键盘
// ================================

void GameScene::togglePause() {
  if (!_roundStarted || _roundFinished) return;
  _gamePaused = !_gamePaused;
  if (_pauseBackground) _pauseBackground->setVisible(_gamePaused);
  if (_pauseLabel) _pauseLabel->setVisible(_gamePaused);
  if (_gamePaused) stopAllPlayers();
}

void GameScene::restartCurrentLevel() {
  if (!_map || _players.empty()) return;
  const int level = _map->getCurrentLevel();
  _gamePaused = false;
  if (_pauseBackground) _pauseBackground->setVisible(false);
  if (_pauseLabel) _pauseLabel->setVisible(false);
  resetPlayers();
  rebuildStations();
  resetOrders(level);
  CCLOG("Restarted level %d", level);
}

void GameScene::setupKeyboard() {

  auto listener = EventListenerKeyboard::create();

  listener->onKeyPressed = [this](EventKeyboard::KeyCode keyCode,
                                  Event *event) {
    switch (keyCode) {
        case EventKeyboard::KeyCode::KEY_1:
        case EventKeyboard::KeyCode::KEY_2:
            if (!_roundStarted && !_roundFinished) {
                _playerCount = keyCode == EventKeyboard::KeyCode::KEY_2 ? 2 : 1;
                refreshStartPrompt();
            }
            break;
        case EventKeyboard::KeyCode::KEY_ENTER:
        case EventKeyboard::KeyCode::KEY_KP_ENTER:
            startRound();
            break;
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
        case EventKeyboard::KeyCode::KEY_F3:
        case EventKeyboard::KeyCode::KEY_9:
            switchLevel(3);
            break;

        default:
            break;
       
    
    }
  };

  _eventDispatcher->addEventListenerWithSceneGraphPriority(listener, this);
}
