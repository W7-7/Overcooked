#include "KitchenMap.h"
#include <cmath>

USING_NS_CC;

namespace {
    const std::array<std::string, KitchenMap::kRows> kLevel1 = {
        "#############", "#LTMBBCH.PW.#", "#...........#", "#...........#", "#...B.B.....#",
        "#...........#", "#.....S.....#", "#G.BBBABOD..#", "#############"};

    const std::array<std::string, KitchenMap::kRows> kLevel2 = {
        "#############", "#LTMPW#BBHBB#", "#.....#.....#", "#..C..#..B..#", "#...........#",
        "#..BB....A..#", "#.....#.....#", "#BBS.E#BDOGB#", "#############"};

    const std::array<std::string, KitchenMap::kRows> kLevel3 = {
        "#############", "#VLTMBCBHPWV#", "#B.........B#", "#B.........B#", "#C..BB.BB..H#",
        "#B.........B#", "#B..S......B#", "#VGKXBBBODBV#", "#############"};

    Color4F getTileColor(char tile) {
        switch (tile) {
            case '#':
                return Color4F(0.25f, 0.30f, 0.35f, 1.0f);

            case 'L':
                return Color4F(0.40f, 0.75f, 0.35f, 1.0f);

            case 'T':
                return Color4F(0.90f, 0.35f, 0.30f, 1.0f);

            case 'M':
                return Color4F(0.70f, 0.40f, 0.35f, 1.0f);

            case 'P':
                return Color4F(0.65f, 0.80f, 0.95f, 1.0f);

            case 'C':
                return Color4F(0.75f, 0.55f, 0.35f, 1.0f);

            case 'H':
                return Color4F(0.95f, 0.55f, 0.20f, 1.0f);

            case 'A':
                return Color4F(0.30f, 0.75f, 0.70f, 1.0f);

            case 'O':
                return Color4F(0.95f, 0.80f, 0.30f, 1.0f);

            case 'G':
                return Color4F(0.45f, 0.45f, 0.45f, 1.0f);

            case 'B':
                return Color4F(0.65f, 0.50f, 0.35f, 1.0f);

            default:
                return Color4F(0.90f, 0.85f, 0.75f, 1.0f);
        }
    }

    const char* getTileName(char tile) {
        switch (tile) {
            case 'L':
                return "Lettuce";
            case 'T':
                return "Tomato";
            case 'M':
                return "Meat";
            case 'P':
                return "Plate";
            case 'C':
                return "Cut";
            case 'H':
                return "Cook";
            case 'A':
                return "Assemble";
            case 'O':
                return "Serve";
            case 'G':
                return "Trash";
            case 'B':
                return "Counter";

            default:
                return "";
        }
    }
}  // namespace

bool KitchenMap::init() {
    if (!Node::init()) {
        return false;
    }

    setContentSize(Size(kCols * kTileSize, kRows * kTileSize));

    return loadLevel(1);
}

bool KitchenMap::loadLevel(int level) {
    if (level == 1) {
        mapData_ = kLevel1;
    } else if (level == 2) {
        mapData_ = kLevel2;
    } else if (level == 3) {
        mapData_ = kLevel3;
    } else {
        return false;
    }

    currentLevel_ = level;

    for (int row = 0; row < kRows; ++row) {
        for (int col = 0; col < kCols; ++col) {
            if (mapData_[row][col] == 'S') {
                spawnPositions_[0] = tileToPosition(row, col);
            }
        }
    }

    //P1 keeps the original S tile. P2 starts on a nearby free floor tile.
    spawnPositions_[1] = level == 2 ? tileToPosition(7, 4) : tileToPosition(6, 8);

    drawMap();

    return true;
}

char KitchenMap::getTile(int row, int col) const {
    if (row < 0 || row >= kRows || col < 0 || col >= kCols) {
        return '#';
    }

    return mapData_[row][col];
}

bool KitchenMap::isWalkable(int row, int col) const {
    char tile = getTile(row, col);

    return tile == '.' || tile == 'S';
}

Vec2 KitchenMap::tileToPosition(int row, int col) const {
    float x = col * kTileSize + kTileSize / 2;

    float y = (kRows - 1 - row) * kTileSize + kTileSize / 2;

    return Vec2(x, y);
}

Vec2 KitchenMap::getSpawnPosition(int playerId) const {
    return spawnPositions_[playerId == 2 ? 1 : 0];
}

int KitchenMap::getCurrentLevel() const {
    return currentLevel_;
}

void KitchenMap::drawMap() {
    removeAllChildren();

    auto drawNode = DrawNode::create();

    addChild(drawNode, 0);

    for (int row = 0; row < kRows; ++row) {
        for (int col = 0; col < kCols; ++col) {
            char tile = getTile(row, col);

            Vec2 center = tileToPosition(row, col);

            float half = kTileSize / 2;

            Vec2 bottomLeft(center.x - half, center.y - half);

            Vec2 topRight(center.x + half, center.y + half);

            drawNode->drawSolidRect(bottomLeft, topRight, getTileColor(tile));

            drawNode->drawRect(bottomLeft, topRight, Color4F(0.3f, 0.3f, 0.3f, 1.0f));

            if (tile != '#' && tile != '.' && tile != 'S') {
                auto label = Label::createWithTTF(getTileName(tile), "fonts/arial.ttf", 11);

                if (label != nullptr) {
                    label->setPosition(center);

                    label->setTextColor(Color4B::BLACK);

                    addChild(label, 1);
                }
            }
        }
    }
}

bool KitchenMap::canOccupy(const Vec2& position, float halfWidth, float halfHeight) const {
    const float epsilon = 0.001f;

    int left = static_cast<int>(std::floor((position.x - halfWidth) / kTileSize));

    int right = static_cast<int>(std::floor((position.x + halfWidth - epsilon) / kTileSize));

    int bottom = static_cast<int>(std::floor((position.y - halfHeight) / kTileSize));

    int top = static_cast<int>(std::floor((position.y + halfHeight - epsilon) / kTileSize));

    for (int y = bottom; y <= top; ++y) {
        for (int col = left; col <= right; ++col) {
            int row = kRows - 1 - y;

            if (!isWalkable(row, col)) {
                return false;
            }
        }
    }

    return true;
}
