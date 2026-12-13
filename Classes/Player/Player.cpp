#include "Player.h"
#include "Map/KitchenMap.h"

#include <cmath>
#include <string>
#include <utility>

USING_NS_CC;

// ================================
// 初始化玩家
// ================================
bool Player::init() {
  if (!Sprite::initWithFile("Characters/Baker.png", Rect(0, 0, 32, 32))) {
    return false;
  }

  setScale(1.5f);
  setAnchorPoint(Vec2(0.5f, 0.5f));

  // 交互状态文字
  _interactionLabel = Label::createWithSystemFont("Empty Hands", "Arial", 14);

  if (_interactionLabel != nullptr) {
    _interactionLabel->setTextColor(Color4B::WHITE);
    _interactionLabel->enableOutline(Color4B::BLACK, 2);
    _interactionLabel->setPosition(Vec2(0, 38));
    addChild(_interactionLabel, 10);
  }

  // 手持物图片：作为 Player 的子节点，自动跟随玩家移动
  _heldItemSprite = Sprite::create();
  if (_heldItemSprite != nullptr) {
    _heldItemSprite->setPosition(Vec2(0, 25));
    _heldItemSprite->setScale(1.5f);
    _heldItemSprite->setVisible(false);
    addChild(_heldItemSprite, 20);
  }

  // 键盘监听
  auto listener = EventListenerKeyboard::create();

  // 按下按键
  listener->onKeyPressed = [this](EventKeyboard::KeyCode keyCode,
                                  Event *event) {
    switch (keyCode) {
    case EventKeyboard::KeyCode::KEY_W:
    case EventKeyboard::KeyCode::KEY_UP_ARROW:
      _moveUp = true;
      break;

    case EventKeyboard::KeyCode::KEY_S:
    case EventKeyboard::KeyCode::KEY_DOWN_ARROW:
      _moveDown = true;
      break;

    case EventKeyboard::KeyCode::KEY_A:
    case EventKeyboard::KeyCode::KEY_LEFT_ARROW:
      _moveLeft = true;
      break;

    case EventKeyboard::KeyCode::KEY_D:
    case EventKeyboard::KeyCode::KEY_RIGHT_ARROW:
      _moveRight = true;
      break;

    case EventKeyboard::KeyCode::KEY_E:
      // E 键按下时立即交互
      handleInteraction();
      break;

    default:
      break;
    }
  };

  // 松开按键
  listener->onKeyReleased = [this](EventKeyboard::KeyCode keyCode,
                                   Event *event) {
    switch (keyCode) {
    case EventKeyboard::KeyCode::KEY_W:
    case EventKeyboard::KeyCode::KEY_UP_ARROW:
      _moveUp = false;
      break;

    case EventKeyboard::KeyCode::KEY_S:
    case EventKeyboard::KeyCode::KEY_DOWN_ARROW:
      _moveDown = false;
      break;

    case EventKeyboard::KeyCode::KEY_A:
    case EventKeyboard::KeyCode::KEY_LEFT_ARROW:
      _moveLeft = false;
      break;

    case EventKeyboard::KeyCode::KEY_D:
    case EventKeyboard::KeyCode::KEY_RIGHT_ARROW:
      _moveRight = false;
      break;

    default:
      break;
    }
  };

  _eventDispatcher->addEventListenerWithSceneGraphPriority(listener, this);

  scheduleUpdate();

  return true;
}

// ================================
// 播放行走动画
// ================================
void Player::playWalkAnimation(Facing facing) {
  if (_isMoving && _facing == facing) {
    return;
  }

  _facing = facing;
  _isMoving = true;

  if (_currentAction != nullptr) {
    stopAction(_currentAction);
    _currentAction = nullptr;
  }

  int rowY = 0;

  switch (facing) {
  case Facing::Down:
    rowY = 0;
    break;

  case Facing::Left:
    rowY = 32;
    break;

  case Facing::Right:
    rowY = 64;
    break;

  case Facing::Up:
    rowY = 96;
    break;
  }

  Vector<SpriteFrame *> frames;

  for (int i = 0; i < 6; ++i) {
    auto frame = SpriteFrame::createWithTexture(
        getTexture(), Rect(static_cast<float>(i * 32), static_cast<float>(rowY),
                           32.0f, 32.0f));

    if (frame != nullptr) {
      frames.pushBack(frame);
    }
  }

  if (frames.empty()) {
    CCLOG("Player animation has no valid frames.");
    return;
  }

  auto animation = Animation::createWithSpriteFrames(frames, 0.12f);
  auto animate = Animate::create(animation);
  auto repeat = RepeatForever::create(animate);

  _currentAction = runAction(repeat);
}

