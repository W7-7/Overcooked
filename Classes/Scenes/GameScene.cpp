#include "GameScene.h"
#include <string>

USING_NS_CC;

bool GameScene::init() {
  if (!Scene::init()) {
    return false;
  }

  auto visibleSize = Director::getInstance()->getVisibleSize();

  auto origin = Director::getInstance()->getVisibleOrigin();

  // Background
  auto background = LayerColor::create(Color4B(35, 40, 48, 255),
                                       visibleSize.width, visibleSize.height);

  background->setPosition(origin);
  addChild(background, -1);

  // World container
  _world = Node::create();

  float mapWidth = KitchenMap::COLS * KitchenMap::TILE_SIZE;

  float mapHeight = KitchenMap::ROWS * KitchenMap::TILE_SIZE;

  _world->setPosition(origin.x + (visibleSize.width - mapWidth) / 2,
                      origin.y + (visibleSize.height - mapHeight) / 2);

  addChild(_world, 0);

  // Kitchen map
  _map = KitchenMap::create();

  if (_map == nullptr) {
    return false;
  }

  _world->addChild(_map, 0);

  // Player
  _player = Player::create();

  if (_player == nullptr) {
    return false;
  }

  _player->setKitchenMap(_map);

  _player->setPosition(_map->getSpawnPosition());

  _world->addChild(_player, 10);

  // Level title
  _levelLabel =
      Label::createWithTTF("Level 1 - Beginner Kitchen", "fonts/arial.ttf", 28);

  if (_levelLabel) {
    _levelLabel->setPosition(origin.x + visibleSize.width / 2,
                             origin.y + visibleSize.height - 45);

    addChild(_levelLabel, 20);
  }

  // Control instructions
  auto tips =
      Label::createWithTTF("WASD / Arrow Keys: Move    7 / 8: Switch Level",
                           "fonts/arial.ttf", 18);

  if (tips) {
    tips->setPosition(origin.x + visibleSize.width / 2, origin.y + 35);

    addChild(tips, 20);
  }
  _orderLabel = Label::createWithTTF("", "fonts/arial.ttf", 18);
  if (_orderLabel) {
      _orderLabel->setPosition(origin.x + visibleSize.width / 2,
          origin.y + visibleSize.height - 78);
      addChild(_orderLabel, 20);
  }
  resetOrders(_map->getCurrentLevel());
  setupKeyboard();

  return true;
}

