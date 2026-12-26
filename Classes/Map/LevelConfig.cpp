#include "LevelConfig.h"

#include <cmath>
#include <stdexcept>

namespace {
    const LevelConfig kLevels[] = {
        {
            1, "Level 1 - Beginner Kitchen", 180, 300, 4, 20, 2, 2, false, false,
            {{"#############", "#LTMBBCH.PW.#", "#...........#", "#...........#",
              "#...B.B.....#", "#...........#", "#.....S.....#", "#G.BBBABOD..#",
              "#############"}},
            {{{6, 6}, {6, 8}}}
        },
        {
            2, "Level 2 - Divided Kitchen", 180, 450, 5, 15, 3, 3, true, false,
            {{"#############", "#LTMPW#BBHBB#", "#.....#.....#", "#..C..#..B..#",
              "#...........#", "#..BB....A..#", "#.....#.....#", "#BBS.E#BDOGB#",
              "#############"}},
            {{{7, 3}, {7, 4}}}
        },
        {
            3, "Level 3 - Takeaway Rush", 180, 550, 5, 15, 3, 3, false, true,
            {{"#############", "#VLTMBCBHPWV#", "#B.........B#", "#B.........B#",
              "#C..BB.BB..H#", "#B.........B#", "#B..S......B#", "#VGKXBBBODBV#",
              "#############"}},
            {{{6, 4}, {6, 8}}}
        }
    };
}

const LevelConfig* findLevelConfig(int level) {
    return level >= 1 && level <= 3 ? &kLevels[level - 1] : nullptr;
}

const LevelConfig& getLevelConfig(int level) {
    const auto* config = findLevelConfig(level);
    if (!config) {
        throw std::out_of_range("Invalid kitchen level");
    }
    return *config;
}

char LevelConfig::tileAt(int row, int col) const {
    if (row < 0 || row >= kRows || col < 0 || col >= kCols) {
        return '#';
    }
    return tiles[row][col];
}

bool LevelConfig::isWalkable(int row, int col) const {
    const char tile = tileAt(row, col);
    return tile == '.' || tile == 'S';
}

GridCell LevelConfig::cellAt(MapPoint position) {
    return {
        kRows - 1 - static_cast<int>(std::floor(position.y / kTileSize)),
        static_cast<int>(std::floor(position.x / kTileSize))
    };
}

MapPoint LevelConfig::cellCenter(GridCell cell) {
    return {
        cell.col * kTileSize + kTileSize / 2,
        (kRows - 1 - cell.row) * kTileSize + kTileSize / 2
    };
}

bool LevelConfig::canOccupy(MapPoint position, float halfWidth, float halfHeight) const {
    // 保留原有边界容差：刚好贴住墙面不算进入墙格。
    const float epsilon = 0.001f;
    const int left = static_cast<int>(std::floor((position.x - halfWidth) / kTileSize));
    const int right = static_cast<int>(std::floor((position.x + halfWidth - epsilon) / kTileSize));
    const int bottom = static_cast<int>(std::floor((position.y - halfHeight) / kTileSize));
    const int top = static_cast<int>(std::floor((position.y + halfHeight - epsilon) / kTileSize));

    for (int y = bottom; y <= top; ++y) {
        for (int col = left; col <= right; ++col) {
            if (!isWalkable(kRows - 1 - y, col)) {
                return false;
            }
        }
    }
    return true;
}
