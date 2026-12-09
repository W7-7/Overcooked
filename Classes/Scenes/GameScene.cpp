#include "GameScene.h"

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
      Label::createWithTTF("WASD / Arrow Keys: Move    F1 / F2: Switch Level",
                           "fonts/arial.ttf", 18);

  if (tips) {
    tips->setPosition(origin.x + visibleSize.width / 2, origin.y + 35);

    addChild(tips, 20);
  }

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

  if (_levelLabel) {
    if (level == 1) {
      _levelLabel->setString("Level 1 - Beginner Kitchen");
    } else {
      _levelLabel->setString("Level 2 - Divided Kitchen");
    }
  }
}

void GameScene::setupKeyboard() {
  auto listener = EventListenerKeyboard::create();

  listener->onKeyPressed = [this](EventKeyboard::KeyCode keyCode,
                                  Event *event) {
    switch (keyCode) {
    case EventKeyboard::KeyCode::KEY_F1:
      switchLevel(1);
      break;

    case EventKeyboard::KeyCode::KEY_F2:
      switchLevel(2);
      break;

    default:
      break;
    }
  };

  _eventDispatcher->addEventListenerWithSceneGraphPriority(listener, this);
}