void GameScene::switchLevel(int level) {
  if (level == _map->getCurrentLevel()) {
    return;
  }

  if (!_map->loadLevel(level)) {
    return;
  }

  _player->setPosition(_map->getSpawnPosition());
  resetOrders(level);

  if (_levelLabel) {
    if (level == 1) {
      _levelLabel->setString("Level 1 - Beginner Kitchen");
    } else {
      _levelLabel->setString("Level 2 - Divided Kitchen");
    }
  }
}
void GameScene::resetOrders(int level) {
    _orders = restaurant::OrderQueue{};
    _score = 0;
    _deliveredCount = 0;
    _expiredCount = 0;
    _targetScore = level == 2 ? 450 : 300;
    _roundFinished = false;
    _roundSecondsLeft = 180;
    _deliveryFeedback.clear();
    _orders.addOrder(60, restaurant::Dish::Salad);
    _orders.addOrder(60, restaurant::Dish::PanFriedMeat);

    if (level == 2) {
        _orders.addOrder(60, restaurant::Dish::TomatoMeatPlatter);
    }

    refreshOrderLabel();

    const int spawnInterval = level == 2 ? 15 : 20;
    const std::size_t maxActiveOrders = level == 2 ? 3 : 2;
    int elapsedSeconds = 0;
    std::size_t nextDish = level == 2 ? 0 : 2;

    unschedule("order-countdown");
    schedule([this, spawnInterval, maxActiveOrders,
        elapsedSeconds, nextDish](float) mutable {
            const restaurant::Dish rotation[] = {
                restaurant::Dish::Salad,
                restaurant::Dish::PanFriedMeat,
                restaurant::Dish::TomatoMeatPlatter
            };

            const int newlyExpired = _orders.tickOneSecond();
            _expiredCount += newlyExpired;
            if (newlyExpired > 0) {
                _deliveryFeedback = "Orders timed out: " + std::to_string(newlyExpired);
            }
            ++elapsedSeconds;
            _roundSecondsLeft = 180 - elapsedSeconds;

            if (elapsedSeconds >= 180) {
                _roundFinished = true;
                int unfinishedCount = 0;
                for (const auto& order : _orders.orders()) {
                    if (order.isActive()) {
                        ++unfinishedCount;
                    }
                }
                if (_orderLabel) {
                    _orderLabel->setString("Time's up | Score: " + std::to_string(_score) +
                        " / " + std::to_string(_targetScore) +
                        (_score >= _targetScore ? " | Passed" : " | Not passed") +
                        "\nDelivered: " + std::to_string(_deliveredCount) +
                        " | Timed out: " + std::to_string(_expiredCount) +
                        " | Unfinished: " + std::to_string(unfinishedCount));
                }
                unschedule("order-countdown");
                return;
            }

            if (elapsedSeconds % spawnInterval == 0 &&
                _orders.tryAddOrder(maxActiveOrders, 60, rotation[nextDish])) {
                nextDish = (nextDish + 1) % 3;
            }

            refreshOrderLabel();
        }, 1.0f, "order-countdown");
}
bool GameScene::servePlate(kitchen::Plate& plate) {
    if (_roundFinished) {
        return false;
    }

    const auto result = restaurant::submitKitchenPlate(_orders, plate);
    switch (result.status) {
        case restaurant::DeliveryStatus::Served:
            _score += result.points;
            ++_deliveredCount;
            _deliveryFeedback = "Served: +" + std::to_string(result.points);
            break;
        case restaurant::DeliveryStatus::BurntFood:
            _deliveryFeedback = "Cannot serve burnt food";
            break;
        case restaurant::DeliveryStatus::InvalidRecipe:
            _deliveryFeedback = "Plate does not match a recipe";
            break;
        case restaurant::DeliveryStatus::NoActiveOrder:
            _deliveryFeedback = "No matching active order";
            break;
    }

    refreshOrderLabel();
    return result.status == restaurant::DeliveryStatus::Served;
}
void GameScene::refreshOrderLabel() {
    std::string orderText = "Time: " + std::to_string(_roundSecondsLeft) +
        "s | Score: " + std::to_string(_score) +
        " / " + std::to_string(_targetScore) + " | Orders";
    for (const auto& order : _orders.orders()) {
        if (!order.isActive()) {
            continue;
        }
        orderText += " | ";
        switch (order.dish()) {
            case restaurant::Dish::Salad:
                orderText += "Salad";
                break;
            case restaurant::Dish::PanFriedMeat:
                orderText += "Pan-fried meat";
                break;
            case restaurant::Dish::TomatoMeatPlatter:
                orderText += "Tomato-meat platter";
                break;
        }
        orderText += " (" + std::to_string(order.remainingSeconds()) + "s)";
    }

    if (_orderLabel) {
        if (!_deliveryFeedback.empty()) {
            orderText += "\n" + _deliveryFeedback;
        }
        _orderLabel->setString(orderText);
    }
}
void GameScene::setupKeyboard() {

  auto listener = EventListenerKeyboard::create();

  listener->onKeyPressed = [this](EventKeyboard::KeyCode keyCode,
                                  Event *event) {
    switch (keyCode) {
    case EventKeyboard::KeyCode::KEY_7:
      switchLevel(1);
      break;

    case EventKeyboard::KeyCode::KEY_8:
      switchLevel(2);
      break;

    default:
      break;
    }
  };

  _eventDispatcher->addEventListenerWithSceneGraphPriority(listener, this);
}