#include "Kitchen/FireArt.h"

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
  _boxView = kitchen::BoxView::create();
  _boxView->setPosition(_heldPlateView->getPosition());
  _boxView->setScale(1.15f / getScale());
  addChild(_boxView,20);

  // Each listener accepts only this player's own keys.
  auto listener = EventListenerKeyboard::create();
  listener->onKeyPressed = [this](EventKeyboard::KeyCode keyCode, Event *) {
    if (_gameScene == nullptr || !_gameScene->hasRoundStarted() ||
        _gameScene->isRoundFinished() || _gameScene->isGamePaused()) {
      return;
    }
    if (acceptsMovementKey(keyCode)) {
      _movementKeys.insert(keyCode);
    } else if (isInteractionKey(keyCode) && !_interactionPressed) {
      _interactionPressed = true;
      handleInteraction();
    } else if (isTransferKey(keyCode) && !_transferPressed) {
      _transferPressed = true;
      if (_gameScene) _gameScene->transferPlayerItem(*this);
    }
  };

  listener->onKeyReleased = [this](EventKeyboard::KeyCode keyCode, Event *) {
    // Release must also work while paused or waiting for Enter.
    if (acceptsMovementKey(keyCode)) _movementKeys.erase(keyCode);
    if (isInteractionKey(keyCode)) _interactionPressed = false;
    if (isTransferKey(keyCode)) _transferPressed = false;
  };
  _eventDispatcher->addEventListenerWithSceneGraphPriority(listener, this);

  // GameScene drives each player exactly once before advancing the kitchen.
  return true;
}

void Player::configurePlayer(int playerId, bool twoPlayers) {
  _playerId = playerId;
  _twoPlayers = twoPlayers;
  resetMovementState();
  if (!_playerIdLabel) {
    _playerIdLabel = Label::createWithSystemFont("", "Arial", 13);
    if (_playerIdLabel) {
      _playerIdLabel->enableOutline(Color4B::WHITE, 1);
      addChild(_playerIdLabel, 11);
    }
  }
  if (_playerIdLabel) {
    _playerIdLabel->setString(_playerId == 1 ? "P1" : "P2");
    _playerIdLabel->setTextColor(_playerId == 1
        ? Color4B(30, 100, 220, 255) : Color4B(205, 45, 45, 255));
    _playerIdLabel->setVisible(twoPlayers);
    refreshPlayerIdPosition();
  }
}

void Player::refreshPlayerIdPosition() {
  if (_playerIdLabel && _interactionLabel) {
    _playerIdLabel->setPosition(_interactionLabel->getPosition() +
        Vec2(0, _interactionLabel->getContentSize().height *
                    _interactionLabel->getScaleY() * 0.5f + 9.0f));
  }
}

bool Player::acceptsMovementKey(KeyCode key) const {
  const bool wasd = key == KeyCode::KEY_W || key == KeyCode::KEY_A ||
                    key == KeyCode::KEY_S || key == KeyCode::KEY_D;
  const bool arrows = key == KeyCode::KEY_UP_ARROW ||
                      key == KeyCode::KEY_DOWN_ARROW ||
                      key == KeyCode::KEY_LEFT_ARROW ||
                      key == KeyCode::KEY_RIGHT_ARROW;
  if (!_twoPlayers) return wasd || arrows;
  return _playerId == 1 ? wasd : arrows;
}

bool Player::isInteractionKey(KeyCode key) const {
  return key == (_playerId == 2 && _twoPlayers ? KeyCode::KEY_K : KeyCode::KEY_E);
}

bool Player::isTransferKey(KeyCode key) const {
  if (!_twoPlayers) return false;
  return key == (_playerId == 1 ? KeyCode::KEY_Q : KeyCode::KEY_L);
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
      (!_gameScene->hasRoundStarted() || _gameScene->isGamePaused() ||
       _gameScene->isRoundFinished())) {
    resetMovementState();
    return;
  }

  const auto down = [this](KeyCode a, KeyCode b) {
    return _movementKeys.count(a) || _movementKeys.count(b);
  };
  Vec2 direction(
      float(down(KeyCode::KEY_D, KeyCode::KEY_RIGHT_ARROW)) -
      float(down(KeyCode::KEY_A, KeyCode::KEY_LEFT_ARROW)),
      float(down(KeyCode::KEY_W, KeyCode::KEY_UP_ARROW)) -
      float(down(KeyCode::KEY_S, KeyCode::KEY_DOWN_ARROW)));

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

  const float safeDt = dt < 0.0f ? 0.0f : (dt > 0.05f ? 0.05f : dt);
  const Vec2 movement = direction * _moveSpeed * safeDt;
  Vec2 position = getPosition();

  // Small axis-separated steps prevent crossing the other collision box,
  // while leaving the unblocked axis free for sliding along an edge.
  // Walk animation follows input, not the displacement achieved.
  const auto canOccupy = [this](const Vec2 &next) {
    if (_kitchenMap && !_kitchenMap->canOccupy(
            next, _collisionHalfWidth, _collisionHalfHeight)) return false;
    return !_gameScene || _gameScene->canPlayerOccupy(*this, next);
  };
  const auto moveAxis = [&](float delta, bool horizontal) {
    if (delta == 0.0f) return;
    const int steps = static_cast<int>(std::ceil(std::abs(delta)));
    const float step = delta / steps;
    for (int i = 0; i < steps; ++i) {
      Vec2 next = position;
      if (horizontal) next.x += step;
      else next.y += step;
      if (!canOccupy(next)) break;
      position = next;
    }
  };
  moveAxis(movement.x, true);
  moveAxis(movement.y, false);
  setPosition(position);
}

