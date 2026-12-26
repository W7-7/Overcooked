
#ifndef __PLAYER_H__
#define __PLAYER_H__

#include "Kitchen/Food.h"
#include "InteractionManager.h"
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
    using Facing = InteractionManager::Facing;

    CREATE_FUNC(Player);

    bool init() override;
    void update(float dt) override;

    //地图和场景关联
    void setKitchenMap(KitchenMap* map);
    void setGameScene(GameScene* scene);
    void configurePlayer(int playerId, bool twoPlayers);

    int playerId() const {
        return playerId_;
    }

    float collisionHalfWidth() const {
        return collisionHalfWidth_;
    }

    float collisionHalfHeight() const {
        return collisionHalfHeight_;
    }

    //手持物状态
    kitchen::Box& heldBox() {
        return box_;
    }

    kitchen::DirtyStack& dirtyStack() {
        return dirty_;
    }

    bool isHandsEmpty() const;

    //拿起和放下时更新手持状态，喷射时只切换姿势
    bool hasExtinguisher() const {
        return hasExtinguisher_;
    }

    void setExtinguisher(bool held);
    void sprayPose(bool spraying);
    static cocos2d::Sprite* createExtinguisherIcon();

    bool hasFood() const;
    bool hasPlate() const;

    //拿取物品
    bool tryTakeFood(std::unique_ptr<kitchen::Food>& food);
    bool tryTakePlate(std::unique_ptr<kitchen::Plate>& plate);

    //转移手持物所有权
    std::unique_ptr<kitchen::Food> takeHeldFood();
    std::unique_ptr<kitchen::Plate> takeHeldPlate();

    //读取手持物
    kitchen::Food* getHeldFood() const;
    kitchen::Plate* getHeldPlate() const;

    //供 GameScene 和厨房设施直接操作
    std::unique_ptr<kitchen::Food>& heldFoodRef();
    std::unique_ptr<kitchen::Plate>& heldPlateRef();

    //清空手持物
    void clearHeldItem();

    //刷新手持物显示
    void refreshHeldItemView();
    bool transferHeldItemTo(Player& receiver);

    //暂停或重开时清空移动状态
    void resetMovementState();

    //显示交互提示
    void showInteractionMessage(const std::string& message);

    Facing getFacing() const;

private:
    //移动状态
    using KeyCode = cocos2d::EventKeyboard::KeyCode;
    std::set<KeyCode> movementKeys_;
    int playerId_ = 1;
    bool twoPlayers_ = false;
    bool interactionPressed_ = false;
    bool acceptsMovementKey(KeyCode key) const;
    bool isInteractionKey(KeyCode key) const;
    bool isTransferKey(KeyCode key) const;
    bool transferPressed_ = false;
    cocos2d::Label* playerIdLabel_ = nullptr;
    void refreshPlayerIdPosition();

    float moveSpeed_ = 180.0f;

    Facing facing_ = Facing::Down;
    bool isMoving_ = false;

    cocos2d::Action* currentAction_ = nullptr;

    void playWalkAnimation(Facing facing);
    void playIdleAnimation();

    //地图和场景
    KitchenMap* kitchenMap_ = nullptr;
    GameScene* gameScene_ = nullptr;

    float collisionHalfWidth_ = 14.0f;
    float collisionHalfHeight_ = 14.0f;

    //手持物
    std::unique_ptr<kitchen::Food> heldFood_;
    kitchen::Box box_;
    kitchen::BoxView* boxView_ = nullptr;
    kitchen::DirtyStack dirty_;
    std::unique_ptr<kitchen::Plate> heldPlate_;

    //两名玩家分别用 E 和 K 交互
    void handleInteraction();

    //手持物底图
    cocos2d::Sprite* heldItemSprite_ = nullptr;
    bool hasExtinguisher_ = false;
    cocos2d::Sprite* extinguisherIcon_ = nullptr;

    //餐盘上的食材叠加图
    kitchen::PlateView* heldPlateView_ = nullptr;

    //根据手持物状态刷新图片
    void refreshHeldItemDisplay();

    //状态提示
    cocos2d::Label* interactionLabel_ = nullptr;
    void setInteractionLabelText(const std::string& message);
};

#endif
