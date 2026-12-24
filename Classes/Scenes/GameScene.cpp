#include "Kitchen/FireArt.h"

#include "GameScene.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <utility>
USING_NS_CC;

namespace {

    bool setSpriteImage(cocos2d::Sprite* sprite, const std::string& path) {
        if (sprite == nullptr || path.empty()) {
            return false;
        }

        auto texture = cocos2d::Director::getInstance()->getTextureCache()->addImage(path);

        if (texture == nullptr) {
            CCLOG("Cannot load image: %s", path.c_str());
            return false;
        }

        sprite->setTexture(texture);
        sprite->setTextureRect(
            cocos2d::Rect(0, 0, texture->getContentSize().width, texture->getContentSize().height));

        sprite->setVisible(true);

        return true;
    }

    //下方还有相连的柜台时，前面的台面会挡住这一格的柜门
    bool hideCabinet(const KitchenMap& map, int row, int col) {
        const std::string cabinets = "ABVCH";
        return cabinets.find(map.getTile(row, col)) != std::string::npos &&
               cabinets.find(map.getTile(row + 1, col)) != std::string::npos;
    }

    //操作台、切配台和灶台的上半张贴图是台面，下半张是柜门
    void showTopOnly(Sprite* sprite) {
        const auto size = sprite->getTexture()->getContentSize();
        sprite->setTextureRect(Rect(0, 0, size.width, size.height / 2));
    }

}  // namespace

//初始化场景
bool GameScene::init() {
    if (!Scene::init()) {
        return false;
    }

    auto visibleSize = Director::getInstance()->getVisibleSize();
    auto origin = Director::getInstance()->getVisibleOrigin();

    //背景
    auto background =
        LayerColor::create(Color4B(35, 40, 48, 255), visibleSize.width, visibleSize.height);

    background->setPosition(origin);
    addChild(background, -1);

    //世界容器
    world_ = Node::create();

    const float mapWidth = KitchenMap::kCols * KitchenMap::kTileSize;
    const float mapHeight = KitchenMap::kRows * KitchenMap::kTileSize;

    world_->setPosition(origin.x + (visibleSize.width - mapWidth) / 2,
                        origin.y + (visibleSize.height - mapHeight) / 2);

    addChild(world_, 0);

    //地图
    map_ = KitchenMap::create();

    if (map_ == nullptr) {
        return false;
    }

    map_->loadLevel(1);
    world_->addChild(map_, 0);

    //开局先创建一名玩家，按回车后按所选人数开始
    if (!rebuildPlayers()) {
        return false;
    }

    //关卡标题
    levelLabel_ = Label::createWithTTF("Level 1 - Beginner Kitchen", "fonts/arial.ttf", 28);

    if (levelLabel_) {
        levelLabel_->setPosition(origin.x + visibleSize.width / 2,
                                 origin.y + visibleSize.height - 45);

        addChild(levelLabel_, 20);
    }

    //操作说明
    controlsLabel_ = Label::createWithTTF(
        "WASD / Arrows: Move    E: Interact    Enter: Start    Space: Pause / Resume    R: Restart Level\n"
        "F1 / 7: Level 1    F2 / 8: Level 2    F3 / 9: Level 3",
        "fonts/arial.ttf", 14);
    if (controlsLabel_) {
        controlsLabel_->setAlignment(TextHAlignment::CENTER);
        controlsLabel_->setPosition(origin.x + visibleSize.width / 2, origin.y + 35);
        addChild(controlsLabel_, 20);
    }

    //暂停时在提示文字下铺一层半透明背景
    const Vec2 pauseCenter(origin.x + visibleSize.width / 2, origin.y + visibleSize.height / 2);
    pauseBackground_ = LayerColor::create(Color4B(0, 0, 0, 175), 380.0f, 132.0f);
    if (pauseBackground_) {
        pauseBackground_->setIgnoreAnchorPointForPosition(false);
        pauseBackground_->setAnchorPoint(Vec2(0.5f, 0.5f));
        pauseBackground_->setPosition(pauseCenter);
        pauseBackground_->setVisible(false);
        addChild(pauseBackground_, 999);
    }

    pauseLabel_ =
        Label::createWithSystemFont("\xE5\xB7\xB2\xE6\x9A\x82\xE5\x81\x9C", "Microsoft YaHei", 64);
    if (pauseLabel_) {
        pauseLabel_->setPosition(pauseCenter);
        pauseLabel_->setTextColor(Color4B::WHITE);
        pauseLabel_->enableOutline(Color4B::BLACK, 3);
        pauseLabel_->setVisible(false);
        addChild(pauseLabel_, 1000);
    }
    startBackground_ = LayerColor::create(Color4B(0, 0, 0, 175), 440.0f, 132.0f);
    if (startBackground_) {
        startBackground_->setIgnoreAnchorPointForPosition(false);
        startBackground_->setAnchorPoint(Vec2(0.5f, 0.5f));
        startBackground_->setPosition(pauseCenter);
        addChild(startBackground_, 999);
    }

    startLabel_ = Label::createWithSystemFont(u8"\u6309 Enter \u5F00\u59CB\u6E38\u620F",
                                              "Microsoft YaHei", 26);
    if (startLabel_) {
        startLabel_->setPosition(pauseCenter);
        startLabel_->setTextColor(Color4B::WHITE);
        addChild(startLabel_, 1000);
    }
    //订单信息
    orderLabel_ = Label::createWithTTF("", "fonts/arial.ttf", 18);

    if (orderLabel_) {
        orderLabel_->setPosition(origin.x + visibleSize.width / 2,
                                 origin.y + visibleSize.height - 93);

        addChild(orderLabel_, 20);
    }
    auto* scoreCard = Sprite::create("KitchenArt/UI/score_panel_tall.png");
    if (scoreCard) {
        auto* panel = Node::create();
        panel->setPosition(world_->getPositionX() + mapWidth + 12.0f,
                           world_->getPositionY() + mapHeight);
        addChild(panel, 20);

        const auto artSize = scoreCard->getContentSize();
        scoreCard->setAnchorPoint(Vec2(0.0f, 1.0f));
        scoreCard->setScaleX(200.0f / artSize.width);
        scoreCard->setScaleY(320.0f / artSize.height);
        panel->addChild(scoreCard);

        auto createStatLabel = [panel](float y) {
            auto* label = Label::createWithSystemFont("", "Arial", 18);
            label->setTextColor(Color4B(72, 36, 23, 255));
            label->setHorizontalAlignment(TextHAlignment::CENTER);
            label->setPosition(100.0f, y);
            panel->addChild(label, 1);
            return label;
        };

        currentScoreLabel_ = createStatLabel(-67.0f);

        scoreEffects_ = Node::create();
        panel->addChild(scoreEffects_, 3);

        targetScoreLabel_ = createStatLabel(-136.0f);
        orderStatsLabel_ = createStatLabel(-240.0f);
    }
    //初始化厨房设施
    rebuildStations();
    roundTimeBar_ = DrawNode::create();
    if (roundTimeBar_) {
        roundTimeBar_->setPosition(origin.x + visibleSize.width / 2.0f,
                                   origin.y + visibleSize.height - 72.0f);

        addChild(roundTimeBar_, 20);
    }
    //初始化订单
    resetOrders(map_->getCurrentLevel());

    setupKeyboard();

    //开启每帧更新
    scheduleUpdate();

    return true;
}

//初始化当前关卡的所有厨房设施
bool GameScene::rebuildPlayers() {
    if (!world_ || !map_) {
        return false;
    }

    //先创建新角色，加载失败就保留原场景并暂缓倒计时
    std::vector<Player*> nextPlayers;
    for (int id = 1; id <= playerCount_; ++id) {
        auto* player = Player::create();
        if (!player) {
            return false;
        }
        player->setKitchenMap(map_);
        player->setGameScene(this);
        player->configurePlayer(id, playerCount_ == 2);
        player->setPosition(map_->getSpawnPosition(id));
        nextPlayers.push_back(player);
    }
    for (auto* player : players_) {
        player->removeFromParent();
    }
    players_ = std::move(nextPlayers);
    for (auto* player : players_) {
        world_->addChild(player, 10);
    }
    return true;
}

Player* GameScene::findPlayer(int playerId) const {
    for (auto* player : players_) {
        if (player->playerId() == playerId) {
            return player;
        }
    }
    return nullptr;
}