// ================================
// 场景关联
// ================================
void Player::setKitchenMap(KitchenMap *map) { _kitchenMap = map; }

void Player::setGameScene(GameScene *scene) { _gameScene = scene; }

void Player::resetMovementState() {
  _movementKeys.clear();
  _interactionPressed = false;
  _transferPressed = false;
  playIdleAnimation();
}

// ================================
// 手持物状态
// ================================
bool Player::isHandsEmpty() const { return !_hasExtinguisher && !_box && !_heldFood && !_heldPlate && _dirty.empty(); }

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
  setExtinguisher(false);
  _heldFood.reset();
  _box.reset();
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
  _boxView->refresh(_box.get());
  if (_dirty.empty()) _heldPlateView->refresh(_heldPlate.get());
  else _heldPlateView->stack(int(_dirty.size()), true);
  if (_interactionLabel) _interactionLabel->setPositionY(!_dirty.empty() ? 50.0f + 5.0f*_dirty.size() : (_heldPlate || _box) ? 50.0f : 40.0f);
  refreshPlayerIdPosition();
  if (!_heldItemSprite) return;
  _heldItemSprite->setVisible(_heldFood && !_heldPlate);
  if (_heldFood && !_heldPlate) {
    _heldItemSprite->setTexture(kitchen::foodImagePath(*_heldFood));
  }
}

void Player::refreshHeldItemView() { refreshHeldItemDisplay(); }

bool Player::transferHeldItemTo(Player& receiver) {
  if (&receiver == this || !receiver.isHandsEmpty() || isHandsEmpty()) {
    return false;
  }

  // Transfer ownership; never clone an item.
  if (_hasExtinguisher) {
    setExtinguisher(false);
    receiver.setExtinguisher(true);
  } else if (_heldFood) {
    receiver._heldFood = std::move(_heldFood);
  } else if (_heldPlate) {
    receiver._heldPlate = std::move(_heldPlate);
  } else if (_box) {
    receiver._box = std::move(_box);
  } else if (!_dirty.empty()) {
    kitchen::stackAll(receiver._dirty, _dirty);
  } else {
    return false;
  }

  refreshHeldItemDisplay();
  receiver.refreshHeldItemDisplay();
  showInteractionMessage("Item passed!");
  receiver.showInteractionMessage("Item received!");
  return true;
}

Sprite* Player::createExtinguisherIcon() {
  return fireart::make(fireart::Bottle, .096f);
}

//喷射时换成倾斜的瓶子，朝左时把喷嘴翻到左边
void Player::sprayPose(bool spraying) {
  if (!_extinguisherIcon)
    return;
  _extinguisherIcon->setTextureRect(fireart::region(spraying ? fireart::Tilt : fireart::Bottle));
  _extinguisherIcon->setFlippedX(spraying && getFacing() == Facing::Left);
}

void Player::setExtinguisher(bool held) {
  _hasExtinguisher = held;
  if (held && !_extinguisherIcon) {
    _extinguisherIcon = createExtinguisherIcon();
    if (_extinguisherIcon) {
      _extinguisherIcon->setPosition(Vec2(0, 25));
      addChild(_extinguisherIcon, 21);
    }
  }

  //每次拿起都从竖直姿势开始
  sprayPose(false);
  if (_extinguisherIcon)
    _extinguisherIcon->setVisible(held);
}

// ================================
// 状态提示
// ================================

void Player::setInteractionLabelText(const std::string &message) {
  if (_interactionLabel == nullptr) {
    return;
  }

  _interactionLabel->setString(message);
  _interactionLabel->setTextColor(Color4B::BLACK);
  _interactionLabel->setPositionY(!_dirty.empty() ? 50.0f + 5.0f*_dirty.size() : (_heldPlate || _box) ? 50.0f : 40.0f);

  // Keep the text large, but shrink long messages to a reasonable width.
  const Size textSize = _interactionLabel->getContentSize();
  const float maxWidth = 100.0f;
  float labelScale = 1.0f;
  if (textSize.width > maxWidth && textSize.width > 0.0f) {
    labelScale = maxWidth / textSize.width;
  }
  _interactionLabel->setScale(labelScale);
  refreshPlayerIdPosition();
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

    std::string normalStatus = _hasExtinguisher ? "Extinguisher" : _box ? "To go" : _dirty.empty() ? "Empty Hands" : "Dirty plates";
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
