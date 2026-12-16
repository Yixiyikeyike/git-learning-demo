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
//   - 当前所在房间使用 @ 标记。
//   - 当前房间的出口通道（─ / │）始终绘制，无论对面房间是否已显形，
//     方便玩家直接从地图判断可走方向；对面房间本身仍保持空白。
//   - 其他通道只有在两端房间都已显形时才绘制。
// ============================================
class AsciiMapRenderer {
public:
    static void render(std::ostream& out, const DungeonMap& map,
                       const FogOfWar& fog, int currentRoomId);

private:
    static char roomSymbol(const DungeonMap& map, const Room& room, int currentRoomId);
};
