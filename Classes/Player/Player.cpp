
#include "Player.h"

#include "Map/KitchenMap.h"
#include "PlateDelivery.h"
#include "Scenes/GameScene.h"

#include <algorithm>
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

  // 状态文字

  // ================================
  // 状态提示背景
  // ================================

  // ================================
  // 玩家头顶提示背景
  // ================================
  // ================================
  // 玩家头顶提示：只创建一套背景和文字
  // ================================
  _interactionBackground = DrawNode::create();
  if (_interactionBackground != nullptr) {
    _interactionBackground->setPosition(Vec2(0, 40));
    addChild(_interactionBackground, 9);
  }

  _interactionLabel = Label::createWithSystemFont("Empty Hands", "Arial", 10);
  if (_interactionLabel != nullptr) {
    _interactionLabel->setAnchorPoint(Vec2(0.5f, 0.5f));
    _interactionLabel->setPosition(Vec2(0, 40));
    _interactionLabel->setTextColor(Color4B::WHITE);
    _interactionLabel->enableOutline(Color4B::BLACK, 1);
    _interactionLabel->setScale(0.65f);
    addChild(_interactionLabel, 10);
  }

  // 初始提示背景按文字实际宽度绘制，最大不超过一格地板。
  if (_interactionLabel != nullptr && _interactionBackground != nullptr) {
    const Size textSize = _interactionLabel->getContentSize();
    const float maxWidth = 42.0f; // 玩家 scale=1.5，显示宽度最多 63
    const float paddingX = 4.0f;
    const float paddingY = 3.0f;
    float labelScale = _interactionLabel->getScale();
    const float availableTextWidth = maxWidth - paddingX * 2.0f;
    if (textSize.width * labelScale > availableTextWidth &&
        textSize.width > 0.0f) {
      labelScale = availableTextWidth / textSize.width;
      _interactionLabel->setScale(labelScale);
    }
    const float width =
        std::min(maxWidth, textSize.width * labelScale + paddingX * 2.0f);
    const float height = textSize.height * labelScale + paddingY * 2.0f;
    _interactionBackground->drawSolidRect(Vec2(-width / 2.0f, -height / 2.0f),
                                          Vec2(width / 2.0f, height / 2.0f),
                                          Color4F(0.08f, 0.10f, 0.13f, 0.82f));
  }

  // 手持物底图
  _heldItemSprite = Sprite::create();

  if (_heldItemSprite != nullptr) {
    _heldItemSprite->setPosition(Vec2(0, 25));
    _heldItemSprite->setScale(1.5f);
    _heldItemSprite->setVisible(false);
    addChild(_heldItemSprite, 20);
  }

  // 餐盘食材叠加图
  _heldOverlaySprite = Sprite::create();

  if (_heldOverlaySprite != nullptr) {
    _heldOverlaySprite->setPosition(Vec2(0, 25));
    _heldOverlaySprite->setScale(1.5f);
    _heldOverlaySprite->setVisible(false);
    addChild(_heldOverlaySprite, 21);
  }

  // 键盘监听
  auto listener = EventListenerKeyboard::create();

  listener->onKeyPressed = [this](EventKeyboard::KeyCode keyCode,
                                  Event *event) {
    // 回合结束后不再接收玩家移动和 E 键交互输入。
    // F1/F2/7/8 由 GameScene 的独立监听器处理，仍可切换关卡。
    if (_gameScene != nullptr && _gameScene->isRoundFinished()) {
      return;
    }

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
      handleInteraction();
      break;

    default:
      break;
    }
  };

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
// 行走动画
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
// 站立动画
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
// 玩家移动与碰撞
// ================================
void Player::update(float dt) {
  // 回合结束后清除移动状态并停止玩家移动。
  if (_gameScene != nullptr && _gameScene->isRoundFinished()) {
    _moveUp = false;
    _moveDown = false;
    _moveLeft = false;
    _moveRight = false;
    playIdleAnimation();
    return;
  }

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

  direction.normalize();

  Facing newFacing = _facing;

  if (std::abs(direction.x) > std::abs(direction.y)) {
    newFacing = direction.x > 0 ? Facing::Right : Facing::Left;
  } else {
    newFacing = direction.y > 0 ? Facing::Up : Facing::Down;
  }

  playWalkAnimation(newFacing);

  float safeDt = dt > 0.05f ? 0.05f : dt;
  Vec2 movement = direction * _moveSpeed * safeDt;

  if (_kitchenMap == nullptr) {
    setPosition(getPosition() + movement);
    return;
  }

  Vec2 position = getPosition();

  // 水平碰撞
  Vec2 nextX(position.x + movement.x, position.y);

  if (_kitchenMap->canOccupy(nextX, _collisionHalfWidth,
                             _collisionHalfHeight)) {
    position.x = nextX.x;
  }

  // 垂直碰撞
  Vec2 nextY(position.x, position.y + movement.y);

  if (_kitchenMap->canOccupy(nextY, _collisionHalfWidth,
                             _collisionHalfHeight)) {
    position.y = nextY.y;
  }

  setPosition(position);
}

