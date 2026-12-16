// ==========================================
//  AsciiMapRenderer.cpp
//  职责：根据地图和迷雾状态输出字符画地图
// ==========================================

#include "AsciiMapRenderer.h"
#include "FogOfWar.h"
#include <algorithm>
#include <ostream>

char AsciiMapRenderer::roomSymbol(const DungeonMap& map, const Room& room,
                                  int currentRoomId) {
    if (room.id == currentRoomId) return '@';
    if (room.id == map.getStairsRoomId() || room.eventType == RoomEventType::STAIRS) {
        return '>';
    }

    switch (room.eventType) {
        case RoomEventType::NONE:     return '.';
        case RoomEventType::COMBAT:   return 'M';
        case RoomEventType::TREASURE: return '$';
        case RoomEventType::MERCHANT: return 'S';
        case RoomEventType::PUZZLE:   return '?';
        case RoomEventType::BOSS:     return 'B';
        case RoomEventType::STAIRS:   return '>';
    }
    return '?';
}

void AsciiMapRenderer::render(std::ostream& out, const DungeonMap& map,
                              const FogOfWar& fog, int currentRoomId) {
    // 先用已显形的房间计算显示边界，避免暴露整层地图的大小；
    // 稍后会把当前房间的出口方向也纳入边界，用来绘制通向迷雾的通道。
    bool anyRevealed = false;
    int minX = 0, maxX = 0, minY = 0, maxY = 0;
    const int roomCount = map.getRoomCount();
    for (int id = 0; id < roomCount; ++id) {
        const Room* room = map.getRoom(id);
        if (!room || !fog.isRoomRevealed(room->id)) continue;

        if (!anyRevealed) {
            minX = maxX = room->x;
            minY = maxY = room->y;
            anyRevealed = true;
        } else {
            minX = std::min(minX, room->x);
            maxX = std::max(maxX, room->x);
            minY = std::min(minY, room->y);
            maxY = std::max(maxY, room->y);
        }
    }

    out << "\n╔══ 第 " << map.getFloorLevel() << " 层地图 ══╗\n";
    if (!anyRevealed) {
        out << "（尚未探索任何房间）\n";
        out << "╚════════════════════════════════════╝\n";
        return;
    }

    // 当前房间的出口无论对面是否已探索都必须显示。
    // 如果出口通向显示边界之外，就把相邻的一格也纳入边界，
    // 这样通道才能完整地画出来，而对面房间仍以空白表示（迷雾）。
    const Room* current = map.getRoom(currentRoomId);
    if (current) {
        const int dx[DIR_COUNT] = {0, 0, -1, 1};
        const int dy[DIR_COUNT] = {-1, 1, 0, 0};
        for (int dir = 0; dir < DIR_COUNT; ++dir) {
            if (!current->hasExit(static_cast<Direction>(dir))) continue;

            const int nx = current->x + dx[dir];
            const int ny = current->y + dy[dir];
            if (!map.getRoomAt(nx, ny)) continue;

            minX = std::min(minX, nx);
            maxX = std::max(maxX, nx);
            minY = std::min(minY, ny);
            maxY = std::max(maxY, ny);
        }
    }

    // 根据两端房间的迷雾状态决定是否绘制通道：
    //   - 当前房间的出口始终显示，对面可以在迷雾中；
    //   - 其他通道只有在两端房间都已显形时才显示。
    auto connectionVisible = [&](const Room* from, const Room* to,
                                 Direction dir) -> bool {
        if (!from || !to) return false;

        const Direction opposite = Room::opposite(dir);
        const bool fromExit = from->hasExit(dir);
        const bool toExit = to->hasExit(opposite);
        if (!fromExit && !toExit) return false;

        if (from->id == currentRoomId) return fromExit;
        if (to->id == currentRoomId) return toExit;

        return fromExit && toExit &&
               fog.isRoomRevealed(from->id) && fog.isRoomRevealed(to->id);
    };

    for (int y = minY; y <= maxY; ++y) {
        // 房间行：每个房间占 3 个字符，房间之间预留 3 个字符画横向通道
        for (int x = minX; x <= maxX; ++x) {
            const Room* room = map.getRoomAt(x, y);
            if (room && fog.isRoomRevealed(room->id)) {
                out << '[' << roomSymbol(map, *room, currentRoomId) << ']';
            } else {
                out << "   ";
            }

            if (x < maxX) {
                const Room* right = map.getRoomAt(x + 1, y);
                out << (connectionVisible(room, right, RIGHT) ? "───" : "   ");
            }
        }
        out << '\n';

        if (y == maxY) break;

        // 行间连接行：上下房间之间有通道时画竖线
        for (int x = minX; x <= maxX; ++x) {
            const Room* above = map.getRoomAt(x, y);
            const Room* below = map.getRoomAt(x, y + 1);
            out << (connectionVisible(above, below, DOWN) ? " │ " : "   ");
            if (x < maxX) out << "   ";
        }
        out << '\n';
    }

    out << "╚════════════════════════════════════╝\n";
    out << "  @ = 你   . = 空房间   M = 怪物   $ = 宝箱   S = 商人\n";
    out << "  ? = 谜题   B = Boss   > = 楼梯\n";
    out << "  ─│ = 通道（当前房间的出口始终显示，即使通向迷雾）\n";
}
