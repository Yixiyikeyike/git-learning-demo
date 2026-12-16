#pragma once
#include "DungeonMap.h"
#include <vector>

// ============================================
// FogOfWar
// 职责：记录一层地图中哪些房间已被探索（可见）。
//
// 约定：
//   - 房间默认处于迷雾中；玩家进入房间时调用 onPlayerEnterRoom 才显形。
//   - 渲染器只在房间已显形时绘制它；普通通道只在两端房间都已显形时
//     才绘制，但当前房间的出口是例外：无论对面是否显形都会显示。
//   - revealWithinManhattanDistance* 为将来的"清除周围迷雾"类道具预留：
//     可以在不进入房间的情况下，按曼哈顿距离显形一片区域。
// ============================================
class FogOfWar {
public:
    explicit FogOfWar(const DungeonMap& map);

    // 玩家进入房间：使该房间显形。
    // 返回 true 表示该房间此前处于迷雾中、本次刚刚显形。
    bool onPlayerEnterRoom(int roomId);

    // 道具接口：清除以 centerRoomId 为中心、曼哈顿距离不超过
    // manhattanDistance 的所有房间的迷雾。
    // 返回本次新显形的房间数量；中心房间无效或距离为负时返回 0。
    int revealWithinManhattanDistance(int centerRoomId, int manhattanDistance);

    // 道具接口（按坐标指定中心）：便于将来以坐标或非房间位置为中心释放道具。
    int revealWithinManhattanDistanceAt(int centerX, int centerY, int manhattanDistance);

    // 底层接口：单独显形一个房间，供其他道具/事件复用。
    bool revealRoom(int roomId);

    bool isRoomRevealed(int roomId) const;
    int getRevealedRoomCount() const;

    // 清空当前层的全部探索状态（通常用于重置地图）。
    void reset();

private:
    bool isValidRoomId(int roomId) const;
    void ensureSize();

    const DungeonMap* map;
    std::vector<bool> revealed;
};
