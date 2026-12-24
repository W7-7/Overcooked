#include "Kitchen/FireArt.h"

#include "Player.h"

#include "Map/KitchenMap.h"
#include "Scenes/GameScene.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <utility>

USING_NS_CC;

//初始化玩家
bool Player::init() {
    //每行有6帧，四个方向共用一张角色图
    auto baker = gameart::load("Characters/Baker.png", 192, 128);
    if (!baker || !Sprite::initWithTexture(baker, Rect(0, 0, 32, 32))) {
        cocos2d::ccMessageBox("Cannot load Resources/Characters/Baker.png. Please restore the file.",
                            "Player initialization failed");
        return false;
    }

    setScale(1.5f);
    setAnchorPoint(Vec2(0.5f, 0.5f));

    //头顶提示使用黑字，不加底色
    interactionLabel_ = Label::createWithSystemFont("Empty Hands", "Arial", 14);
    if (interactionLabel_ != nullptr) {
        interactionLabel_->setAnchorPoint(Vec2(0.5f, 0.5f));
        interactionLabel_->setPosition(Vec2(0, 40));
        interactionLabel_->setTextColor(Color4B::BLACK);
        interactionLabel_->setScale(1.0f);
        addChild(interactionLabel_, 10);
    }

    heldItemSprite_ = Sprite::create();

    if (heldItemSprite_ != nullptr) {
        heldItemSprite_->setPosition(Vec2(0, 25));
        heldItemSprite_->setScale(1.5f);
        heldItemSprite_->setVisible(false);
        addChild(heldItemSprite_, 20);
    }

    heldPlateView_ = kitchen::PlateView::create();
    if (!heldPlateView_) {
        return false;
    }
    heldPlateView_->setPosition(Vec2(-5, 25));
    heldPlateView_->setScale(1.2f / getScale());
    addChild(heldPlateView_, 20);
    boxView_ = kitchen::BoxView::create();
    boxView_->setPosition(heldPlateView_->getPosition());
    boxView_->setScale(1.15f / getScale());
    addChild(boxView_, 20);

    //每个角色只响应自己这一组按键
    auto listener = EventListenerKeyboard::create();
    listener->onKeyPressed = [this](EventKeyboard::KeyCode keyCode, Event*) {
        if (gameScene_ == nullptr || !gameScene_->hasRoundStarted() ||
            gameScene_->isRoundFinished() || gameScene_->isGamePaused()) {
            return;
        }
        if (acceptsMovementKey(keyCode)) {
            movementKeys_.insert(keyCode);
        } else if (isInteractionKey(keyCode) && !interactionPressed_) {
            interactionPressed_ = true;
            handleInteraction();
        } else if (isTransferKey(keyCode) && !transferPressed_) {
            transferPressed_ = true;
            if (gameScene_) {
                gameScene_->transferPlayerItem(*this);
            }
        }
    };

    listener->onKeyReleased = [this](EventKeyboard::KeyCode keyCode, Event*) {
        //暂停或等待开局时也要处理松键，防止恢复后继续移动
        if (acceptsMovementKey(keyCode)) {
            movementKeys_.erase(keyCode);
        }
        if (isInteractionKey(keyCode)) {
            interactionPressed_ = false;
        }
        if (isTransferKey(keyCode)) {
            transferPressed_ = false;
        }
    };
    _eventDispatcher->addEventListenerWithSceneGraphPriority(listener, this);

    //场景先更新两名玩家，再统一推进工位时间
    return true;
}

void Player::configurePlayer(int playerId, bool twoPlayers) {
    playerId_ = playerId;
    twoPlayers_ = twoPlayers;
    resetMovementState();
    if (!playerIdLabel_) {
        playerIdLabel_ = Label::createWithSystemFont("", "Arial", 13);
        if (playerIdLabel_) {
            playerIdLabel_->enableOutline(Color4B::WHITE, 1);
            addChild(playerIdLabel_, 11);
        }
    }
    if (playerIdLabel_) {
        playerIdLabel_->setString(playerId_ == 1 ? "P1" : "P2");
        playerIdLabel_->setTextColor(playerId_ == 1 ? Color4B(30, 100, 220, 255)
                                                    : Color4B(205, 45, 45, 255));
        playerIdLabel_->setVisible(twoPlayers);
        refreshPlayerIdPosition();
    }
}

