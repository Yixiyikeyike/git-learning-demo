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
    // 只用已显形的房间计算显示边界，避免暴露整层地图的大小。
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

    auto revealedAt = [&](int x, int y) -> const Room* {
        const Room* room = map.getRoomAt(x, y);
        if (!room || !fog.isRoomRevealed(room->id)) return nullptr;
        return room;
    };

    auto connected = [](const Room* from, const Room* to, Direction dir) -> bool {
        if (!from || !to) return false;
        return from->hasExit(dir) && to->hasExit(Room::opposite(dir));
    };

    for (int y = minY; y <= maxY; ++y) {
        // 房间行：每个房间占 3 个字符，房间之间预留 3 个字符画横向连接
        for (int x = minX; x <= maxX; ++x) {
            const Room* room = revealedAt(x, y);
            if (room) {
                out << '[' << roomSymbol(map, *room, currentRoomId) << ']';
            } else {
                out << "   ";
            }

            if (x < maxX) {
                const Room* right = revealedAt(x + 1, y);
                out << (connected(room, right, RIGHT) ? "───" : "   ");
            }
        }
        out << '\n';

        if (y == maxY) break;

        // 行间连接行：只有上下两个房间都已显形且连通时才画竖线
        for (int x = minX; x <= maxX; ++x) {
            const Room* above = revealedAt(x, y);
            const Room* below = revealedAt(x, y + 1);
            out << (connected(above, below, DOWN) ? " │ " : "   ");
            if (x < maxX) out << "   ";
        }
        out << '\n';
    }

    out << "╚════════════════════════════════════╝\n";
    out << "  @ = 你   . = 空房间   M = 怪物   $ = 宝箱   S = 商人\n";
    out << "  ? = 谜题   B = Boss   > = 楼梯   ─│ = 已探索房间间的连接\n";
}
