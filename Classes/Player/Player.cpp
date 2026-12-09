#include "Map/KitchenMap.h"
#include "Player.h"
#include <cmath>

USING_NS_CC;

// ================================
// 初始化玩家
// ================================
bool Player::init() {
  if (!Sprite::initWithFile("Characters/Baker.png", Rect(0, 0, 32, 32))) {
    return false;
  }

  setScale(1.5f);

  // 设置锚点
  setAnchorPoint(Vec2(0.5f, 0.5f));

  // 创建键盘监听器
  auto listener = EventListenerKeyboard::create();

  // 按下键盘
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

    default:
      break;
    }
  };

  // 松开键盘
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

  // 注册监听器
  _eventDispatcher->addEventListenerWithSceneGraphPriority(listener, this);

  // 开启每帧更新
  scheduleUpdate();

  return true;
}

// ================================
// 播放行走动画
// ================================
void Player::playWalkAnimation(Facing facing) {
  // 如果方向没变且正在移动，不重新创建动画
  if (_isMoving && _facing == facing) {
    return;
  }

  _facing = facing;
  _isMoving = true;

  // 停止旧动画
  if (_currentAction != nullptr) {
    stopAction(_currentAction);
    _currentAction = nullptr;
  }

  // 根据朝向选择图片所在行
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

  // 创建动画帧
  Vector<SpriteFrame *> frames;

  for (int i = 0; i < 6; i++) {
    auto frame = SpriteFrame::createWithTexture(
        getTexture(), Rect(static_cast<float>(i * 32), static_cast<float>(rowY),
                           32.0f, 32.0f));

    if (frame != nullptr) {
      frames.pushBack(frame);
    }
  }

  // 创建动画
  auto animation = Animation::createWithSpriteFrames(frames, 0.12f);

  auto animate = Animate::create(animation);

  // 循环播放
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

  // 停止行走动画
  if (_currentAction != nullptr) {
    stopAction(_currentAction);
    _currentAction = nullptr;
  }

  // 根据最后朝向确定站立帧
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

  // 显示对应方向的第一帧
  setTextureRect(Rect(0.0f, static_cast<float>(rowY), 32.0f, 32.0f));
}

// ================================
// 每帧更新玩家位置
// ================================
void Player::update(float dt) {
  Vec2 direction = Vec2::ZERO;

  // 获取移动方向
  if (_moveUp)
    direction.y += 1.0f;

  if (_moveDown)
    direction.y -= 1.0f;

  if (_moveLeft)
    direction.x -= 1.0f;

  if (_moveRight)
    direction.x += 1.0f;

  // 没有移动输入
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

  // 播放对应方向动画
  playWalkAnimation(newFacing);

 // Limit unusually large frame intervals
  float safeDt = dt > 0.05f ? 0.05f : dt;

  Vec2 movement = direction * _moveSpeed * safeDt;

  if (_kitchenMap == nullptr) {
    setPosition(getPosition() + movement);
    return;
  }

  Vec2 position = getPosition();

  // Horizontal collision
  Vec2 nextX(position.x + movement.x, position.y);

  if (_kitchenMap->canOccupy(nextX, _collisionHalfWidth,
                             _collisionHalfHeight)) {
    position.x = nextX.x;
  }

  // Vertical collision
  Vec2 nextY(position.x, position.y + movement.y);

  if (_kitchenMap->canOccupy(nextY, _collisionHalfWidth,
                             _collisionHalfHeight)) {
    position.y = nextY.y;
  }

  setPosition(position);
}
void Player::setKitchenMap(KitchenMap *map) { _kitchenMap = map; }