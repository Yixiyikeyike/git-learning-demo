#pragma once
#include "DungeonMap.h"
#include <iosfwd>

class FogOfWar;

// ============================================
// AsciiMapRenderer
// 职责：把地图与迷雾状态渲染成字符画。
//
// 渲染规则：
//   - 只绘制 FogOfWar 中已显形的房间，未探索区域显示为空白。
//   - 两个已显形房间之间的连接（─ / │）只有在两端都已显形时才绘制。
//   - 当前所在房间使用 @ 标记。
// ============================================
class AsciiMapRenderer {
public:
    static void render(std::ostream& out, const DungeonMap& map,
                       const FogOfWar& fog, int currentRoomId);

private:
    static char roomSymbol(const DungeonMap& map, const Room& room, int currentRoomId);
};