//地上的灭火器以瓶身为中心，放下和走动时都按24×24判断
static Vec2 bottleCenter(const KitchenMap& map, int row, int col) {
    return map.tileToPosition(row, col);
}

static bool overlapsBottle(const Player& player, const Vec2& pos, const Vec2& bottlePos) {
    return std::abs(pos.x - bottlePos.x) < 12.f + player.collisionHalfWidth() &&
           std::abs(pos.y - bottlePos.y) < 12.f + player.collisionHalfHeight();
}

bool GameScene::transferPlayerItem(Player& sender) {
    if (playerCount_ != 2 || !hasRoundStarted() || gamePaused_ || roundFinished_ || !map_ ||
        players_.size() != 2) {
        return false;
    }

    if (findPlayer(sender.playerId()) != &sender) {
        return false;
    }
    Player* receiver = findPlayer(sender.playerId() == 1 ? 2 : 1);
    if (!receiver) {
        return false;
    }

    if (sender.isHandsEmpty()) {
        sender.showInteractionMessage("Nothing to pass");
        return false;
    }
    if (!receiver->isHandsEmpty()) {
        sender.showInteractionMessage("Other player hands full");
        return false;
    }

    const Vec2 from = sender.getPosition();
    const Vec2 to = receiver->getPosition();
    const Vec2 delta = to - from;
    const float distanceSquared = delta.lengthSquared();
    constexpr float kMaxPassDistance = 56.0f;
    if (distanceSquared > kMaxPassDistance * kMaxPassDistance) {
        sender.showInteractionMessage("Move closer to pass");
        return false;
    }

    //沿两人之间的连线检查障碍，防止隔墙或隔工位递物
    const float distance = std::sqrt(distanceSquared);
    const int samples = std::max(1, static_cast<int>(std::ceil(distance / 8.0f)));
    for (int i = 1; i < samples; ++i) {
        const float t = static_cast<float>(i) / samples;
        const Vec2 point = from + delta * t;
        if (!map_->canOccupy(point, 1.0f, 1.0f)) {
            sender.showInteractionMessage("Path blocked");
            return false;
        }
    }

    if (!sender.transferHeldItemTo(*receiver)) {
        sender.showInteractionMessage("Cannot pass item");
        return false;
    }
    return true;
}

bool GameScene::canPlayerOccupy(const Player& player, const Vec2& position) const {
    //只检查地上的灭火器，台上的沿用操作台碰撞范围
    if (looseBottle_ && map_->isWalkable(bottleRow_, bottleCol_) &&
        overlapsBottle(player, position, bottleCenter(*map_, bottleRow_, bottleCol_))) {
        return false;
    }

    for (auto* other : players_) {
        if (other == &player) {
            continue;
        }
        const Vec2 delta = position - other->getPosition();
        if (std::abs(delta.x) < player.collisionHalfWidth() + other->collisionHalfWidth() &&
            std::abs(delta.y) < player.collisionHalfHeight() + other->collisionHalfHeight()) {
            return false;
        }
    }
    return true;
}

void GameScene::stopAllPlayers() {
    for (auto* player : players_) {
        player->resetMovementState();
    }
}

void GameScene::resetPlayers() {
    stopAllPlayers();
    for (auto* player : players_) {
        player->clearHeldItem();
        player->setPosition(map_->getSpawnPosition(player->playerId()));
    }
}

void GameScene::rebuildStations() {
    if (looseBottle_) {
        looseBottle_->removeFromParent();
    }
    looseBottle_ = nullptr;
    bottleRow_ = bottleCol_ = -1;

    //清理旧图片
    for (auto& station : stations_) {
        if (station.boxView) {
            station.boxView->removeFromParent();
        }
        if (station.caption) {
            station.caption->removeFromParent();
        }
        if (station.smoke) {
            station.smoke->removeFromParent();
        }
        if (station.jet) {
            station.jet->removeFromParent();
        }
        if (station.fireIcon) {
            station.fireIcon->removeFromParent();
        }
        if (station.extinguisherIcon) {
            station.extinguisherIcon->removeFromParent();
        }
        if (station.progressBar) {
            station.progressBar->removeFromParent();
        }
        if (station.baseSprite) {
            station.baseSprite->removeFromParent();
        }

        if (station.itemSprite) {
            station.itemSprite->removeFromParent();
        }

        if (station.plateView) {
            station.plateView->removeFromParent();
        }
    }

    stations_.clear();
    plates_ = std::make_unique<kitchen::PlateCycle>(map_->getCurrentLevel() == 1 ? 4 : 5);

    for (int row = 0; row < KitchenMap::kRows; ++row) {
        for (int col = 0; col < KitchenMap::kCols; ++col) {
            const char tile = map_->getTile(row, col);

            StationSlot slot;

            slot.row = row;
            slot.col = col;
            slot.type = tile;

            if (tile == 'E') {
                slot.extinguisherIcon = fireart::make(fireart::Loaded, .33f);
                if (slot.extinguisherIcon) {
                    slot.extinguisherIcon->setAnchorPoint(Vec2(.5f, 0));
                    slot.extinguisherIcon->setPosition(map_->tileToPosition(row, col) -
                                                       Vec2(0, 32));
                    world_->addChild(slot.extinguisherIcon, 7);
                }
                stations_.push_back(std::move(slot));
                continue;
            }

            std::string basePath;
            std::string initialItemPath;

            //创建原有逻辑对象
            switch (tile) {
                case 'L':
                    slot.source =
                        std::make_unique<kitchen::IngredientSource>(kitchen::FoodType::Lettuce);

                    basePath = "KitchenArt/Stations/ingredient_crate_v2.png";
                    initialItemPath = "KitchenArt/Food/lettuce_raw.png";
                    break;

                case 'T':
                    slot.source =
                        std::make_unique<kitchen::IngredientSource>(kitchen::FoodType::Tomato);

                    basePath = "KitchenArt/Stations/ingredient_crate_v2.png";
                    initialItemPath = "KitchenArt/Food/tomato_raw.png";
                    break;

                case 'M':
                    slot.source =
                        std::make_unique<kitchen::IngredientSource>(kitchen::FoodType::Meat);

                    basePath = "KitchenArt/Stations/ingredient_crate_v2.png";
                    initialItemPath = "KitchenArt/Food/beef_raw.png";
                    break;

                case 'P':
                    basePath = "KitchenArt/Stations/rack_new.png";
                    break;

                case 'C':
                    slot.cutting = std::make_unique<kitchen::CuttingStation>();

                    basePath = "KitchenArt/Stations/cutting_board.png";
                    break;

                case 'H':
                    slot.stove = std::make_unique<kitchen::Stove>();

                    basePath = "KitchenArt/Stations/stove_off.png";
                    break;

                case 'K':
                    slot.packing = std::make_unique<kitchen::PackingStation>();
                    basePath = "KitchenArt/Stations/counter_single.png";
                    break;
                case 'X':
                    basePath = "KitchenArt/Stations/serving_pass.png";
                    break;
                case 'V':
                case 'B':
                case 'A': {
                    if (tile != 'V') {
                        slot.worktop = std::make_unique<kitchen::Worktop>();
                    }
                    auto counter = [](char c) {
                        return c == 'B' || c == 'A' || c == 'V';
                    };
                    const bool left = counter(map_->getTile(row, col - 1));
                    const bool right = counter(map_->getTile(row, col + 1));
                    const char* part =
                        left ? (right ? "middle" : "right") : (right ? "left" : "single");
                    basePath = std::string("KitchenArt/Stations/counter_") + part + ".png";
                    break;
                }

                case 'G':
                    slot.trash = std::make_unique<kitchen::TrashBin>();

                    basePath = "KitchenArt/Stations/trash_bin.png";
                    break;

                case 'W':
                    basePath = "KitchenArt/Stations/sink_new.png";
                    break;
                case 'D':
                    basePath = "KitchenArt/Stations/return_new.png";
                    break;
                case 'O':
                    basePath = "KitchenArt/Stations/serving_pass.png";
                    break;

                default:
                    continue;
            }

            const Vec2 center = map_->tileToPosition(row, col);

            //1. 设施底图
            //按贴图的可见部分对齐格子
            const bool topOnly = hideCabinet(*map_, row, col);
            slot.baseSprite = Sprite::create(basePath);
            if (slot.baseSprite) {
                if (topOnly) {
                    showTopOnly(slot.baseSprite);
                }
                if (tile == 'P') {
                    slot.baseSprite->setTextureRect(Rect(89, 94, 1077, 1093));
                }
                if (tile == 'W') {
                    slot.baseSprite->setTextureRect(Rect(166, 108, 922, 1078));
                }
                if (tile == 'D') {
                    slot.baseSprite->setTextureRect(Rect(110, 82, 1034, 1102));
                }
                const Size size = slot.baseSprite->getContentSize();

                //只缩放工位贴图，碰撞范围和人物大小保持不变
                slot.baseSprite->setScaleX(KitchenMap::kTileSize / size.width);
                slot.baseSprite->setScaleY(KitchenMap::kTileSize / size.height);

                slot.baseSprite->setAnchorPoint(Vec2(0.5f, 0.5f));

                slot.baseSprite->setPosition(center);

                world_->addChild(slot.baseSprite, 5);
                if (tile == 'K' || tile == 'X') {
                    const bool pack = tile == 'K';
                    auto icon = DrawNode::create();
                    auto rect = [icon](float x, float y, float w, float h, Color4B color) {
                        icon->drawSolidRect(Vec2(x, y), Vec2(x + w, y + h), Color4F(color));
                    };
                    const Color4B ink(59, 38, 47, 255), gold(254, 186, 86, 255),
                        paper(255, 230, 174, 255);
                    if (!pack) {
                        rect(25, 49, 14, 9, ink);
                        rect(28, 49, 8, 6, paper);
                    }
                    rect(16, 26, 32, 25, ink);
                    rect(19, 29, 26, 19, gold);
                    if (pack) {
                        rect(19, 29, 26, 8, {197, 111, 55, 255});
                        rect(29, 34, 6, 14, paper);
                    } else {
                        rect(23, 37, 15, 4, ink);
                        rect(34, 34, 5, 10, ink);
                        rect(39, 37, 3, 4, ink);
                    }
                    rect(4, 4, 56, 19, ink);
                    rect(5, 21, 54, 2, gold);
                    auto label =
                        Label::createWithTTF(pack ? "PACK" : "TO GO", "fonts/arial.ttf", 12);
                    label->setPosition(32, 13);
                    label->setTextColor(paper);
                    icon->addChild(label);
                    icon->setScaleX(size.width / 64.f);
                    icon->setScaleY(size.height / 64.f);
                    slot.baseSprite->addChild(icon);
                }

            } else {
                CCLOG("Cannot create station: %s", basePath.c_str());
            }

            //2. 创建台面物品图片
            slot.itemSprite = Sprite::create("KitchenArt/Items/plate.png");

            if (slot.itemSprite) {
                slot.itemSprite->setScale(2.0f);

                //只露出台面时，食材和餐盘都放在格子中间
                slot.itemSprite->setPosition(center + Vec2(0, topOnly ? 0 : 9));

                slot.itemSprite->setVisible(false);

                world_->addChild(slot.itemSprite, 6);
            }

            if (tile == 'W') {
                auto badge = Label::createWithTTF("", "fonts/arial.ttf", 13);
                badge->enableOutline(Color4B(25, 33, 48, 255), 2);
                badge->setPosition(center + Vec2(0, -17));
                world_->addChild(badge, 8);
                slot.caption = badge;
            }
            if (slot.worktop || slot.packing) {
                slot.boxView = kitchen::BoxView::create();
                slot.boxView->setPosition(center + Vec2(0, topOnly ? 0 : 14));
                world_->addChild(slot.boxView, 8);
            }
            if (slot.worktop || slot.packing || tile == 'P' || tile == 'D') {
                slot.plateView = kitchen::PlateView::create();
                if (slot.plateView) {
                    slot.plateView->setPosition(center + Vec2(0, topOnly ? 0 : 16));
                    world_->addChild(slot.plateView, 7);
                }
            }

            //保存设施
            if (slot.cutting || slot.stove || slot.packing || tile == 'W') {
                slot.progressBar = kitchen::StationProgressBar::create();
                if (slot.progressBar) {
                    slot.progressBar->setScale(3.0f);
                    slot.progressBar->setPosition(center + Vec2(0, 29));
                    world_->addChild(slot.progressBar, 12);
                }
            }

            if (slot.stove) {
                auto effect = [&](int frame, float scale, int z) {
                    auto icon = fireart::make(frame, scale);
                    if (icon) {
                        icon->setVisible(false);
                        world_->addChild(icon, z);
                    }
                    return icon;
                };

                //所有关卡都能冒烟，只有第二关会起火
                slot.smoke = effect(fireart::Light, .16f, 9);
                if (map_->getCurrentLevel() == 2) {
                    slot.fireIcon = effect(fireart::Flame, .21f, 11);
                    slot.jet = effect(fireart::Foam, .18f, 13);
                    if (slot.fireIcon) {
                        slot.fireIcon->setPosition(center + Vec2(0, 15));
                    }
                    if (slot.jet) {
                        slot.jet->setAnchorPoint(Vec2(0, .5f));
                    }
                }
            }
            stations_.push_back(std::move(slot));
        }
    }

    //初始化图片状态
    updateStationVisuals();

    CCLOG("Kitchen stations initialized: %d", static_cast<int>(stations_.size()));
}

