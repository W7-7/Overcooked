
#ifndef __PLAYER_H__
#define __PLAYER_H__

#include "Kitchen/Food.h"
#include "Kitchen/BoxView.h"
#include "Kitchen/PlateView.h"
#include "cocos2d.h"

#include <memory>
#include <set>
#include <string>

class KitchenMap;
class GameScene;

class Player : public cocos2d::Sprite {
public:
  enum class Facing { Down, Left, Right, Up };

  CREATE_FUNC(Player);

  bool init() override;
  void update(float dt) override;

  // 地图和场景关联
  void setKitchenMap(KitchenMap *map);
  void setGameScene(GameScene *scene);
  void configurePlayer(int playerId, bool twoPlayers);
  int playerId() const { return _playerId; }
  float collisionHalfWidth() const { return _collisionHalfWidth; }
  float collisionHalfHeight() const { return _collisionHalfHeight; }

  // 手持物状态
  kitchen::Box& heldBox() { return _box; }
  kitchen::DirtyStack& dirtyStack() { return _dirty; }
  bool isHandsEmpty() const;

  //拿起和放下时更新手持状态，喷射时只切换姿势
  bool hasExtinguisher() const { return _hasExtinguisher; }
  void setExtinguisher(bool held);
  void sprayPose(bool spraying);
  static cocos2d::Sprite* createExtinguisherIcon();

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

  // 供 GameScene 和厨房设施直接操作
  std::unique_ptr<kitchen::Food> &heldFoodRef();
  std::unique_ptr<kitchen::Plate> &heldPlateRef();

  // 清空手持物
  void clearHeldItem();

  // 刷新手持物显示
  void refreshHeldItemView();
  bool transferHeldItemTo(Player& receiver);

  // Clear movement flags for pause/restart.
  void resetMovementState();

  // 显示交互提示
  void showInteractionMessage(const std::string &message);

  Facing getFacing() const;

private:
  // 移动状态
  using KeyCode = cocos2d::EventKeyboard::KeyCode;
  std::set<KeyCode> _movementKeys;
  int _playerId = 1;
  bool _twoPlayers = false;
  bool _interactionPressed = false;
  bool acceptsMovementKey(KeyCode key) const;
  bool isInteractionKey(KeyCode key) const;
  bool isTransferKey(KeyCode key) const;
  bool _transferPressed = false;
  cocos2d::Label *_playerIdLabel = nullptr;
  void refreshPlayerIdPosition();

  float _moveSpeed = 180.0f;

  Facing _facing = Facing::Down;
  bool _isMoving = false;

  cocos2d::Action *_currentAction = nullptr;

  void playWalkAnimation(Facing facing);
  void playIdleAnimation();

  // 地图和场景
  KitchenMap *_kitchenMap = nullptr;
  GameScene *_gameScene = nullptr;

  float _collisionHalfWidth = 14.0f;
  float _collisionHalfHeight = 14.0f;

  // 手持物
  std::unique_ptr<kitchen::Food> _heldFood;
  kitchen::Box _box;
  kitchen::BoxView* _boxView = nullptr;
  kitchen::DirtyStack _dirty;
  std::unique_ptr<kitchen::Plate> _heldPlate;

  // E 键交互
  void handleInteraction();

  // 手持物底图
  cocos2d::Sprite *_heldItemSprite = nullptr;
  bool _hasExtinguisher = false;
  cocos2d::Sprite* _extinguisherIcon = nullptr;

  // 餐盘上的食材叠加图
  kitchen::PlateView *_heldPlateView = nullptr;

  // 根据手持物状态刷新图片
  void refreshHeldItemDisplay();

  // 状态提示
  // Interaction status text (no background).
  cocos2d::Label *_interactionLabel = nullptr;
  void setInteractionLabelText(const std::string &message);
  // 状态提示的半透明深色背景
};

#endif
