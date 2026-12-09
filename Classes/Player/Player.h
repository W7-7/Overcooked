
#ifndef __PLAYER_H__
#define __PLAYER_H__

#include "cocos2d.h"
class KitchenMap;

class Player : public cocos2d::Sprite {
public:
  // 玩家朝向
  enum class Facing { Down, Left, Right, Up };

  CREATE_FUNC(Player);

  virtual bool init() override;

  virtual void update(float dt) override;

  void setKitchenMap(KitchenMap *map);

private:
  // 键盘移动状态
  bool _moveUp = false;
  bool _moveDown = false;
  bool _moveLeft = false;
  bool _moveRight = false;

  // 移动速度
  float _moveSpeed = 180.0f;

  // 当前朝向
  Facing _facing = Facing::Down;

  // 是否正在移动
  bool _isMoving = false;

  // 当前动画
  cocos2d::Action *_currentAction = nullptr;

  // 播放行走动画
  void playWalkAnimation(Facing facing);

  // 播放站立动画
  void playIdleAnimation();
  KitchenMap *_kitchenMap = nullptr;

  float _collisionHalfWidth = 14.0f;

  float _collisionHalfHeight = 14.0f;
};

#endif