void GameScene::updateStationVisuals() {
    using kitchen::HeatState;

    for (auto& station : stations_) {
        std::string basePath;
        std::string itemPath;
        if (station.stove) {
            auto& stove = *station.stove;
            const auto food = stove.food();
            const bool burning = stove.isOnFire();
            const bool burnt = food && food->heatState() == kitchen::HeatState::Burnt;
            const Vec2 center = map_->tileToPosition(station.row, station.col);

            if (station.progressBar) {
                station.progressBar->refresh(stove, map_->getCurrentLevel() == 2);
            }

            if (station.fireIcon) {
                station.fireIcon->setVisible(burning);
                if (burning) {
                    const int frame = static_cast<int>(station.effectTime * 8) % 4;
                    fireart::setFrame(station.fireIcon, fireart::Flame + frame);
                }
            }

            //烧焦前3秒冒浅烟，烧焦后改为浓烟
            if (auto smoke = station.smoke) {
                bool heavy = burnt && !stove.extinguished();
                bool light = food && !burnt && stove.elapsedSeconds() >= 12;
                smoke->setVisible(heavy || light || station.mist > 0);

                if (smoke->isVisible()) {
                    float phase = std::fmod(station.effectTime, 1.f);
                    smoke->setTextureRect(fireart::region((heavy ? fireart::Dark : fireart::Light) +
                                                          static_cast<int>(phase * 4)));
                    smoke->setScale(heavy ? .155f : .125f);
                    smoke->setPosition(center + Vec2(0, (burning ? 45.f : 23.f) + phase * 13));
                    smoke->setOpacity((heavy ? 215 : 175) * (1 - phase * .4f) *
                                      (station.mist > 0 ? station.mist : 1.f));
                }
            }

            //灭火后的第一秒先喷泡沫，再让残烟慢慢消散
            if (auto jet = station.jet) {
                jet->setVisible(station.mist > .56f);
                if (jet->isVisible()) {
                    jet->setTextureRect(fireart::region(
                        fireart::Foam + std::min(3, static_cast<int>((1 - station.mist) * 9))));
                    jet->setOpacity(std::min(255.f, (station.mist - .56f) * 2100));
                }
            }
        }
        if (station.type == 'P' && station.plateView) {
            station.plateView->stack(plates_->clean.available(), false);
        }
        if (station.type == 'D' && station.plateView) {
            station.plateView->stack(plates_->returns.returned(), true);
        }
        if (station.caption) {
            const std::string label =
                plates_->sink.waiting() ? std::to_string(plates_->sink.waiting()) : "";
            if (station.progressBar) {
                station.progressBar->refresh(plates_->sink);
            }
            if (station.caption->getString() != label) {
                station.caption->setString(label);
            }
        }

        //1. 三种食材箱
        if (station.type == 'L') {
            itemPath = "KitchenArt/Food/lettuce_raw.png";
        } else if (station.type == 'T') {
            itemPath = "KitchenArt/Food/tomato_raw.png";
        } else if (station.type == 'M') {
            itemPath = "KitchenArt/Food/beef_raw.png";
        }

        //2. 切菜板
        if (station.cutting) {
            const kitchen::Food* food = station.cutting->food();

            if (food != nullptr) {
                basePath = (food->isCut() || station.cutting->isCutting())
                               ? "KitchenArt/Stations/cutting_board_chop.png"
                               : "KitchenArt/Stations/cutting_board.png";

                itemPath = kitchen::foodImagePath(*food);

            } else {
                basePath = "KitchenArt/Stations/cutting_board.png";
            }
        }

        //3. 灶台
        if (station.stove) {
            const kitchen::Food* food = station.stove->food();

            if (food == nullptr) {
                basePath = "KitchenArt/Stations/stove_off.png";

            } else {
                const double elapsed = station.stove->elapsedSeconds();

                if (food->heatState() == HeatState::Burnt) {
                    //目前素材没有单独的烧焦灶台
                    basePath = "KitchenArt/Stations/stove_on_3.png";

                } else if (food->heatState() == HeatState::Cooked) {
                    basePath = "KitchenArt/Stations/stove_on_3.png";

                } else if (elapsed < 2.0) {
                    basePath = "KitchenArt/Stations/stove_on_1.png";

                } else if (elapsed < 4.0) {
                    basePath = "KitchenArt/Stations/stove_on_2.png";

                } else {
                    basePath = "KitchenArt/Stations/stove_on_3.png";
                }

                itemPath = kitchen::foodImagePath(*food);
            }
        }

        //4. 操作台和装配台
        if (station.boxView) {
            station.boxView->refresh(station.packing ? station.packing->ready()
                                                     : station.box.get());
        }
        if (station.packing) {
            if (station.plateView) {
                station.plateView->refresh(station.packing->plate());
            }
            if (station.progressBar) {
                station.progressBar->refresh(*station.packing);
            }
        }
        if (station.worktop) {
            if (station.plateView) {
                if (station.worktop->stacked()) {
                    station.plateView->stack(station.worktop->stacked(), true);
                } else {
                    station.plateView->refresh(station.worktop->plate());
                }
            }
            if (const auto* food = station.worktop->food()) {
                itemPath = kitchen::foodImagePath(*food);
            }
        }

        //5. 更新设施底图
        if (!basePath.empty() && station.baseSprite != nullptr &&
            station.currentBasePath != basePath) {
            if (setSpriteImage(station.baseSprite, basePath)) {
                //切菜或加热时会切换整张贴图，换完后仍然只显示台面
                if (hideCabinet(*map_, station.row, station.col)) {
                    showTopOnly(station.baseSprite);
                }
                station.currentBasePath = basePath;
            }
        }

        //6. 更新台面物品
        if (station.itemSprite != nullptr) {
            if (!itemPath.empty()) {
                if (station.currentItemPath != itemPath) {
                    if (setSpriteImage(station.itemSprite, itemPath)) {
                        station.currentItemPath = itemPath;
                    }
                }

                station.itemSprite->setVisible(true);

            } else {
                station.itemSprite->setVisible(false);

                station.currentItemPath.clear();
            }
        }
    }
}

