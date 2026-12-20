#pragma once

#include "cocos2d.h"
#include <array>
#include <string>

class KitchenMap : public cocos2d::Node
{
public:
    static constexpr int ROWS = 9;
    static constexpr int COLS = 13;
    static constexpr float TILE_SIZE = 64.0f;

    CREATE_FUNC(KitchenMap);

    bool init() override;

    bool loadLevel(int level);

    char getTile(int row, int col) const;

    bool isWalkable(int row, int col) const;

    cocos2d::Vec2 tileToPosition(
        int row, int col) const;

    cocos2d::Vec2 getSpawnPosition(int playerId = 1) const;

    int getCurrentLevel() const;

    bool canOccupy(const cocos2d::Vec2 &position, float halfWidth,
                   float halfHeight) const;

  private:
    void drawMap();

    std::array<std::string, ROWS> _mapData;

    int _currentLevel = 1;

    std::array<cocos2d::Vec2, 2> _spawnPositions;
};