#include "DungeonMap.h"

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

Room* DungeonMap::getRoomAt(int x, int y) {
    for (Room* room : rooms) {
        if (room && room->x == x && room->y == y) return room;
    }
    return nullptr;
}

const Room* DungeonMap::getRoomAt(int x, int y) const {
    for (const Room* room : rooms) {
        if (room && room->x == x && room->y == y) return room;
    }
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