// ================================
// 场景关联
// ================================
void Player::setKitchenMap(KitchenMap *map) { _kitchenMap = map; }

void Player::setGameScene(GameScene *scene) { _gameScene = scene; }

// ================================
// 手持物状态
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
  showInteractionMessage("Picked up Food!");

  return true;
}

bool Player::tryTakePlate(std::unique_ptr<kitchen::Plate> &plate) {
  if (!isHandsEmpty() || !plate) {
    return false;
  }

  _heldPlate = std::move(plate);
  refreshHeldItemDisplay();
  showInteractionMessage("Picked up Plate!");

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

// 返回手持物智能指针引用
std::unique_ptr<kitchen::Food> &Player::heldFoodRef() { return _heldFood; }

std::unique_ptr<kitchen::Plate> &Player::heldPlateRef() { return _heldPlate; }

void Player::clearHeldItem() {
  _heldFood.reset();
  _heldPlate.reset();

  refreshHeldItemDisplay();
  showInteractionMessage("Empty Hands");
}

Player::Facing Player::getFacing() const { return _facing; }

// ================================
// 手持物图片刷新
// ================================
void Player::refreshHeldItemDisplay() {
  if (_heldItemSprite == nullptr) {
    return;
  }

  // 统一设置图片的辅助逻辑
  auto setSpriteImage = [](Sprite *sprite, const std::string &path) -> bool {
    if (sprite == nullptr || path.empty()) {
      return false;
    }

    auto texture = Director::getInstance()->getTextureCache()->addImage(path);

    if (texture == nullptr) {
      CCLOG("Cannot load image: %s", path.c_str());
      sprite->setVisible(false);
      return false;
    }

    sprite->setTexture(texture);
    sprite->setTextureRect(Rect(0.0f, 0.0f, texture->getContentSize().width,
                                texture->getContentSize().height));

    sprite->setVisible(true);
    return true;
  };

  // 每次刷新，先隐藏叠加图片
  if (_heldOverlaySprite != nullptr) {
    _heldOverlaySprite->setVisible(false);
  }

  // ================================
  // 1. 手持餐盘
  // ================================
  if (_heldPlate != nullptr) {
    std::string baseImagePath = "KitchenArt/Items/plate.png";
    std::string overlayImagePath;

    // 使用队长提供的菜品识别接口
    restaurant::Dish dish{};

    const bool identified =
        restaurant::tryIdentifyKitchenDish(*_heldPlate, dish);

    if (identified) {
      switch (dish) {
      case restaurant::Dish::Salad:
        // 完整蔬菜沙拉
        baseImagePath = "KitchenArt/Dishes/dish_vegetable_salad.png";
        break;

      case restaurant::Dish::TomatoMeatPlatter:
        // 完整番茄肉拼盘
        baseImagePath = "KitchenArt/Dishes/dish_tomato_meat.png";
        break;

      case restaurant::Dish::PanFriedMeat:
        // 煎肉：空盘叠加熟肉
        baseImagePath = "KitchenArt/Items/plate.png";
        overlayImagePath = "KitchenArt/Food/beef_cooked.png";
        break;
      }
    } else if (_heldPlate->size() > 0) {
      // 半成品：空盘叠加第一份食材
      const kitchen::Food &food = _heldPlate->foodAt(0);

      using kitchen::FoodType;
      using kitchen::HeatState;

      switch (food.type()) {
      case FoodType::Lettuce:
        overlayImagePath = food.isCut() ? "KitchenArt/Food/lettuce_chopped.png"
                                        : "KitchenArt/Food/lettuce_raw.png";
        break;

      case FoodType::Tomato:
        if (food.heatState() == HeatState::Burnt)
          overlayImagePath = "KitchenArt/Food/tomato_burnt.png";
        else if (food.heatState() == HeatState::Cooked)
          overlayImagePath = "KitchenArt/Food/tomato_cooked.png";
        else if (food.isCut())
          overlayImagePath = "KitchenArt/Food/tomato_chopped.png";
        else
          overlayImagePath = "KitchenArt/Food/tomato_raw.png";
        break;

      case FoodType::Meat:
        if (food.heatState() == HeatState::Burnt)
          overlayImagePath = "KitchenArt/Food/beef_burnt.png";
        else if (food.heatState() == HeatState::Cooked)
          overlayImagePath = "KitchenArt/Food/beef_cooked.png";
        else if (food.isCut())
          overlayImagePath = "KitchenArt/Food/beef_chopped.png";
        else
          overlayImagePath = "KitchenArt/Food/beef_raw.png";
        break;
      }
    }

    // 显示盘子底图或完整成品图
    if (!setSpriteImage(_heldItemSprite, baseImagePath)) {
      if (_heldOverlaySprite != nullptr) {
        _heldOverlaySprite->setVisible(false);
      }
      return;
    }

    // 显示盘内食材叠加图
    if (!overlayImagePath.empty() && _heldOverlaySprite != nullptr) {
      setSpriteImage(_heldOverlaySprite, overlayImagePath);
    }

    return;
  }

  // ================================
  // 2. 手持散装食材
  // ================================
  if (_heldFood != nullptr) {
    using kitchen::FoodType;
    using kitchen::HeatState;

    const FoodType type = _heldFood->type();
    const HeatState heat = _heldFood->heatState();
    const bool isCut = _heldFood->isCut();

    std::string imagePath;

    switch (type) {
    case FoodType::Lettuce:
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

    setSpriteImage(_heldItemSprite, imagePath);
    return;
  }

  // ================================
  // 3. 空手
  // ================================
  _heldItemSprite->setVisible(false);

  if (_heldOverlaySprite != nullptr) {
    _heldOverlaySprite->setVisible(false);
  }
}

// 供外部模块调用
void Player::refreshHeldItemView() { refreshHeldItemDisplay(); }

// ================================
// 状态提示
// ================================

void Player::showInteractionMessage(const std::string &message) {
  if (_interactionLabel == nullptr) {
    return;
  }

  _interactionLabel->setString(message);

  if (_interactionBackground == nullptr) {
    return;
  }

  // 背景和文字共用玩家中心点，宽度随文字变化但不超过一格地板。
  const Size textSize = _interactionLabel->getContentSize();
  const float maxWidth = 42.0f; // 玩家 scale=1.5 后最多 63 像素
  const float paddingX = 4.0f;
  const float paddingY = 3.0f;
  const float availableTextWidth = maxWidth - paddingX * 2.0f;

  float labelScale = 0.65f;
  if (textSize.width > 0.0f &&
      textSize.width * labelScale > availableTextWidth) {
    labelScale = availableTextWidth / textSize.width;
  }
  _interactionLabel->setScale(labelScale);
  _interactionLabel->setPosition(Vec2(0, 40));

  const float width =
      std::min(maxWidth, textSize.width * labelScale + paddingX * 2.0f);
  const float height = textSize.height * labelScale + paddingY * 2.0f;

  _interactionBackground->clear();
  _interactionBackground->setPosition(Vec2(0, 40));
  _interactionBackground->drawSolidRect(Vec2(-width / 2.0f, -height / 2.0f),
                                        Vec2(width / 2.0f, height / 2.0f),
                                        Color4F(0.08f, 0.10f, 0.13f, 0.82f));
}

// ================================
// E 键交互：统一交给 GameScene
// ================================
void Player::handleInteraction() {
  if (_gameScene != nullptr && _gameScene->isRoundFinished()) {
    showInteractionMessage("Round Finished!");
    return;
  }

  if (_gameScene == nullptr) {
    showInteractionMessage("GameScene Not Ready!");
    return;
  }

  _gameScene->interactPlayer(*this);
}