//查找指定坐标的设施
GameScene::StationSlot* GameScene::findStation(int row, int col) {
    for (auto& station : stations_) {
        if (station.row == row && station.col == col) {
            return &station;
        }
    }

    return nullptr;
}

//处理两名玩家的工位交互
static void playerCell(const Player& player, int& playerRow, int& playerCol) {
    const Vec2 pos = player.getPosition();

    playerCol = static_cast<int>(std::floor(pos.x / KitchenMap::kTileSize));

    playerRow = KitchenMap::kRows - 1 - static_cast<int>(std::floor(pos.y / KitchenMap::kTileSize));
}

void GameScene::interactPlayer(Player& player) {
    if (!hasRoundStarted() || gamePaused_) {
        return;
    }
    //回合结束后禁止继续使用厨房设施或出餐。
    if (roundFinished_) {
        player.showInteractionMessage("Round Finished!");
        return;
    }

    if (!map_ || !plates_ || findPlayer(player.playerId()) != &player) {
        return;
    }
    const int playerId = player.playerId();

    //玩家坐标
    int playerRow, playerCol;
    playerCell(player, playerRow, playerCol);

    //面前格子
    int targetRow = playerRow;
    int targetCol = playerCol;

    switch (player.getFacing()) {
        case Player::Facing::Up:
            --targetRow;
            break;

        case Player::Facing::Down:
            ++targetRow;
            break;

        case Player::Facing::Left:
            --targetCol;
            break;

        case Player::Facing::Right:
            ++targetCol;
            break;
    }

    //走到瓶边时人物中心可能已经进了同一格，朝向瓶子仍然可以捡起
    if (looseBottle_ && playerRow == bottleRow_ && playerCol == bottleCol_) {
        const Vec2 delta = bottleCenter(*map_, playerRow, playerCol) - player.getPosition();
        const Vec2 facing(static_cast<float>(targetCol - playerCol),
                          static_cast<float>(playerRow - targetRow));
        if (delta.dot(facing) >= std::abs(delta.cross(facing))) {
            targetRow = playerRow;
            targetCol = playerCol;
        }
    }
    const char tile = map_->getTile(targetRow, targetCol);
    StationSlot* station = findStation(targetRow, targetCol);
    for (auto& slot : stations_) {
        if (!station || station == &slot) {
            continue;
        }

        if (slot.packing) {
            slot.packing->pause(playerId);
        }
        if (slot.cutting) {
            slot.cutting->pause(playerId);
        }
    }

    auto& heldFood = player.heldFoodRef();
    auto& heldPlate = player.heldPlateRef();
    if (station && tile != 'W') {
        plates_->sink.pause(playerId);
    }
    auto& stack = player.dirtyStack();
    auto& box = player.heldBox();
    auto report = [&](const char* text) {
        player.refreshHeldItemView();
        player.showInteractionMessage(text);
        updateStationVisuals();
    };
    //地上和台上的灭火器共用一份位置，捡走后才腾出这一格
    if (looseBottle_ && targetRow == bottleRow_ && targetCol == bottleCol_) {
        if (!player.isHandsEmpty()) {
            report("Empty your hands first");
            return;
        }

        looseBottle_->removeFromParent();
        looseBottle_ = nullptr;
        bottleRow_ = bottleCol_ = -1;
        player.setExtinguisher(true);
        report("Extinguisher picked up");
        return;
    }

    if (station && tile == 'E') {
        if (player.hasExtinguisher()) {
            player.setExtinguisher(false);
            if (station->extinguisherIcon) {
                fireart::setFrame(station->extinguisherIcon, fireart::Loaded);
            }
            report("Extinguisher returned");
        } else {
            //地上、台上和两名玩家手里共用一个灭火器
            bool available = !looseBottle_;
            for (const auto* other : players_) {
                if (other->hasExtinguisher()) {
                    available = false;
                }
            }
            if (!available) {
                report(looseBottle_ ? "Rack empty" : "Extinguisher in use");
            } else if (!player.isHandsEmpty()) {
                report("Empty your hands first");
            } else {
                player.setExtinguisher(true);
                if (station->extinguisherIcon) {
                    fireart::setFrame(station->extinguisherIcon, fireart::Rack);
                }
                report("Extinguisher picked up");
            }
        }
        return;
    }

    if (player.hasExtinguisher()) {
        if (station && station->stove && station->stove->tryExtinguish()) {
            station->mist = 1;
            station->spraying = playerId;
            player.sprayPose(true);

            //根据手持位置和灶台位置确定泡沫的方向和长度
            if (auto jet = station->jet) {
                Vec2 start = player.getPosition() + Vec2(0, 37);
                Vec2 delta = map_->tileToPosition(station->row, station->col) + Vec2(0, 12) - start;
                jet->setPosition(start);
                jet->setRotation(-CC_RADIANS_TO_DEGREES(delta.getAngle()));
                jet->setScaleX(delta.length() / 280.f);
                jet->setScaleY(.14f);
            }
            report("Fire extinguished");
        } else {
            const bool floor = map_->isWalkable(targetRow, targetCol);
            const auto* table = station ? station->worktop.get() : nullptr;
            if (!floor && !table) {
                report("Face an empty tile or counter");
                return;
            }
            if (table && (table->food() || table->plate() || table->stacked() || station->box)) {
                report("Counter occupied");
                return;
            }

            //放下前检查两名玩家的碰撞范围，避免把人卡住
            const auto bottlePos = bottleCenter(*map_, targetRow, targetCol);
            if (floor) {
                for (auto* other : players_) {
                    if (overlapsBottle(*other, other->getPosition(), bottlePos)) {
                        report("Tile occupied");
                        return;
                    }
                }
            }

            auto* bottle = fireart::make(fireart::Bottle, .15f);
            if (!bottle || looseBottle_) {
                report("Cannot place here");
                return;
            }

            looseBottle_ = bottle;
            bottleRow_ = targetRow;
            bottleCol_ = targetCol;

            if (floor) {
                bottle->setAnchorPoint(Vec2(.5f, .5f));
                bottle->setPosition(bottlePos);

                //阴影跟着瓶子一起移除
                auto* shadow = DrawNode::create();
                shadow->drawSolidCircle(Vec2::ZERO, 12.f, 0.f, 32, Color4F(.14f, .09f, .18f, .32f));
                shadow->setScale(1.f / bottle->getScale(), .38f / bottle->getScale());
                shadow->setPosition(bottle->getContentSize().width * .5f, 0);
                bottle->addChild(shadow, -1);
            } else {
                const float lift = hideCabinet(*map_, targetRow, targetCol) ? 0.f : 14.f;
                bottle->setPosition(map_->tileToPosition(targetRow, targetCol) + Vec2(0, lift));
            }

            world_->addChild(bottle, floor ? 4 : 8);
            player.setExtinguisher(false);
            report("Extinguisher placed");
        }
        return;
    }

    if (tile == 'X') {
        if (!box) {
            report("Pack at PACK first");
            return;
        }
        if (applyDelivery(orders_.submitPlate(box->contents, true))) {
            box.reset();
            report("To go served!");
        } else {
            report("No to-go order");
        }
        return;
    }
    if (station && station->worktop && (box || station->box)) {
        auto& top = *station->worktop;
        if (station->box && player.isHandsEmpty()) {
            box = std::move(station->box);
            report("Take to TO GO");
        } else if (box && !station->box && !top.food() && !top.plate() && !top.stacked()) {
            station->box = std::move(box);
            report("Box placed");
        } else {
            report("No space");
        }
        return;
    }
    if (box) {
        if (tile == 'G') {
            box.reset();
            report("Box discarded");
        } else {
            report("Use TO GO");
        }
        return;
    }
    if (station && station->packing) {
        auto& pack = *station->packing;
        if (pack.ready()) {
            if (player.isHandsEmpty() && pack.take(box)) {
                report("Take to TO GO");
            } else {
                report("Empty hands first");
            }
        } else if (pack.plate()) {
            if (pack.operatorId() == playerId) {
                report("Packing...");
            } else if (pack.operatorId()) {
                report("Pack station busy");
            } else if (pack.start(playerId, player.isHandsEmpty())) {
                report("Packing...");
            } else {
                report("Empty hands first");
            }
        } else if (pack.place(heldPlate)) {
            report(playerId == 1 ? "E: Start packing" : "K: Start packing");
        } else {
            report("Need plated dish");
        }
        return;
    }
    if (!stack.empty() && tile != 'D' && tile != 'W' && !(station && station->worktop)) {
        player.showInteractionMessage("Take to sink");
        return;
    }
    if (tile == 'W' || tile == 'D' || tile == 'P') {
        const char* feedback;
        if (tile == 'W') {
            if (heldFood || heldPlate) {
                feedback = "Hands full";
            } else if (!stack.empty()) {
                plates_->sink.load(stack);
                feedback = playerId == 2 ? "K: Wash plates" : "E: Wash plates";
            } else {
                if (plates_->sink.start(playerId, player.isHandsEmpty())) {
                    feedback = "Washing...";
                } else if (plates_->sink.washing()) {
                    feedback =
                        plates_->sink.operatorId() == playerId ? "Washing..." : "Sink occupied!";
                } else {
                    feedback = "Bring dirty plates";
                }
            }
        } else if (tile == 'D') {
            feedback = (heldFood || heldPlate)           ? "Hands full"
                       : plates_->returns.collect(stack) ? "Take to sink"
                       : plates_->dining.pending()       ? "Still dining"
                                                         : "No dirty plates";
        } else if (heldPlate) {
            feedback = heldPlate->dirty()                  ? "Wash plate first"
                       : plates_->clean.putBack(heldPlate) ? "Plate returned"
                                                           : "Empty plates only";
        } else {
            feedback = !plates_->clean.available()                   ? "No clean plates"
                       : plates_->clean.tryTake(heldFood, heldPlate) ? "Picked up plate"
                                                                     : "Cannot plate";
        }
        player.refreshHeldItemView();
        player.showInteractionMessage(feedback);
        updateStationVisuals();
        return;
    }
    if (heldPlate && heldPlate->dirty() && station && !station->worktop) {
        player.showInteractionMessage("Wash plate first");
        return;
    }

    //1. 出餐口
    if (tile == 'O') {
        if (!heldPlate) {
            player.showInteractionMessage("Need a Plate!");
            return;
        }

        if (servePlate(*heldPlate)) {
            plates_->dining.served(heldPlate);
            player.refreshHeldItemView();
            player.showInteractionMessage("Order Served!");
        } else {
            player.showInteractionMessage("Delivery Failed!");
        }

        return;
    }

    //2. 查找厨房设施
    if (station == nullptr) {
        player.showInteractionMessage("Nothing to interact!");
        return;
    }

    //3. 食材取料台
    if (station->source) {
        if (station->source->tryTake(heldFood, heldPlate)) {
            player.refreshHeldItemView();
            player.showInteractionMessage("Picked up Ingredient!");
        } else {
            player.showInteractionMessage("Hands Full!");
        }

        return;
    }

    //4. 餐盘架
    if (station->worktop) {
        bool movingStack = !stack.empty() || station->worktop->stacked();
        if (movingStack ? (!heldFood && !heldPlate && station->worktop->transferStack(stack))
                        : station->worktop->tryInteract(heldFood, heldPlate)) {
            player.refreshHeldItemView();
            player.showInteractionMessage("Worktop Updated!");
        } else {
            player.showInteractionMessage("Cannot Use Worktop!");
        }

        return;
    }

    //6. 切配台
    if (station->cutting) {
        const int operatorId = station->cutting->operatorId();
        if (operatorId != 0 && operatorId != playerId) {
            player.showInteractionMessage("Board occupied!");
            return;
        }

        //手里拿着食材：放到切配台
        if (heldFood) {
            if (station->cutting->tryPlace(heldFood)) {
                player.refreshHeldItemView();
                player.showInteractionMessage("Food Placed!");
            } else {
                player.showInteractionMessage("Cannot Place Food!");
            }

            return;
        }

        //手里拿着餐盘
        if (heldPlate) {
            if (station->cutting->tryPlate(heldPlate)) {
                player.refreshHeldItemView();
                player.showInteractionMessage("Food Plated!");
            } else if (!station->cutting->food()) {
                player.showInteractionMessage("Board empty!");
            } else if (station->cutting->isCutting()) {
                player.showInteractionMessage("Still cutting!");
            } else if (!station->cutting->food()->isCut()) {
                player.showInteractionMessage("Cut first!");
            } else if (heldPlate->size() >= kitchen::Plate::kMaxFoodCount) {
                player.showInteractionMessage("Plate full!");
            } else {
                player.showInteractionMessage("Cannot plate!");
            }
            return;
        }

        const kitchen::Food* food = station->cutting->food();

        //已切好的食材可以拿回
        if (food != nullptr && food->isCut()) {
            if (station->cutting->tryTake(heldFood)) {
                player.refreshHeldItemView();
                player.showInteractionMessage("Food Ready!");
            }

            return;
        }

        //空手时开始切配
        const bool resuming = station->cutting->isPaused();
        if (station->cutting->tryStartCutting(playerId, player.isHandsEmpty())) {
            player.showInteractionMessage(resuming ? "Resuming..." : "Cutting...");
        } else if (station->cutting->isCutting()) {
            player.showInteractionMessage("Cutting...");
        } else {
            player.showInteractionMessage("No Food to Cut!");
        }

        return;
    }

    //7. 灶台
    if (station->stove) {
        if (station->stove->isOnFire()) {
            player.showInteractionMessage("Stove on fire!");
            return;
        }
        //手持食材：放入灶台
        if (heldFood) {
            if (station->stove->tryPlace(heldFood)) {
                player.refreshHeldItemView();
                player.showInteractionMessage("Cooking...");
            } else {
                player.showInteractionMessage("Cannot Cook This!");
            }

            return;
        }

        //A plate can supply an empty pot or collect its contents.
        if (heldPlate) {
            const auto* food = station->stove->food();
            if (!food) {
                if (station->stove->tryPlaceFromPlate(heldPlate)) {
                    player.refreshHeldItemView();
                    player.showInteractionMessage("Cooking...");
                } else if (heldPlate->size() == 0) {
                    player.showInteractionMessage("Pot is empty!");
                } else {
                    player.showInteractionMessage("Nothing to cook!");
                }
                return;
            }

            const auto heat = food->heatState();
            if (heat == kitchen::HeatState::Unheated) {
                player.showInteractionMessage("Still cooking!");
            } else if (station->stove->tryPlate(heldPlate)) {
                player.refreshHeldItemView();
                player.showInteractionMessage(heat == kitchen::HeatState::Burnt ? "Take to trash!"
                                                                                : "Food Plated!");
            } else if (heat == kitchen::HeatState::Burnt) {
                player.showInteractionMessage("Use empty plate!");
            } else {
                player.showInteractionMessage("Cannot plate!");
            }
            return;
        }

        if (station->stove->tryTakeBurnt(heldFood)) {
            player.refreshHeldItemView();
            player.showInteractionMessage("Take to trash!");
        } else {
            player.showInteractionMessage("Nothing to Collect!");
        }

        return;
    }

    //8. 垃圾桶
    if (station->trash) {
        if (station->trash->tryDiscard(heldFood, heldPlate)) {
            player.refreshHeldItemView();
            player.showInteractionMessage("Discarded!");
        } else {
            player.showInteractionMessage("Nothing to Discard!");
        }

        return;
    }

    player.showInteractionMessage("Nothing to interact!");
}

