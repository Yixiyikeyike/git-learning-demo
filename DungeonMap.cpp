#include "DungeonMap.h"
#include <iostream>
#include <algorithm>

Room* DungeonMap::addRoom(int id, int x, int y) {
    Room* room = new Room();
    room->id = id;
    room->x = x;
    room->y = y;
    rooms.push_back(room);
    return room;
}

Room* DungeonMap::getRoom(int id) {
    if (id >= 0 && id < static_cast<int>(rooms.size()))
        return rooms[id];
    return nullptr;
}

const Room* DungeonMap::getRoom(int id) const {
    if (id >= 0 && id < static_cast<int>(rooms.size()))
        return rooms[id];
    return nullptr;
}

bool DungeonMap::connectRooms(int fromId, int toId, Direction dir) {
    Room* from = getRoom(fromId);
    Room* to = getRoom(toId);
    if (!from || !to) return false;

    from->connect(dir);
    to->connect(Room::opposite(dir));
    return true;
}

bool DungeonMap::isAllReachable() const {
    if (rooms.empty()) return true;

    // BFS 从起点出发，检查是否所有房间都可达
    std::set<int> visited;
    std::queue<int> q;
    q.push(startRoomId);
    visited.insert(startRoomId);

    while (!q.empty()) {
        int currentId = q.front();
        q.pop();
        const Room* current = getRoom(currentId);
        if (!current) continue;

        for (int dir = 0; dir < DIR_COUNT; ++dir) {
            if (!current->hasExit(static_cast<Direction>(dir))) continue;

            // 找到相邻房间（通过坐标计算）
            int nx = current->x, ny = current->y;
            switch (dir) {
                case UP: ny--; break;
                case DOWN: ny++; break;
                case LEFT: nx--; break;
                case RIGHT: nx++; break;
            }

            // 查找坐标为(nx, ny)的房间
            for (const auto* room : rooms) {
                if (room->x == nx && room->y == ny && visited.find(room->id) == visited.end()) {
                    visited.insert(room->id);
                    q.push(room->id);
                }
            }
        }
    }

    return visited.size() == rooms.size();
}

void DungeonMap::render(int currentRoomId) const {
    // 找到地图边界
    int minX = 999, maxX = -999, minY = 999, maxY = -999;
    for (const auto* room : rooms) {
        minX = std::min(minX, room->x);
        maxX = std::max(maxX, room->x);
        minY = std::min(minY, room->y);
        maxY = std::max(maxY, room->y);
    }

    // 简单字符画渲染
    std::cout << "\n╔══ 第 " << floorLevel << " 层地图 ══╗\n";
    for (int y = minY; y <= maxY; ++y) {
        for (int x = minX; x <= maxX; ++x) {
            bool found = false;
            for (const auto* room : rooms) {
                if (room->x == x && room->y == y) {
                    if (room->id == currentRoomId) {
                        std::cout << "[@]";  // 玩家位置
                    } else if (room->id == stairsRoomId) {
                        std::cout << "[>]";  // 楼梯
                    } else {
                        // 根据事件类型显示不同字符
                        switch (room->eventType) {
                            case RoomEventType::COMBAT:   std::cout << "[M]"; break;
                            case RoomEventType::TREASURE: std::cout << "[$]"; break;
                            case RoomEventType::MERCHANT: std::cout << "[$]"; break;
                            case RoomEventType::BOSS:     std::cout << "[B]"; break;
                            default:                      std::cout << "[.]"; break;
                        }
                    }
                    found = true;
                    break;
                }
            }
            if (!found) std::cout << "   ";
        }
        std::cout << "\n";
    }
    std::cout << "╚══════════════════╝\n";
    std::cout << "  @ = 你  M = 怪物  $ = 宝箱/商人  > = 楼梯  B = Boss\n";
}