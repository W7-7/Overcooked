#include "InteractionManager.h"

#include <algorithm>
#include <cmath>

GridCell InteractionManager::targetCell(MapPoint position, Facing facing,
                                        const GridCell* looseBottle) {
    const GridCell current = LevelConfig::cellAt(position);
    GridCell target = current;
    switch (facing) {
        case Facing::Up: --target.row; break;
        case Facing::Down: ++target.row; break;
        case Facing::Left: --target.col; break;
        case Facing::Right: ++target.col; break;
    }

    if (looseBottle && current == *looseBottle) {
        const MapPoint center = LevelConfig::cellCenter(current);
        const float dx = center.x - position.x;
        const float dy = center.y - position.y;
        const float fx = static_cast<float>(target.col - current.col);
        const float fy = static_cast<float>(current.row - target.row);
        if (dx * fx + dy * fy >= std::abs(dx * fy - dy * fx)) {
            return current;
        }
    }
    return target;
}

bool InteractionManager::isAdjacent(GridCell a, GridCell b) {
    return std::abs(a.row - b.row) + std::abs(a.col - b.col) == 1;
}

InteractionManager::TransferResult InteractionManager::checkTransfer(
    const LevelConfig& level, bool senderEmpty, bool receiverEmpty,
    MapPoint from, MapPoint to) {
    // 拒绝顺序沿用原场景，确保原有提示优先级不变。
    if (senderEmpty) {
        return TransferResult::SenderEmpty;
    }
    if (!receiverEmpty) {
        return TransferResult::ReceiverFull;
    }

    const float dx = to.x - from.x;
    const float dy = to.y - from.y;
    const float distanceSquared = dx * dx + dy * dy;
    if (distanceSquared > kMaxPassDistance * kMaxPassDistance) {
        return TransferResult::TooFar;
    }

    // 沿用原有每8个游戏单位取样、1个单位半径的地图遮挡检查。
    const float distance = std::sqrt(distanceSquared);
    const int samples = std::max(1, static_cast<int>(std::ceil(distance / 8.0f)));
    for (int i = 1; i < samples; ++i) {
        const float t = static_cast<float>(i) / samples;
        const MapPoint point{from.x + dx * t, from.y + dy * t};
        if (!level.canOccupy(point, 1.0f, 1.0f)) {
            return TransferResult::PathBlocked;
        }
    }
    return TransferResult::Allowed;
}

bool InteractionManager::overlaps(MapPoint a, float aHalfWidth, float aHalfHeight,
                                  MapPoint b, float bHalfWidth, float bHalfHeight) {
    return std::abs(a.x - b.x) < aHalfWidth + bHalfWidth &&
           std::abs(a.y - b.y) < aHalfHeight + bHalfHeight;
}
