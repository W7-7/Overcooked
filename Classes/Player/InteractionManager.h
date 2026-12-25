#pragma once

#include "Map/LevelConfig.h"

// 纯交互判断：不持有玩家、工位、贴图，也不转移物品。
class InteractionManager {
public:
    enum class Facing { Down, Left, Right, Up };
    enum class TransferResult { Allowed, SenderEmpty, ReceiverFull, TooFar, PathBlocked };

    static constexpr float kMaxPassDistance = 56.0f;

    // 同格落地灭火器仍可按原朝向规则拾取。
    static GridCell targetCell(MapPoint position, Facing facing,
                               const GridCell* looseBottle = nullptr);

    static bool isAdjacent(GridCell a, GridCell b);

    static TransferResult checkTransfer(const LevelConfig& level,
                                        bool senderEmpty, bool receiverEmpty,
                                        MapPoint from, MapPoint to);

    // 严格 AABB 相交；边缘接触允许，重叠拒绝。
    static bool overlaps(MapPoint a, float aHalfWidth, float aHalfHeight,
                         MapPoint b, float bHalfWidth, float bHalfHeight);
};
