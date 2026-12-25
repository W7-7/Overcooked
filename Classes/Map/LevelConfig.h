#pragma once

#include <array>
#include <cstddef>

struct GridCell {
    int row;
    int col;

    bool operator==(const GridCell& other) const {
        return row == other.row && col == other.col;
    }
};

struct MapPoint {
    float x;
    float y;
};

// 三关的只读配置，不依赖 Cocos2d-x。
struct LevelConfig {
    static constexpr int kRows = 9;
    static constexpr int kCols = 13;
    static constexpr float kTileSize = 64.0f;

    int levelId;
    const char* title;
    int durationSeconds;
    int targetScore;
    int initialPlateCount;
    int orderIntervalSeconds;
    std::size_t maxActiveOrders;
    int initialOrderCount;
    bool fireEnabled;
    bool takeawayEnabled;
    std::array<const char*, kRows> tiles;
    std::array<GridCell, 2> spawns;

    char tileAt(int row, int col) const;
    bool isWalkable(int row, int col) const;
    bool canOccupy(MapPoint position, float halfWidth, float halfHeight) const;

    static GridCell cellAt(MapPoint position);
    static MapPoint cellCenter(GridCell cell);
};

// 无效关卡返回 nullptr，供切关时检查；已验证编号可直接读取引用。
const LevelConfig* findLevelConfig(int level);
const LevelConfig& getLevelConfig(int level);
