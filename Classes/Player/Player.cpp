
#include "Player.h"

#include "Map/KitchenMap.h"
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
  // Head status: larger black text with no background.
  _interactionLabel = Label::createWithSystemFont("Empty Hands", "Arial", 14);
  if (_interactionLabel != nullptr) {
    _interactionLabel->setAnchorPoint(Vec2(0.5f, 0.5f));
    _interactionLabel->setPosition(Vec2(0, 40));
    _interactionLabel->setTextColor(Color4B::BLACK);
    _interactionLabel->setScale(1.0f);
    addChild(_interactionLabel, 10);
  }

  _heldItemSprite = Sprite::create();

  if (_heldItemSprite != nullptr) {
    _heldItemSprite->setPosition(Vec2(0, 25));
    _heldItemSprite->setScale(1.5f);
    _heldItemSprite->setVisible(false);
    addChild(_heldItemSprite, 20);
  }

  _heldPlateView = kitchen::PlateView::create();
  if (!_heldPlateView) return false;
  _heldPlateView->setPosition(Vec2(-5, 25));
  _heldPlateView->setScale(1.2f / getScale());
  addChild(_heldPlateView, 20);

  // 键盘监听
  auto listener = EventListenerKeyboard::create();

  listener->onKeyPressed = [this](EventKeyboard::KeyCode keyCode,
                                  Event *event) {
    // 回合结束后不再接收玩家移动和 E 键交互输入。
    // F1/F2/7/8 由 GameScene 的独立监听器处理，仍可切换关卡。
    if (_gameScene != nullptr &&
        (!_gameScene->hasRoundStarted() ||
         _gameScene->isRoundFinished() || _gameScene->isGamePaused())) {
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
  if (_gameScene != nullptr &&
      (!_gameScene->hasRoundStarted() || _gameScene->isGamePaused())) {
    resetMovementState();
    return;
  }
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

void Player::resetMovementState() {
  _moveUp = _moveDown = _moveLeft = _moveRight = false;
  playIdleAnimation();
}

// ================================
// 手持物状态
// ================================
bool Player::isHandsEmpty() const { return !_heldFood && !_heldPlate && _dirty.empty(); }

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
  _dirty.clear();
  _heldPlate.reset();

  refreshHeldItemDisplay();
  showInteractionMessage("Empty Hands");
}

Player::Facing Player::getFacing() const { return _facing; }

// ================================
// 手持物图片刷新
// ================================
void Player::refreshHeldItemDisplay() {
  if (_dirty.empty()) _heldPlateView->refresh(_heldPlate.get());
  else _heldPlateView->stack(int(_dirty.size()), true);
  if (_interactionLabel) _interactionLabel->setPositionY(!_dirty.empty() ? 50.0f + 5.0f*_dirty.size() : _heldPlate ? 50.0f : 40.0f);
  if (!_heldItemSprite) return;
  _heldItemSprite->setVisible(_heldFood && !_heldPlate);
  if (_heldFood && !_heldPlate) {
    _heldItemSprite->setTexture(kitchen::foodImagePath(*_heldFood));
  }
}

void Player::refreshHeldItemView() { refreshHeldItemDisplay(); }

// ================================
// 状态提示
// ================================

void Player::setInteractionLabelText(const std::string &message) {
  if (_interactionLabel == nullptr) {
    return;
  }

  _interactionLabel->setString(message);
  _interactionLabel->setTextColor(Color4B::BLACK);
  _interactionLabel->setPositionY(!_dirty.empty() ? 50.0f + 5.0f*_dirty.size() : _heldPlate ? 50.0f : 40.0f);

  // Keep the text large, but shrink long messages to a reasonable width.
  const Size textSize = _interactionLabel->getContentSize();
  const float maxWidth = 100.0f;
  float labelScale = 1.0f;
  if (textSize.width > maxWidth && textSize.width > 0.0f) {
    labelScale = maxWidth / textSize.width;
  }
  _interactionLabel->setScale(labelScale);
}

void Player::showInteractionMessage(const std::string &message) {
  if (_interactionLabel == nullptr) {
    return;
  }

  setInteractionLabelText(message);

  // Keep the round-finished message; reset other interaction messages after 1.8s.
  unschedule("interaction-message-reset");
  if (message == "Round Finished!") {
    return;
  }

  scheduleOnce([this](float) {
    if (_interactionLabel == nullptr) {
      return;
    }

    std::string normalStatus = _dirty.empty() ? "Empty Hands" : "Dirty plates";
    if (_heldFood != nullptr) {
      normalStatus = "Holding Food";
    } else if (_heldPlate != nullptr) {
      normalStatus = _heldPlate->dirty() ? "Dirty plate" : "Holding Plate";
    }
    setInteractionLabelText(normalStatus);
  }, 1.8f, "interaction-message-reset");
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

  if (!_gameScene->hasRoundStarted() || _gameScene->isGamePaused()) {
    return;
  }

  _gameScene->interactPlayer(*this);
}
