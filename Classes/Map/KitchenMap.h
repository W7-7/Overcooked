#pragma once

#include "cocos2d.h"
#include <array>
#include <string>

class KitchenMap : public cocos2d::Node {
public:
    static constexpr int kRows = 9;
    static constexpr int kCols = 13;
    static constexpr float kTileSize = 64.0f;

    CREATE_FUNC(KitchenMap);

    bool init() override;

    bool loadLevel(int level);

    char getTile(int row, int col) const;

    bool isWalkable(int row, int col) const;

    cocos2d::Vec2 tileToPosition(int row, int col) const;

    cocos2d::Vec2 getSpawnPosition(int playerId = 1) const;

    int getCurrentLevel() const;

    bool canOccupy(const cocos2d::Vec2& position, float halfWidth, float halfHeight) const;

private:
    void drawMap();

    std::array<std::string, kRows> mapData_;

    int currentLevel_ = 1;

    std::array<cocos2d::Vec2, 2> spawnPositions_;
};