void Player::refreshPlayerIdPosition() {
    if (playerIdLabel_ && interactionLabel_) {
        playerIdLabel_->setPosition(interactionLabel_->getPosition() +
                                    Vec2(0, interactionLabel_->getContentSize().height *
                                                    interactionLabel_->getScaleY() * 0.5f +
                                                9.0f));
    }
}

bool Player::acceptsMovementKey(KeyCode key) const {
    const bool wasd = key == KeyCode::KEY_W || key == KeyCode::KEY_A || key == KeyCode::KEY_S ||
                      key == KeyCode::KEY_D;
    const bool arrows = key == KeyCode::KEY_UP_ARROW || key == KeyCode::KEY_DOWN_ARROW ||
                        key == KeyCode::KEY_LEFT_ARROW || key == KeyCode::KEY_RIGHT_ARROW;
    if (!twoPlayers_) {
        return wasd || arrows;
    }
    return playerId_ == 1 ? wasd : arrows;
}

bool Player::isInteractionKey(KeyCode key) const {
    return key == (playerId_ == 2 && twoPlayers_ ? KeyCode::KEY_K : KeyCode::KEY_E);
}

bool Player::isTransferKey(KeyCode key) const {
    if (!twoPlayers_) {
        return false;
    }
    return key == (playerId_ == 1 ? KeyCode::KEY_Q : KeyCode::KEY_L);
}