//每帧更新厨房加工
void GameScene::update(float dt) {
    if (!hasRoundStarted() || gamePaused_) {
        return;
    }
    //回合结束后冻结切菜、烹饪和设施状态。
    //关卡切换由独立键盘监听处理，不受此限制。
    if (roundFinished_) {
        return;
    }

    //1. 更新切菜和烹饪逻辑
    if (players_.empty() || !plates_) {
        return;
    }

    //依次更新两名玩家的位置，防止同一帧内重叠或互穿
    for (auto* player : players_) {
        player->update(dt);
    }

    const auto canContinue = [](Player* player, const StationSlot& slot) {
        if (!player || !player->isHandsEmpty()) {
            return false;
        }
        int row, col;
        playerCell(*player, row, col);
        return std::abs(slot.row - row) + std::abs(slot.col - col) == 1;
    };

    //人物离开工位或手里拿了东西时暂停，回来后按交互键继续
    const auto checkOperator = [this, &canContinue](kitchen::ManualStation& work,
                                                    const StationSlot* slot,
                                                    const char* message) -> Player* {
        if (!work.isWorking()) {
            return nullptr;
        }

        const int id = work.operatorId();
        Player* player = findPlayer(id);
        if (slot) {
            if (canContinue(player, *slot)) {
                return player;
            }
        } else {
            //洗碗池由场景共用，靠近任意一个水池都可以继续洗
            for (const auto& sink : stations_) {
                if (sink.type == 'W' && canContinue(player, sink)) {
                    return player;
                }
            }
        }

        work.pause(id);
        if (player) {
            player->showInteractionMessage(message);
        }
        return nullptr;
    };

    for (auto& slot : stations_) {
        if (!slot.packing) {
            continue;
        }

        Player* packer = checkOperator(*slot.packing, &slot, "Packing paused");
        if (packer && slot.packing->update(dt, plates_->clean)) {
            packer->showInteractionMessage(packer->playerId() == 1 ? "E: Take box" : "K: Take box");
        }
    }

    //两名玩家共用洗碗池，每帧只推进一次洗碗和还盘时间
    Player* washer = checkOperator(plates_->sink, nullptr, "Wash paused");
    const bool washing = plates_->sink.washing();
    plates_->update(dt);
    if (washing && !plates_->sink.washing() && washer && plates_->sink.waiting() == 0) {
        washer->showInteractionMessage("Clean plates back on rack");
    }

    for (auto& station : stations_) {
        if (station.cutting) {
            checkOperator(*station.cutting, &station, "Cutting paused");
            station.cutting->update(dt);
            if (station.progressBar) {
                station.progressBar->refresh(*station.cutting);
            }
        }

        if (station.stove) {
            const auto* foodBeforeUpdate = station.stove->food();
            const bool wasBurnt =
                foodBeforeUpdate && foodBeforeUpdate->heatState() == kitchen::HeatState::Burnt;

            const bool wasOnFire = station.stove->isOnFire();
            station.stove->update(dt, map_ && map_->getCurrentLevel() == 2);

            const auto* foodAfterUpdate = station.stove->food();

            //只在食材刚烧焦的这一帧扣分，分数最低为0
            if (!wasBurnt && foodAfterUpdate &&
                foodAfterUpdate->heatState() == kitchen::HeatState::Burnt) {
                const int deduction = score_ < 10 ? score_ : 10;
                score_ -= deduction;
                burntPointsLost_ += deduction;
                showScoreChange(-deduction, "Food burnt!");
                deliveryFeedback_ =
                    deduction ? "Food burnt | Score -" + std::to_string(deduction) : "Food burnt!";
                refreshOrderLabel();
            }
            if (!wasOnFire && station.stove->isOnFire()) {
                deliveryFeedback_ = "Stove on fire!";
                refreshOrderLabel();
            }

            //喷射结束后恢复手持姿势，残烟继续消散
            station.effectTime = std::fmod(station.effectTime + dt, 60.f);
            station.mist = std::max(0.f, station.mist - dt);
            if (station.spraying && station.mist <= .56f) {
                if (auto p = findPlayer(station.spraying)) {
                    p->sprayPose(false);
                }
                station.spraying = 0;
            }
        }
    }

    //2. 根据最新状态刷新设施贴图
    updateStationVisuals();
}