// ================================
// 播放站立动画
// ================================
void Player::playIdleAnimation() {
  if (!_isMoving) {
    return;
  }

  _isMoving = false;

  if (_currentAction != nullptr) {
    stopAction(_currentAction);
    _currentAction = nullptr;
  }

  int rowY = 0;

  switch (_facing) {
  case Facing::Down:
    rowY = 0;
    break;

  case Facing::Left:
    rowY = 32;
    break;

  case Facing::Right:
    rowY = 64;
    break;

  case Facing::Up:
    rowY = 96;
    break;
  }

  setTextureRect(Rect(0.0f, static_cast<float>(rowY), 32.0f, 32.0f));
}

// ================================
// 每帧更新玩家位置
// ================================
void Player::update(float dt) {
  Vec2 direction = Vec2::ZERO;

  if (_moveUp)
    direction.y += 1.0f;

  if (_moveDown)
    direction.y -= 1.0f;

  if (_moveLeft)
    direction.x -= 1.0f;

  if (_moveRight)
    direction.x += 1.0f;

  if (direction.isZero()) {
    playIdleAnimation();
    return;
  }

  // 归一化，避免斜向移动速度更快
  direction.normalize();

  // 判断主要移动方向
  Facing newFacing = _facing;

  if (std::abs(direction.x) > std::abs(direction.y)) {
    newFacing = direction.x > 0 ? Facing::Right : Facing::Left;
  } else {
    newFacing = direction.y > 0 ? Facing::Up : Facing::Down;
  }

  playWalkAnimation(newFacing);

  // 限制异常大的帧间隔
  float safeDt = dt > 0.05f ? 0.05f : dt;
  Vec2 movement = direction * _moveSpeed * safeDt;

  if (_kitchenMap == nullptr) {
    setPosition(getPosition() + movement);
    return;
  }

  Vec2 position = getPosition();

  // 水平方向碰撞检测
  Vec2 nextX(position.x + movement.x, position.y);

  if (_kitchenMap->canOccupy(nextX, _collisionHalfWidth,
                             _collisionHalfHeight)) {
    position.x = nextX.x;
  }

  // 垂直方向碰撞检测
  Vec2 nextY(position.x, position.y + movement.y);

  if (_kitchenMap->canOccupy(nextY, _collisionHalfWidth,
                             _collisionHalfHeight)) {
    position.y = nextY.y;
  }

  setPosition(position);
}

void Player::setKitchenMap(KitchenMap *map) { _kitchenMap = map; }

// ================================
// 手持物状态管理
// ================================
bool Player::isHandsEmpty() const { return !_heldFood && !_heldPlate; }

bool Player::hasFood() const { return _heldFood != nullptr; }

bool Player::hasPlate() const { return _heldPlate != nullptr; }

bool Player::tryTakeFood(std::unique_ptr<kitchen::Food> &food) {
  if (!isHandsEmpty() || !food) {
    return false;
  }

  _heldFood = std::move(food);
  refreshHeldItemDisplay();

  if (_interactionLabel != nullptr) {
    _interactionLabel->setString("Picked up Food!");
  }

  return true;
}

bool Player::tryTakePlate(std::unique_ptr<kitchen::Plate> &plate) {
  if (!isHandsEmpty() || !plate) {
    return false;
  }

  _heldPlate = std::move(plate);
  refreshHeldItemDisplay();

  if (_interactionLabel != nullptr) {
    _interactionLabel->setString("Picked up Plate!");
  }

  return true;
}

std::unique_ptr<kitchen::Food> Player::takeHeldFood() {
  auto food = std::move(_heldFood);
  refreshHeldItemDisplay();
  return food;
}

std::unique_ptr<kitchen::Plate> Player::takeHeldPlate() {
  auto plate = std::move(_heldPlate);
  refreshHeldItemDisplay();
  return plate;
}

kitchen::Food *Player::getHeldFood() const { return _heldFood.get(); }

kitchen::Plate *Player::getHeldPlate() const { return _heldPlate.get(); }

void Player::clearHeldItem() {
  _heldFood.reset();
  _heldPlate.reset();

  refreshHeldItemDisplay();

  if (_interactionLabel != nullptr) {
    _interactionLabel->setString("Empty Hands");
  }
}

Player::Facing Player::getFacing() const { return _facing; }

