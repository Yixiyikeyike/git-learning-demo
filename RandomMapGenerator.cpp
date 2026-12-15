// ==========================================
//  RandomMapGenerator.cpp
//  职责：实现随机漫步地图生成算法
//  算法特点：
//    - 从起点随机漫步，逐步生成房间
//    - 天然保证所有房间连通（因为是逐步连接生成的）
//    - 额外环路连接增加可玩性
//    - 通过导演系统决定房间数量与事件类型
// ==========================================

#include "MapGenerator.h"
#include <cstdlib>
#include <set>
#include <algorithm>
#include <iostream>

class RandomMapGenerator : public IMapGenerator {
public:
    std::string getName() const override {
        return "RandomWalkGenerator";
    }

    DungeonMap* generate(int floorLevel, IDirectoSystem* director) override {
        DungeonMap* map = new DungeonMap();
        map->setFloorLevel(floorLevel);

        // 从导演系统获取本层房间数量
        int roomCount = director->getRoomCount(floorLevel);
        if (roomCount < 3) roomCount = 3;  // 最少3个房间

        // 记录已占用的坐标，防止重叠
        std::set<std::pair<int, int>> occupied;

        // 起点坐标
        int cx = 0, cy = 0;
        occupied.insert({cx, cy});

        // 创建起点房间（房间ID从0开始）
        Room* startRoom = map->addRoom(0, cx, cy);
        startRoom->eventType = RoomEventType::NONE;  // 起点无事件
        map->setStartRoom(0);

        int lastRoomId = 0;  // 上一个生成的房间ID
        int currentId = 1;   // 当前要生成的房间ID
        int failCount = 0;   // 连续失败计数（防止死循环）

        while (currentId < roomCount) {
            // 防止死循环：如果连续失败太多次，重置位置
            if (failCount > 50) {
                // 随机找一个已占用的坐标作为新的漫步起点
                auto it = occupied.begin();
                std::advance(it, rand() % occupied.size());
                cx = it->first;
                cy = it->second;
                failCount = 0;
            }

            // 随机选择一个方向
            int dir = rand() % 4;
            int nx = cx, ny = cy;

            switch (dir) {
                case 0: ny--; break;  // 上
                case 1: ny++; break;  // 下
                case 2: nx--; break;  // 左
                case 3: nx++; break;  // 右
            }

            // 检查目标位置是否已被占用
            if (occupied.find({nx, ny}) != occupied.end()) {
                failCount++;
                continue;  // 重试
            }

            // 位置可用，创建新房间
            occupied.insert({nx, ny});
            Room* newRoom = map->addRoom(currentId, nx, ny);

            // 通过导演系统决定事件类型
            int roll = director->rollEventType(floorLevel);
            newRoom->eventType = decideEventType(roll, floorLevel, currentId, roomCount);

            // 连接上一个房间和新房间
            map->connectRooms(lastRoomId, currentId, static_cast<Direction>(dir));

            // 额外环路连接：检查新房间的其他相邻方向是否已有房间
            // 如果有，以一定概率也连通，形成环路（增加可玩性）
            tryExtraConnections(map, currentId, nx, ny, occupied);

            // 更新状态
            cx = nx;
            cy = ny;
            lastRoomId = currentId;
            currentId++;
            failCount = 0;
        }

        // 设置楼梯房间（最后一个房间作为楼梯间）
        // 确保最后一层没有楼梯（由外部逻辑判断）
        Room* lastRoom = map->getRoom(roomCount - 1);
        if (lastRoom) {
            lastRoom->eventType = RoomEventType::STAIRS;
            map->setStairsRoom(roomCount - 1);
        }

        // 最终验证连通性
        if (!map->isAllReachable()) {
            std::cerr << "[警告] 地图生成后存在不可达房间，正在修复...\n";
            fixConnectivity(map);
        }

        return map;
    }

private:
    // 根据导演系统的随机值决定事件类型
    RoomEventType decideEventType(int roll, int floorLevel, int roomId, int totalRooms) const {
        // roll: 0-99，由导演系统根据玩家状态调整
        // 阈值可以根据层数动态调整
        
        // 第一层前几个房间偏向安全（新手保护）
        if (floorLevel == 1 && roomId < 3) {
            if (roll < 50) return RoomEventType::TREASURE;
            if (roll < 70) return RoomEventType::NONE;
            return RoomEventType::PUZZLE;
        }

        // 正常分布
        if (roll < 35) return RoomEventType::COMBAT;
        if (roll < 55) return RoomEventType::TREASURE;
        if (roll < 65) return RoomEventType::MERCHANT;
        if (roll < 75) return RoomEventType::PUZZLE;
        if (roll < 80) return RoomEventType::BOSS;  // 小概率精英怪
        
        return RoomEventType::NONE;
    }

    // 尝试额外连接（形成环路）
    void tryExtraConnections(DungeonMap* map, int roomId, int x, int y,
                             const std::set<std::pair<int, int>>& occupied) {
        // 四个方向的偏移
        int dx[] = {0, 0, -1, 1};
        int dy[] = {-1, 1, 0, 0};

        for (int dir = 0; dir < 4; ++dir) {
            int nx = x + dx[dir];
            int ny = y + dy[dir];

            // 检查该方向是否有已存在的房间
            if (occupied.find({nx, ny}) == occupied.end()) continue;

            // 找到该坐标对应的房间ID
            Room* neighbor = findRoomAt(map, nx, ny);
            if (!neighbor || neighbor->id == roomId) continue;

            // 检查是否已经连接
            Room* current = map->getRoom(roomId);
            if (current->hasExit(static_cast<Direction>(dir))) continue;

            // 30%概率额外连通（形成环路）
            if (rand() % 100 < 30) {
                map->connectRooms(roomId, neighbor->id, static_cast<Direction>(dir));
            }
        }
    }

    // 根据坐标查找房间
    Room* findRoomAt(DungeonMap* map, int x, int y) {
        int count = map->getRoomCount();
        for (int i = 0; i < count; ++i) {
            Room* room = map->getRoom(i);
            if (room && room->x == x && room->y == y) {
                return room;
            }
        }
        return nullptr;
    }

    // 修复连通性（兜底方案）
    // 如果发现不可达房间，强制连接它们到最近的可达房间
    void fixConnectivity(DungeonMap* map) {
        // 简化实现：找到所有不可达房间，强制连接到起点
        // 实际项目中可以用更智能的算法（如最小生成树）
        int count = map->getRoomCount();
        int startId = map->getStartRoomId();

        for (int i = 0; i < count; ++i) {
            Room* room = map->getRoom(i);
            if (!room) continue;

            // 检查是否与起点相邻，如果是则强制连接
            Room* start = map->getRoom(startId);
            if (!start) continue;

            int dx = room->x - start->x;
            int dy = room->y - start->y;

            // 曼哈顿距离为1表示相邻
            if (std::abs(dx) + std::abs(dy) == 1) {
                Direction dir;
                if (dx == 1) dir = RIGHT;
                else if (dx == -1) dir = LEFT;
                else if (dy == 1) dir = DOWN;
                else dir = UP;

                map->connectRooms(startId, i, dir);
            }
        }
    }
};