//切换关卡
void GameScene::switchLevel(int level) {
    if (map_ == nullptr || players_.empty()) {
        return;
    }

    if (level == map_->getCurrentLevel()) {
        return;
    }

    if (!map_->loadLevel(level)) {
        CCLOG("Failed to load level %d", level);
        return;
    }

    //新关卡只重建设施一次
    gamePaused_ = false;
    if (pauseBackground_) {
        pauseBackground_->setVisible(false);
    }
    if (pauseLabel_) {
        pauseLabel_->setVisible(false);
    }
    resetPlayers();
    rebuildStations();

    //重置订单
    resetOrders(level);

    //更新关卡标题
    if (levelLabel_) {
        if (level == 1) {
            levelLabel_->setString("Level 1 - Beginner Kitchen");
        } else {
            levelLabel_->setString(level == 2 ? "Level 2 - Divided Kitchen"
                                              : "Level 3 - Takeaway Rush");
        }
    }

    CCLOG("Successfully switched to level %d", level);
}

//订单初始化
void GameScene::resetOrders(int level) {
    unschedule("order-countdown");
    roundStarted_ = false;
    refreshStartPrompt();
    if (startBackground_) {
        startBackground_->setVisible(true);
    }
    if (startLabel_) {
        startLabel_->setVisible(true);
    }
    orders_ = restaurant::OrderQueue{};

    if (scoreEffects_) {
        scoreEffects_->removeAllChildren();
    }
    score_ = 0;
    deliveredCount_ = 0;
    expiredCount_ = 0;
    totalTips_ = 0;
    timeoutPointsLost_ = 0;
    burntPointsLost_ = 0;

    targetScore_ = level == 3 ? 550 : level == 2 ? 450 : 300;

    roundFinished_ = false;
    gamePaused_ = false;
    if (resultOverlay_) {
        resultOverlay_->setVisible(false);
    }
    if (pauseBackground_) {
        pauseBackground_->setVisible(false);
    }
    if (pauseLabel_) {
        pauseLabel_->setVisible(false);
    }
    roundSecondsLeft_ = 180;

    deliveryFeedback_.clear();

    orders_.addOrder(60, restaurant::Dish::Salad);
    orders_.addOrder(level == 3 ? 75 : 60, restaurant::Dish::PanFriedMeat, level == 3);

    if (level >= 2) {
        orders_.addOrder(60, restaurant::Dish::TomatoMeatPlatter);
    }

    refreshOrderLabel();
}

