#pragma once

#include "cocos2d.h"
#include "LevelConfig.h"

class KitchenMap : public cocos2d::Node {
public:
    static constexpr int kRows = LevelConfig::kRows;
    static constexpr int kCols = LevelConfig::kCols;
    static constexpr float kTileSize = LevelConfig::kTileSize;

    CREATE_FUNC(KitchenMap);

    bool init() override;

    bool loadLevel(int level);

    char getTile(int row, int col) const;

    bool isWalkable(int row, int col) const;

    cocos2d::Vec2 tileToPosition(int row, int col) const;

    cocos2d::Vec2 getSpawnPosition(int playerId = 1) const;

    int getCurrentLevel() const;
    const LevelConfig& config() const;

    bool canOccupy(const cocos2d::Vec2& position, float halfWidth, float halfHeight) const;

private:
    void drawMap();

    int currentLevel_ = 1;
};
