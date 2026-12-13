
#ifndef __PLAYER_H__
#define __PLAYER_H__

#include "Ingredient/Food.h"
#include "Ingredient/Plate.h"
#include "cocos2d.h"
#include <memory>

class KitchenMap;

class Player : public cocos2d::Sprite {
public:
  enum class Facing { Down, Left, Right, Up };

  CREATE_FUNC(Player);

  virtual bool init() override;
  virtual void update(float dt) override;

  void setKitchenMap(KitchenMap *map);

  // 手持物状态
  bool isHandsEmpty() const;
  bool hasFood() const;
  bool hasPlate() const;

  // 拿取物品
  bool tryTakeFood(std::unique_ptr<kitchen::Food> &food);
  bool tryTakePlate(std::unique_ptr<kitchen::Plate> &plate);

  // 转移手持物所有权
  std::unique_ptr<kitchen::Food> takeHeldFood();
  std::unique_ptr<kitchen::Plate> takeHeldPlate();

  // 读取手持物
  kitchen::Food *getHeldFood() const;
  kitchen::Plate *getHeldPlate() const;

  // 清空手持物
  void clearHeldItem();

  // 供切配台、灶台等外部模块调用
  void refreshHeldItemView();

  Facing getFacing() const;

private:
  // 移动状态
  bool _moveUp = false;
  bool _moveDown = false;
  bool _moveLeft = false;
  bool _moveRight = false;

  float _moveSpeed = 180.0f;

  Facing _facing = Facing::Down;
  bool _isMoving = false;

  cocos2d::Action *_currentAction = nullptr;

  void playWalkAnimation(Facing facing);
  void playIdleAnimation();

  // 地图与碰撞
  KitchenMap *_kitchenMap = nullptr;

  float _collisionHalfWidth = 14.0f;
  float _collisionHalfHeight = 14.0f;

  // 手持物数据
  std::unique_ptr<kitchen::Food> _heldFood;
  std::unique_ptr<kitchen::Plate> _heldPlate;

  // 交互
  void handleInteraction();

  // 手持物图片
  cocos2d::Sprite *_heldItemSprite = nullptr;

  // 根据手持物状态刷新图片
  void refreshHeldItemDisplay();

  // 状态文字
  cocos2d::Label *_interactionLabel = nullptr;
};

#endif