void GameScene::refreshStartPrompt() {
    if (controlsLabel_) {
        controlsLabel_->setString(
            playerCount_ == 2
                ? "P1: WASD Move / E Use / Q Pass    P2: Arrows / K Use / L Pass\n"
                  "Enter: Start    Space: Pause    R: Restart    F1/7: L1    F2/8: L2    F3/9: L3"
                : "WASD / Arrows: Move    E: Interact    Enter: Start    Space: Pause / Resume    R: Restart Level\n"
                  "F1 / 7: Level 1    F2 / 8: Level 2    F3 / 9: Level 3");
    }
    if (!startLabel_) {
        return;
    }

    const char* text = playerCount_ == 2 ? "SELECT GAME MODE\n"
                                           "1: Single Player   |   2: Two Players\n"
                                           "Selected: Two Players\n"
                                           "Press Enter to start"
                                         : "SELECT GAME MODE\n"
                                           "1: Single Player   |   2: Two Players\n"
                                           "Selected: Single Player\n"
                                           "Press Enter to start";
    startLabel_->setString(text);
}

void GameScene::startRound() {
    if (!map_ || roundStarted_ || roundFinished_) {
        return;
    }

    //确认人数后再启动共用的关卡计时器
    if (players_.size() != static_cast<std::size_t>(playerCount_)) {
        if (!rebuildPlayers()) {
            CCLOG("Failed to create selected players");
            return;
        }
    }
    stopAllPlayers();
    roundStarted_ = true;
    if (startBackground_) {
        startBackground_->setVisible(false);
    }
    if (startLabel_) {
        startLabel_->setVisible(false);
    }
    const int level = map_->getCurrentLevel();

    const int spawnInterval = level >= 2 ? 15 : 20;

    const std::size_t maxActiveOrders = level >= 2 ? 3 : 2;

    int elapsedSeconds = 0;

    std::size_t nextDish = level >= 2 ? 0 : 2;

    unschedule("order-countdown");

    schedule(
        [this, spawnInterval, maxActiveOrders, elapsedSeconds, nextDish, level,
         nextType = 0](float) mutable {
            if (gamePaused_ || roundFinished_) {
                return;
            }
            const restaurant::Dish rotation[] = {restaurant::Dish::Salad,
                                                 restaurant::Dish::PanFriedMeat,
                                                 restaurant::Dish::TomatoMeatPlatter};

            const int newlyExpired = orders_.tickOneSecond();

            expiredCount_ += newlyExpired;

            if (newlyExpired > 0) {
                const int penalty = 20 * newlyExpired;
                const int deduction = penalty < score_ ? penalty : score_;
                score_ -= deduction;
                timeoutPointsLost_ += deduction;
                showScoreChange(-deduction, "Time out!");

                deliveryFeedback_ = "Orders timed out: " + std::to_string(newlyExpired) +
                                    (deduction ? " | Score -" + std::to_string(deduction) : "");
            }

            ++elapsedSeconds;

            roundSecondsLeft_ = 180 - elapsedSeconds;

            if (elapsedSeconds >= 180) {
                roundFinished_ = true;
                refreshOrderLabel();

                int unfinishedCount = 0;

                for (const auto& order : orders_.orders()) {
                    if (order.isActive()) {
                        ++unfinishedCount;
                    }
                }

                if (orderLabel_) {
                    orderLabel_->setString(
                        "Time's up | Score: " + std::to_string(score_) + " / " +
                        std::to_string(targetScore_) +
                        (score_ >= targetScore_ ? " | Passed" : " | Not passed") +
                        "\nDelivered: " + std::to_string(deliveredCount_) +
                        " | Timed out: " + std::to_string(expiredCount_) +
                        " | Unfinished: " + std::to_string(unfinishedCount));
                }

                showRoundResult(score_ >= targetScore_);
                unschedule("order-countdown");
                return;
            }

            const bool takeaway = level == 3 && (nextType == 0 || nextType == 3);
            if (elapsedSeconds % spawnInterval == 0 &&
                orders_.tryAddOrder(maxActiveOrders, takeaway ? 75 : 60, rotation[nextDish],
                                    takeaway)) {
                nextType = (nextType + 1) % 5;
                nextDish = (nextDish + 1) % 3;
            }

            refreshOrderLabel();
        },
        1.0f, "order-countdown");
}

//出餐与计分
bool GameScene::servePlate(kitchen::Plate& plate) {
    if (!roundStarted_ || gamePaused_ || roundFinished_) {
        return false;
    }

    return applyDelivery(restaurant::submitKitchenPlate(orders_, plate));
}

bool GameScene::applyDelivery(const restaurant::DeliveryResult& result) {
    switch (result.status) {
        case restaurant::DeliveryStatus::Served:
            score_ += result.points + result.tip;
            showScoreChange(result.points + result.tip);
            totalTips_ += result.tip;

            ++deliveredCount_;

            deliveryFeedback_ = "Served: +" + std::to_string(result.points) + " | Tip: +" +
                                std::to_string(result.tip);
            break;

        case restaurant::DeliveryStatus::BurntFood:
            deliveryFeedback_ = "Cannot serve burnt food";
            break;

        case restaurant::DeliveryStatus::InvalidRecipe:
            deliveryFeedback_ = "Plate does not match a recipe";
            break;

        case restaurant::DeliveryStatus::NoActiveOrder:
            deliveryFeedback_ = "No matching active order";
            break;
    }

    refreshOrderLabel();

    //关卡倒计时结束后再判断是否过关
    return result.status == restaurant::DeliveryStatus::Served;
}

//刷新订单文字
//结算时保留两侧的订单和分数
void GameScene::showRoundResult(bool success) {
    roundFinished_ = true;
    gamePaused_ = false;
    unschedule("order-countdown");

    if (pauseBackground_) {
        pauseBackground_->setVisible(false);
    }
    if (pauseLabel_) {
        pauseLabel_->setVisible(false);
    }
    stopAllPlayers();

    const char* imagePath =
        success ? "KitchenArt/UI/result_success.png" : "KitchenArt/UI/result_failure.png";

    if (world_ == nullptr || map_ == nullptr) {
        CCLOG("Cannot show result screen: world or map is null.");
        return;
    }

    if (resultOverlay_ == nullptr) {
        resultOverlay_ = Sprite::create(imagePath);
        if (resultOverlay_ == nullptr) {
            CCLOG("Cannot load result image: %s", imagePath);
            return;
        }
        resultOverlay_->setAnchorPoint(Vec2::ZERO);
        resultOverlay_->getTexture()->setAliasTexParameters();
        addChild(resultOverlay_, 2000);
    } else {
        //重开或切关时复用结算图
        if (!setSpriteImage(resultOverlay_, imagePath)) {
            CCLOG("Cannot switch result image: %s", imagePath);
            return;
        }
    }

    const float mapWidth = KitchenMap::kCols * KitchenMap::kTileSize;
    const float mapHeight = KitchenMap::kRows * KitchenMap::kTileSize;
    const Size imageSize = resultOverlay_->getContentSize();
    if (imageSize.width <= 0.0f || imageSize.height <= 0.0f) {
        CCLOG("Invalid result image size: %s", imagePath);
        return;
    }

    resultOverlay_->setAnchorPoint(Vec2::ZERO);
    resultOverlay_->setPosition(world_->getPosition());
    resultOverlay_->setScaleX(mapWidth / imageSize.width);
    resultOverlay_->setScaleY(mapHeight / imageSize.height);
    resultOverlay_->setLocalZOrder(2000);
    resultOverlay_->setVisible(true);
}

