#pragma once
#include <vector>
#include <string>
#include <queue>
#include <set>
#include <cstdlib>

// 房间事件类型
enum class RoomEventType {
    NONE = 0,
    COMBAT,
    TREASURE,
    MERCHANT,
    PUZZLE,
    BOSS,
    STAIRS  // 楼梯（通往下一层）
};

// 方向枚举
enum Direction {
    UP = 0,
    DOWN = 1,
    LEFT = 2,
    RIGHT = 3,
    DIR_COUNT = 4
};

// 房间结构
struct Room {
    int id;
    int x, y;                     // 地图坐标（用于字符画渲染）
    RoomEventType eventType;
    bool exits[DIR_COUNT];        // 四个方向是否连通
    bool visited;                 // 寻路/遍历标记
    bool eventResolved;           // 房间事件是否已解决（如战斗胜利）

    Room() : id(0), x(0), y(0), eventType(RoomEventType::NONE),
             visited(false), eventResolved(false) {
        for (int i = 0; i < DIR_COUNT; ++i) exits[i] = false;
    }

    bool hasExit(Direction dir) const { return exits[dir]; }
    
    // 获取相反方向
    static Direction opposite(Direction dir) {
        switch (dir) {
            case UP: return DOWN;
            case DOWN: return UP;
            case LEFT: return RIGHT;
            case RIGHT: return LEFT;
            default: return dir;
        }
    }

    // 连接两个方向
    void connect(Direction dir) { exits[dir] = true; }
    void disconnect(Direction dir) { exits[dir] = false; }
};

// ============================================
// 地图类：管理一整个楼层的所有房间和连通关系
// ============================================
class DungeonMap {
private:
    int floorLevel;
    std::vector<Room*> rooms;
    int startRoomId;
    int stairsRoomId;  // 楼梯房间ID

public:
    DungeonMap() : floorLevel(0), startRoomId(0), stairsRoomId(-1) {}

    ~DungeonMap() {
        for (auto* r : rooms) delete r;
        rooms.clear();
    }

    // 禁止拷贝（防止指针重复释放）
    DungeonMap(const DungeonMap&) = delete;
    DungeonMap& operator=(const DungeonMap&) = delete;

    // ---- 基本操作 ----
    void setFloorLevel(int level) { floorLevel = level; }
    int getFloorLevel() const { return floorLevel; }
    
    Room* addRoom(int id, int x, int y);
    Room* getRoom(int id);
    const Room* getRoom(int id) const;
    Room* getRoomAt(int x, int y);
    const Room* getRoomAt(int x, int y) const;
    int getRoomCount() const { return static_cast<int>(rooms.size()); }
    
    void setStartRoom(int id) { startRoomId = id; }
    int getStartRoomId() const { return startRoomId; }
    void setStairsRoom(int id) { stairsRoomId = id; }
    int getStairsRoomId() const { return stairsRoomId; }

    // 连接两个房间（双向）
    bool connectRooms(int fromId, int toId, Direction dir);

    // 验证所有房间是否可达（BFS）
    bool isAllReachable() const;
};