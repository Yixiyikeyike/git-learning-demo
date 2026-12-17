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
//   - 只要通道至少一端的房间已显形，就绘制该端确认存在的出口通道
//     （─ / │），即使对面房间仍在迷雾中，方便玩家判断哪些方向还能探索；
//     对面房间本身仍保持空白。
//   - 两端都未显形时，通道不绘制。
// ============================================
class AsciiMapRenderer {
public:
    static void render(std::ostream& out, const DungeonMap& map,
                       const FogOfWar& fog, int currentRoomId);

private:
    static char roomSymbol(const DungeonMap& map, const Room& room, int currentRoomId);
};
