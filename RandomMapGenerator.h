#pragma once
#include "MapGenerator.h"
#include <set>
#include <utility>

class Random;

// ============================================
// 随机漫步地图生成器
// 从起点随机漫步生成房间，保证房间连通
// 实现位于 RandomMapGenerator.cpp
// ============================================
class RandomMapGenerator : public IMapGenerator {
public:
    explicit RandomMapGenerator(Random& randomSource);

    std::string getName() const override;
    DungeonMap* generate(int floorLevel, IDirectoSystem* director) override;

private:
    Random& random;

    RoomEventType decideEventType(int roll, int floorLevel, int roomId, int totalRooms) const;
    void tryExtraConnections(DungeonMap* map, int roomId, int x, int y,
                             const std::set<std::pair<int, int>>& occupied);
    Room* findRoomAt(DungeonMap* map, int x, int y);
    void fixConnectivity(DungeonMap* map);
};