void GameScene::refreshRoundTimeBar() {
    if (!roundTimeBar_) {
        return;
    }

    roundTimeBar_->clear();
    roundTimeBar_->removeAllChildren();

    if (roundFinished_) {
        return;
    }

    auto* director = Director::getInstance();
    const auto size = director->getVisibleSize();
    roundTimeBar_->setPosition(director->getVisibleOrigin());

    const cocos2d::Color4F green(0.30f, 0.82f, 0.55f, 1.0f);

    //顶部显示整局剩余时间和进度条。
    auto* timeLabel = Label::createWithSystemFont(
        "Time: " + std::to_string(roundSecondsLeft_) + "s", "Arial", 16);
    const float timeY = size.height - 72.0f;
    const float barWidth = 100.0f;
    const float textWidth = timeLabel->getContentSize().width;
    const float timeX = (size.width - textWidth - 8.0f - barWidth) / 2.0f;
    const float barX = timeX + textWidth + 8.0f;

    timeLabel->setAnchorPoint(Vec2(0.0f, 0.5f));
    timeLabel->setPosition(timeX, timeY);
    roundTimeBar_->addChild(timeLabel);

    roundTimeBar_->drawSolidRect(Vec2(barX, timeY - 4.0f), Vec2(barX + barWidth, timeY + 4.0f),
                                 cocos2d::Color4F(0.25f, 0.29f, 0.34f, 1.0f));
    roundTimeBar_->drawSolidRect(Vec2(barX, timeY - 4.0f),
                                 Vec2(barX + barWidth * (roundSecondsLeft_ / 180.0f), timeY + 4.0f),
                                 green);

    //左侧显示仍有效的订单，每张卡使用自己的剩余时间。
    const bool mixed = map_->getCurrentLevel() == 3;
    float cardTop = size.height - (mixed ? 136.0f : 112.0f);
    for (const auto& order : orders_.orders()) {
        if (!order.isActive()) {
            continue;
        }

        const char* path = nullptr;
        const char* recipe = nullptr;
        switch (order.dish()) {
            case restaurant::Dish::Salad:
                path = "KitchenArt/UI/order_vegetable_salad.png";
                recipe = "Salad\nChop lettuce\nChop tomato";
                break;
            case restaurant::Dish::PanFriedMeat:
                path = "KitchenArt/UI/order_pan_fried_meat.png";
                recipe = "Pan-fried meat\nCook meat";
                break;
            case restaurant::Dish::TomatoMeatPlatter:
                path = "KitchenArt/UI/order_tomato_meat.png";
                recipe = "Tomato & meat\nChop + cook tomato\nCook meat";
                break;
        }

        if (!path) {
            continue;
        }
        //缺图时沿用原卡片的位置和倒计时，交单和超时仍由订单队列处理
        auto texture = gameart::load(path, 400, 300);
        auto card = texture ? Sprite::createWithTexture(texture) : nullptr;
        if (card) {
            texture->setAliasTexParameters();
        } else {
            card = Sprite::create();
            card->setContentSize(Size(400, 300));

            auto panel = DrawNode::create();
            panel->drawSolidRect({0, 0}, {400, 300}, Color4F(.12f, .16f, .22f, 1));
            panel->drawSolidRect({26, 35}, {374, 54}, Color4F(.4f, .42f, .46f, 1));
            card->addChild(panel);

            std::string lines = mixed ? "" : "DINE IN\n";
            auto label = Label::createWithSystemFont(lines + recipe, "Arial", 30);
            if (label) {
                label->setPosition(200, 178);
                card->addChild(label, 2);
            }
        }

        card->setAnchorPoint(Vec2(0.0f, 1.0f));
        card->setPosition(12.0f, cardTop);
        card->setScale(0.5f);
        roundTimeBar_->addChild(card);

        auto* fill = DrawNode::create();
        const float remaining = static_cast<float>(order.remainingSeconds()) / order.duration();
        if (mixed) {
            const bool go = order.takeaway();
            const auto ink = go ? Color4F(0.65f, 0.24f, 0.04f, 1) : Color4F(0.10f, 0.29f, 0.48f, 1);
            fill->drawSolidRect(Vec2(4, 300), Vec2(396, 344), ink);
            fill->drawSolidRect(Vec2(4, 16), Vec2(10, 300), ink);
            auto text = Label::createWithTTF(go ? "TO GO   /   PACK +20" : "DINE IN   /   PLATE",
                                             "fonts/arial.ttf", 28);
            if (text) {
                text->setPosition(200, 322);
                card->addChild(text, 2);
            }
        }
        fill->drawSolidRect(Vec2(26.0f, 35.0f), Vec2(26.0f + 348.0f * remaining, 54.0f), green);
        card->addChild(fill, 1);

        cardTop -= mixed ? 183.0f : 166.0f;
    }
}

void GameScene::showScoreChange(int amount, const char* zeroMessage) {
    if (!scoreEffects_) {
        return;
    }

    //分数为0时显示原因，避免出现扣0分的提示
    const std::string text =
        amount == 0 ? std::string(zeroMessage) : (amount > 0 ? "+" : "") + std::to_string(amount);
    if (text.empty()) {
        return;
    }

    auto* label = Label::createWithSystemFont(text, "Arial", amount ? 23 : 17);
    if (!label) {
        return;
    }
    label->setTextColor(amount > 0 ? Color4B(18, 133, 61, 255) : Color4B(202, 36, 38, 255));
    label->enableBold();
    label->enableShadow(Color4B(255, 251, 226, 220), Size(1, -1), 0);

    //短时间内连续得分或扣分时，先把上一条往上移开
    for (auto* old : scoreEffects_->getChildren()) {
        if (old->getPositionY() < -76) {
            old->setPositionY(-76);
        }
    }
    label->setPosition(amount ? 159.f : 100.f, amount ? -86.f : -102.f);
    scoreEffects_->addChild(label);

    //数字上浮1.5秒，最后0.65秒淡出
    label->runAction(Sequence::create(
        Spawn::create(MoveBy::create(1.5f, Vec2(0, amount ? 39.f : 13.f)),
                      Sequence::create(DelayTime::create(.85f), FadeOut::create(.65f), nullptr),
                      nullptr),
        RemoveSelf::create(), nullptr));
}

void GameScene::refreshOrderLabel() {
    refreshRoundTimeBar();

    if (currentScoreLabel_) {
        currentScoreLabel_->setString("Current score\n" + std::to_string(score_));
    }

    if (targetScoreLabel_) {
        targetScoreLabel_->setString("Target score\n" + std::to_string(targetScore_));
    }

    if (orderStatsLabel_) {
        orderStatsLabel_->setString("Delivered: " + std::to_string(deliveredCount_) + "\nTips: +" +
                                    std::to_string(totalTips_) +
                                    "\nTimed out: " + std::to_string(expiredCount_) + " (-" +
                                    std::to_string(timeoutPointsLost_) + ")" +
                                    "\nBurnt penalty: -" + std::to_string(burntPointsLost_));
    }

    if (orderLabel_) {
        orderLabel_->setString(deliveryFeedback_);
    }
}

//关卡切换键盘
void GameScene::togglePause() {
    if (!roundStarted_ || roundFinished_) {
        return;
    }
    gamePaused_ = !gamePaused_;
    if (pauseBackground_) {
        pauseBackground_->setVisible(gamePaused_);
    }
    if (pauseLabel_) {
        pauseLabel_->setVisible(gamePaused_);
    }
    if (gamePaused_) {
        stopAllPlayers();
    }
}

void GameScene::restartCurrentLevel() {
    if (!map_ || players_.empty()) {
        return;
    }
    const int level = map_->getCurrentLevel();
    gamePaused_ = false;
    if (pauseBackground_) {
        pauseBackground_->setVisible(false);
    }
    if (pauseLabel_) {
        pauseLabel_->setVisible(false);
    }
    resetPlayers();
    rebuildStations();
    resetOrders(level);
    CCLOG("Restarted level %d", level);
}

void GameScene::setupKeyboard() {
    auto listener = EventListenerKeyboard::create();

    listener->onKeyPressed = [this](EventKeyboard::KeyCode keyCode, Event* event) {
        switch (keyCode) {
            case EventKeyboard::KeyCode::KEY_1:
            case EventKeyboard::KeyCode::KEY_2:
                if (!roundStarted_ && !roundFinished_) {
                    playerCount_ = keyCode == EventKeyboard::KeyCode::KEY_2 ? 2 : 1;
                    refreshStartPrompt();
                }
                break;
            case EventKeyboard::KeyCode::KEY_ENTER:
            case EventKeyboard::KeyCode::KEY_KP_ENTER:
                startRound();
                break;
            case EventKeyboard::KeyCode::KEY_SPACE:
                togglePause();
                break;

            case EventKeyboard::KeyCode::KEY_R:
                restartCurrentLevel();
                break;

                //F1 或数字键 7：切换第一关
            case EventKeyboard::KeyCode::KEY_F1:
            case EventKeyboard::KeyCode::KEY_7:
                switchLevel(1);
                break;

                //F2 或数字键 8：切换第二关
            case EventKeyboard::KeyCode::KEY_F2:
            case EventKeyboard::KeyCode::KEY_8:
                switchLevel(2);
                break;
            case EventKeyboard::KeyCode::KEY_F3:
            case EventKeyboard::KeyCode::KEY_9:
                switchLevel(3);
                break;

            default:
                break;
        }
    };

    _eventDispatcher->addEventListenerWithSceneGraphPriority(listener, this);
}