// ================================
// 刷新手持物图片
// ================================
void Player::refreshHeldItemDisplay() {
  if (_heldItemSprite == nullptr) {
    return;
  }

  std::string imagePath;

  // 手持餐盘
  if (_heldPlate != nullptr) {
    imagePath = "KitchenArt/Items/plate.png";
  }
  // 手持食材
  else if (_heldFood != nullptr) {
    using kitchen::FoodType;
    using kitchen::HeatState;

    const FoodType type = _heldFood->type();
    const HeatState heat = _heldFood->heatState();
    const bool isCut = _heldFood->isCut();

    switch (type) {
    case FoodType::Lettuce:
      // 生菜素材来自之前的自制素材包
      imagePath = isCut ? "KitchenArt/Food/lettuce_chopped.png"
                        : "KitchenArt/Food/lettuce_raw.png";
      break;

    case FoodType::Tomato:
      if (heat == HeatState::Burnt)
        imagePath = "KitchenArt/Food/tomato_burnt.png";
      else if (heat == HeatState::Cooked)
        imagePath = "KitchenArt/Food/tomato_cooked.png";
      else if (isCut)
        imagePath = "KitchenArt/Food/tomato_chopped.png";
      else
        imagePath = "KitchenArt/Food/tomato_raw.png";
      break;

    case FoodType::Meat:
      if (heat == HeatState::Burnt)
        imagePath = "KitchenArt/Food/beef_burnt.png";
      else if (heat == HeatState::Cooked)
        imagePath = "KitchenArt/Food/beef_cooked.png";
      else if (isCut)
        imagePath = "KitchenArt/Food/beef_chopped.png";
      else
        imagePath = "KitchenArt/Food/beef_raw.png";
      break;
    }
  }

  // 空手时隐藏手持物图片
  if (imagePath.empty()) {
    _heldItemSprite->setVisible(false);
    return;
  }

  auto texture =
      Director::getInstance()->getTextureCache()->addImage(imagePath);

  if (texture == nullptr) {
    CCLOG("Cannot load held item image: %s", imagePath.c_str());
    _heldItemSprite->setVisible(false);
    return;
  }

  _heldItemSprite->setTexture(texture);
  _heldItemSprite->setTextureRect(Rect(0.0f, 0.0f,
                                       texture->getContentSize().width,
                                       texture->getContentSize().height));

  _heldItemSprite->setVisible(true);
}

// 提供给其他模块调用的公开刷新接口
void Player::refreshHeldItemView() { refreshHeldItemDisplay(); }
// ================================
// 玩家与面前工位交互
// ================================
void Player::handleInteraction() {
  if (_kitchenMap == nullptr) {
    if (_interactionLabel != nullptr)
      _interactionLabel->setString("Map Not Ready!");
    return;
  }

  // 玩家所在格子
  const Vec2 pos = getPosition();

  const int playerCol =
      static_cast<int>(std::floor(pos.x / KitchenMap::TILE_SIZE));

  const int playerRow =
      KitchenMap::ROWS - 1 -
      static_cast<int>(std::floor(pos.y / KitchenMap::TILE_SIZE));

  // 玩家正前方格子
  int targetRow = playerRow;
  int targetCol = playerCol;

  switch (_facing) {
  case Facing::Up:
    targetRow--;
    break;

  case Facing::Down:
    targetRow++;
    break;

  case Facing::Left:
    targetCol--;
    break;

  case Facing::Right:
    targetCol++;
    break;
  }

  const char tile = _kitchenMap->getTile(targetRow, targetCol);

  if (!isHandsEmpty()) {
    if (_interactionLabel != nullptr)
      _interactionLabel->setString("Hands Full!");
    return;
  }

  // 根据地图字符拿取对应食材或餐盘
  switch (tile) {
  case 'L': {
    auto food = std::make_unique<kitchen::Food>(kitchen::FoodType::Lettuce);
    tryTakeFood(food);
    break;
  }

  case 'T': {
    auto food = std::make_unique<kitchen::Food>(kitchen::FoodType::Tomato);
    tryTakeFood(food);
    break;
  }

  case 'M': {
    auto food = std::make_unique<kitchen::Food>(kitchen::FoodType::Meat);
    tryTakeFood(food);
    break;
  }

  case 'P': {
    auto plate = std::make_unique<kitchen::Plate>();
    tryTakePlate(plate);
    break;
  }

  default:
    if (_interactionLabel != nullptr)
      _interactionLabel->setString("Nothing to pick up!");
    break;
  }
}