//行走动画
void Player::playWalkAnimation(Facing facing) {
    if (isMoving_ && facing_ == facing) {
        return;
    }

    facing_ = facing;
    isMoving_ = true;

    if (currentAction_ != nullptr) {
        stopAction(currentAction_);
        currentAction_ = nullptr;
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

    Vector<SpriteFrame*> frames;

    for (int i = 0; i < 6; ++i) {
        auto frame = SpriteFrame::createWithTexture(
            getTexture(), Rect(static_cast<float>(i * 32), static_cast<float>(rowY), 32.0f, 32.0f));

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

    currentAction_ = runAction(repeat);
}

//站立动画
void Player::playIdleAnimation() {
    if (!isMoving_) {
        return;
    }

    isMoving_ = false;

    if (currentAction_ != nullptr) {
        stopAction(currentAction_);
        currentAction_ = nullptr;
    }

    int rowY = 0;

    switch (facing_) {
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

//玩家移动与碰撞
void Player::update(float dt) {
    if (gameScene_ != nullptr && (!gameScene_->hasRoundStarted() || gameScene_->isGamePaused() ||
                                  gameScene_->isRoundFinished())) {
        resetMovementState();
        return;
    }

    const auto down = [this](KeyCode a, KeyCode b) {
        return movementKeys_.count(a) || movementKeys_.count(b);
    };
    Vec2 direction(static_cast<float>(down(KeyCode::KEY_D, KeyCode::KEY_RIGHT_ARROW)) -
                       static_cast<float>(down(KeyCode::KEY_A, KeyCode::KEY_LEFT_ARROW)),
                   static_cast<float>(down(KeyCode::KEY_W, KeyCode::KEY_UP_ARROW)) -
                       static_cast<float>(down(KeyCode::KEY_S, KeyCode::KEY_DOWN_ARROW)));

    if (direction.isZero()) {
        playIdleAnimation();
        return;
    }

    direction.normalize();

    Facing newFacing = facing_;

    if (std::abs(direction.x) > std::abs(direction.y)) {
        newFacing = direction.x > 0 ? Facing::Right : Facing::Left;
    } else {
        newFacing = direction.y > 0 ? Facing::Up : Facing::Down;
    }

    playWalkAnimation(newFacing);

    const float safeDt = dt < 0.0f ? 0.0f : (dt > 0.05f ? 0.05f : dt);
    const Vec2 movement = direction * moveSpeed_ * safeDt;
    Vec2 position = getPosition();

    //分轴小步移动，碰到障碍时仍能沿边缘走
    //走路动画跟随按键，被挡住时也继续播放
    const auto canOccupy = [this](const Vec2& next) {
        if (kitchenMap_ &&
            !kitchenMap_->canOccupy(next, collisionHalfWidth_, collisionHalfHeight_)) {
            return false;
        }
        return !gameScene_ || gameScene_->canPlayerOccupy(*this, next);
    };
    const auto moveAxis = [&](float delta, bool horizontal) {
        if (delta == 0.0f) {
            return;
        }
        const int steps = static_cast<int>(std::ceil(std::abs(delta)));
        const float step = delta / steps;
        for (int i = 0; i < steps; ++i) {
            Vec2 next = position;
            if (horizontal) {
                next.x += step;
            } else {
                next.y += step;
            }
            if (!canOccupy(next)) {
                break;
            }
            position = next;
        }
    };
    moveAxis(movement.x, true);
    moveAxis(movement.y, false);
    setPosition(position);
}

//场景关联
void Player::setKitchenMap(KitchenMap* map) {
    kitchenMap_ = map;
}

void Player::setGameScene(GameScene* scene) {
    gameScene_ = scene;
}

void Player::resetMovementState() {
    movementKeys_.clear();
    interactionPressed_ = false;
    transferPressed_ = false;
    playIdleAnimation();
}

//手持物状态
bool Player::isHandsEmpty() const {
    return !hasExtinguisher_ && !box_ && !heldFood_ && !heldPlate_ && dirty_.empty();
}

bool Player::hasFood() const {
    return heldFood_ != nullptr;
}

bool Player::hasPlate() const {
    return heldPlate_ != nullptr;
}

bool Player::tryTakeFood(std::unique_ptr<kitchen::Food>& food) {
    if (!isHandsEmpty() || !food) {
        return false;
    }

    heldFood_ = std::move(food);
    refreshHeldItemDisplay();
    showInteractionMessage("Picked up Food!");

    return true;
}

bool Player::tryTakePlate(std::unique_ptr<kitchen::Plate>& plate) {
    if (!isHandsEmpty() || !plate) {
        return false;
    }

    heldPlate_ = std::move(plate);
    refreshHeldItemDisplay();
    showInteractionMessage("Picked up Plate!");

    return true;
}

std::unique_ptr<kitchen::Food> Player::takeHeldFood() {
    auto food = std::move(heldFood_);
    refreshHeldItemDisplay();
    return food;
}

std::unique_ptr<kitchen::Plate> Player::takeHeldPlate() {
    auto plate = std::move(heldPlate_);
    refreshHeldItemDisplay();
    return plate;
}

kitchen::Food* Player::getHeldFood() const {
    return heldFood_.get();
}

kitchen::Plate* Player::getHeldPlate() const {
    return heldPlate_.get();
}

//返回手持物智能指针引用
std::unique_ptr<kitchen::Food>& Player::heldFoodRef() {
    return heldFood_;
}

std::unique_ptr<kitchen::Plate>& Player::heldPlateRef() {
    return heldPlate_;
}

void Player::clearHeldItem() {
    setExtinguisher(false);
    heldFood_.reset();
    box_.reset();
    dirty_.clear();
    heldPlate_.reset();

    refreshHeldItemDisplay();
    showInteractionMessage("Empty Hands");
}

Player::Facing Player::getFacing() const {
    return facing_;
}

//手持物图片刷新
void Player::refreshHeldItemDisplay() {
    boxView_->refresh(box_.get());
    if (dirty_.empty()) {
        heldPlateView_->refresh(heldPlate_.get());
    } else {
        heldPlateView_->stack(static_cast<int>(dirty_.size()), true);
    }
    if (interactionLabel_) {
        interactionLabel_->setPositionY(!dirty_.empty()        ? 50.0f + 5.0f * dirty_.size()
                                        : (heldPlate_ || box_) ? 50.0f
                                                               : 40.0f);
    }
    refreshPlayerIdPosition();
    if (!heldItemSprite_) {
        return;
    }
    heldItemSprite_->setVisible(heldFood_ && !heldPlate_);
    if (heldFood_ && !heldPlate_) {
        heldItemSprite_->setTexture(kitchen::foodImagePath(*heldFood_));
    }
}

void Player::refreshHeldItemView() {
    refreshHeldItemDisplay();
}

bool Player::transferHeldItemTo(Player& receiver) {
    if (&receiver == this || !receiver.isHandsEmpty() || isHandsEmpty()) {
        return false;
    }

    //递物时转移原来的物品，避免复制餐盘
    if (hasExtinguisher_) {
        setExtinguisher(false);
        receiver.setExtinguisher(true);
    } else if (heldFood_) {
        receiver.heldFood_ = std::move(heldFood_);
    } else if (heldPlate_) {
        receiver.heldPlate_ = std::move(heldPlate_);
    } else if (box_) {
        receiver.box_ = std::move(box_);
    } else if (!dirty_.empty()) {
        kitchen::stackAll(receiver.dirty_, dirty_);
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
    if (!extinguisherIcon_) {
        return;
    }
    fireart::setFrame(extinguisherIcon_, spraying ? fireart::Tilt : fireart::Bottle);
    extinguisherIcon_->setFlippedX(spraying && getFacing() == Facing::Left);
}

void Player::setExtinguisher(bool held) {
    hasExtinguisher_ = held;
    if (held && !extinguisherIcon_) {
        extinguisherIcon_ = createExtinguisherIcon();
        if (extinguisherIcon_) {
            extinguisherIcon_->setPosition(Vec2(0, 25));
            addChild(extinguisherIcon_, 21);
        }
    }

    //每次拿起都从竖直姿势开始
    sprayPose(false);
    if (extinguisherIcon_) {
        extinguisherIcon_->setVisible(held);
    }
}

//状态提示
void Player::setInteractionLabelText(const std::string& message) {
    if (interactionLabel_ == nullptr) {
        return;
    }

    interactionLabel_->setString(message);
    interactionLabel_->setTextColor(Color4B::BLACK);
    interactionLabel_->setPositionY(!dirty_.empty()        ? 50.0f + 5.0f * dirty_.size()
                                    : (heldPlate_ || box_) ? 50.0f
                                                           : 40.0f);

    //提示过长时缩小字号
    const Size textSize = interactionLabel_->getContentSize();
    const float maxWidth = 100.0f;
    float labelScale = 1.0f;
    if (textSize.width > maxWidth && textSize.width > 0.0f) {
        labelScale = maxWidth / textSize.width;
    }
    interactionLabel_->setScale(labelScale);
    refreshPlayerIdPosition();
}

void Player::showInteractionMessage(const std::string& message) {
    if (interactionLabel_ == nullptr) {
        return;
    }

    setInteractionLabelText(message);

    //保留结算提示，其他交互提示在1.8秒后消失
    unschedule("interaction-message-reset");
    if (message == "Round Finished!") {
        return;
    }

    scheduleOnce(
        [this](float) {
            if (interactionLabel_ == nullptr) {
                return;
            }

            std::string normalStatus = hasExtinguisher_ ? "Extinguisher"
                                       : box_           ? "To go"
                                       : dirty_.empty() ? "Empty Hands"
                                                        : "Dirty plates";
            if (heldFood_ != nullptr) {
                normalStatus = "Holding Food";
            } else if (heldPlate_ != nullptr) {
                normalStatus = heldPlate_->dirty() ? "Dirty plate" : "Holding Plate";
            }
            setInteractionLabelText(normalStatus);
        },
        1.8f, "interaction-message-reset");
}

//两名玩家分别用 E 和 K 交互：统一交给 GameScene
void Player::handleInteraction() {
    if (gameScene_ != nullptr && gameScene_->isRoundFinished()) {
        showInteractionMessage("Round Finished!");
        return;
    }

    if (gameScene_ == nullptr) {
        showInteractionMessage("GameScene Not Ready!");
        return;
    }

    if (!gameScene_->hasRoundStarted() || gameScene_->isGamePaused()) {
        return;
    }

    gameScene_->interactPlayer(*this);
}
