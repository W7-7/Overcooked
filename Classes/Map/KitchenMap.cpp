#include "KitchenMap.h"

USING_NS_CC;

namespace {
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
    if (!findLevelConfig(level)) {
        return false;
    }
    currentLevel_ = level;
    drawMap();
    return true;
}

char KitchenMap::getTile(int row, int col) const {
    return config().tileAt(row, col);
}

bool KitchenMap::isWalkable(int row, int col) const {
    return config().isWalkable(row, col);
}

Vec2 KitchenMap::tileToPosition(int row, int col) const {
    const auto point = LevelConfig::cellCenter({row, col});
    return Vec2(point.x, point.y);
}

Vec2 KitchenMap::getSpawnPosition(int playerId) const {
    const auto cell = config().spawns[playerId == 2 ? 1 : 0];
    return tileToPosition(cell.row, cell.col);
}

int KitchenMap::getCurrentLevel() const {
    return currentLevel_;
}

const LevelConfig& KitchenMap::config() const {
    return getLevelConfig(currentLevel_);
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
    return config().canOccupy({position.x, position.y}, halfWidth, halfHeight);
}
