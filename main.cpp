// ==========================================
//  main.cpp - 地牢探险 v0.1
//  主号职责：框架搭建、核心循环、基础数据结构
//  副号职责：拓展类（怪物、网络、新物品等）
// ==========================================

#include <iostream>
#include <vector>
#include <string>
#include <cstdlib>
#include <ctime>

// --- 平台兼容：解决 Windows 终端中文乱码 ---
#ifdef _WIN32
#include <windows.h>
#endif

// ==========================================
//  模块：物品系统 (主号维护)
//  副号拓展建议：继承 Item 派生出 Weapon, Armor, Consumable 等
// ==========================================
class Item {
protected:
    std::string name;
    int value;
public:
    Item(std::string n = "未知物品", int v = 0) : name(n), value(v) {}
    virtual ~Item() = default;  // 虚析构，为副号继承做准备

    std::string getName() const { return name; }
    int getValue() const { return value; }

    // 虚函数：不同物品子类可以重写此方法实现不同使用效果
    virtual void use() {
        std::cout << "[物品] 使用了 " << name << std::endl;
    }
};

// ==========================================
//  模块：实体系统 (主号维护基础，副号拓展 Monster)
// ==========================================
class Entity {
protected:
    std::string name;
    int hp;
    int maxHp;
    int attack;
public:
    Entity(std::string n, int h, int a) 
        : name(n), hp(h), maxHp(h), attack(a) {}
    virtual ~Entity() = default;

    std::string getName() const { return name; }
    int getHp() const { return hp; }
    int getAttack() const { return attack; }
    bool isAlive() const { return hp > 0; }

    void takeDamage(int dmg) {
        hp -= dmg;
        if (hp < 0) hp = 0;
        std::cout << name << " 受到 " << dmg << " 点伤害，剩余 HP: " << hp << std::endl;
    }

    virtual void attackTarget(Entity& target) {
        target.takeDamage(attack);
    }
};

// ==========================================
//  模块：玩家 (主号维护)
// ==========================================
class Player : public Entity {
private:
    std::vector<Item*> inventory;  // 用指针存储，支持多态（副号可派生子类）
    int gold;

public:
    Player(std::string n) : Entity(n, 100, 10), gold(50) {
        // 初始装备（用 new 分配，副号后续可替换为派生类）
        inventory.push_back(new Item("生锈的铁剑", 5));
        inventory.push_back(new Item("破旧皮甲", 2));
    }

    ~Player() {
        for (auto* item : inventory) delete item;
        inventory.clear();
    }

    void addItem(Item* item) {
        inventory.push_back(item);
        std::cout << "[系统] 获得: " << item->getName() << std::endl;
    }

    void showInventory() const {
        std::cout << "\n--- " << name << " 的背包 (" << inventory.size() << " 件) ---\n";
        for (size_t i = 0; i < inventory.size(); ++i) {
            std::cout << " [" << i << "] " << inventory[i]->getName() 
                      << " (价值:" << inventory[i]->getValue() << ")\n";
        }
        std::cout << " 金币: " << gold << "\n";
        std::cout << "--------------------------------\n";
    }

    void showStatus() const {
        std::cout << "\n╔══════ 角色状态 ══════╗\n";
        std::cout << "  姓名: " << name << "\n";
        std::cout << "  HP:   " << hp << " / " << maxHp << "\n";
        std::cout << "  ATK:  " << attack << "\n";
        std::cout << "  金币: " << gold << "\n";
        std::cout << "╚══════════════════════╝\n";
    }
};

// ==========================================
//  模块：房间系统 (主号维护框架，副号拓展事件)
// ==========================================
class Room {
public:
    enum class EventType { NONE, COMBAT, TREASURE, MERCHANT, PUZZLE };

private:
    int id;
    std::string description;
    EventType eventType;
    // 四个方向的连通性：上、下、左、右
    bool exits[4]; // [0]=上 [1]=下 [2]=左 [3]=右

public:
    Room(int i, std::string desc) : id(i), description(desc) {
        eventType = static_cast<EventType>(rand() % 5);
        // 随机生成连通方向（至少有一个方向连通）
        for (int d = 0; d < 4; ++d) {
            exits[d] = (rand() % 100 < 60); // 60% 概率有门
        }
        // 保证至少一个方向可走
        if (!exits[0] && !exits[1] && !exits[2] && !exits[3]) {
            exits[rand() % 4] = true;
        }
    }

    int getId() const { return id; }
    EventType getEventType() const { return eventType; }
    bool hasExit(int dir) const { return exits[dir]; }

    void showExits() const {
        std::cout << "  出口: ";
        if (exits[0]) std::cout << "[↑] ";
        if (exits[1]) std::cout << "[↓] ";
        if (exits[2]) std::cout << "[←] ";
        if (exits[3]) std::cout << "[→] ";
        std::cout << std::endl;
    }
};

// ==========================================
//  模块：游戏引擎 (主号维护主循环)
//  副号拓展建议：
//    - 新建 combat.cpp 实现战斗逻辑
//    - 新建 network.cpp 实现 Socket 通信
//    - 新建 events.cpp 实现各类房间事件
// ==========================================
class GameEngine {
private:
    Player* player;
    std::vector<Room*> dungeonMap;
    int currentRoomId;
    bool running;

public:
    GameEngine() : player(nullptr), currentRoomId(0), running(false) {}

    void init() {
        srand(static_cast<unsigned int>(time(nullptr)));
        player = new Player("勇者");
        
        // 生成 8 个初始房间
        for (int i = 0; i < 8; ++i) {
            dungeonMap.push_back(new Room(i, "阴暗的地牢房间"));
        }
        running = true;
        std::cout << "地牢生成完毕，共 " << dungeonMap.size() << " 个房间。\n";
    }

    void run() {
        if (!player) return;
        
        while (running) {
            showMainMenu();
        }
        
        std::cout << "\n再见，冒险者！\n";
    }

    ~GameEngine() {
        delete player;
        for (auto* room : dungeonMap) delete room;
        dungeonMap.clear();
    }

private:
    void showMainMenu() {
        std::cout << "\n┌─────────────────────┐\n";
        std::cout << "│   简易地牢探险 v0.1  │\n";
        std::cout << "├─────────────────────┤\n";
        std::cout << "│ 1. 查看状态          │\n";
        std::cout << "│ 2. 查看背包          │\n";
        std::cout << "│ 3. 探索房间          │\n";
        std::cout << "│ 4. 移动              │\n";
        std::cout << "│ 5. 退出游戏          │\n";
        std::cout << "└─────────────────────┘\n";
        std::cout << "请选择: ";

        int choice;
        std::cin >> choice;

        switch (choice) {
            case 1: player->showStatus(); break;
            case 2: player->showInventory(); break;
            case 3: exploreCurrentRoom(); break;
            case 4: move(); break;
            case 5: running = false; break;
            default: std::cout << "无效输入。\n";
        }
    }

    void exploreCurrentRoom() {
        Room* room = dungeonMap[currentRoomId];
        std::cout << "\n>> 房间 #" << room->getId() << std::endl;
        room->showExits();

        switch (room->getEventType()) {
            case Room::EventType::COMBAT:
                std::cout << "!! 这里有一只怪物！(战斗系统待副号拓展...)\n";
                break;
            case Room::EventType::TREASURE:
                std::cout << "发现一个宝箱！(获得金币)\n";
                break;
            case Room::EventType::MERCHANT:
                std::cout << "这里有个神秘商人。(商店系统待副号拓展...)\n";
                break;
            case Room::EventType::PUZZLE:
                std::cout << "墙上有一道谜题。(谜题系统待副号拓展...)\n";
                break;
            default:
                std::cout << "这里空无一物。\n";
        }
    }

    void move() {
        Room* room = dungeonMap[currentRoomId];
        std::cout << "\n选择方向: 1.上 2.下 3.左 4.右\n";
        int dir;
        std::cin >> dir;
        dir--; // 转为 0-indexed

        if (dir < 0 || dir > 3) {
            std::cout << "无效方向。\n";
            return;
        }
        if (!room->hasExit(dir)) {
            std::cout << "这个方向没有门！\n";
            return;
        }

        // 简单模拟：随机跳转到另一个房间
        int nextRoom = rand() % dungeonMap.size();
        currentRoomId = nextRoom;
        std::cout << "你来到了房间 #" << currentRoomId << "。\n";
        exploreCurrentRoom();
    }
};

// ==========================================
//  入口
// ==========================================
int main() {
#ifdef _WIN32
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
#endif

    std::cout << "=== 简易地牢探险 v0.1 (STL 演示版) ===\n";

    GameEngine game;
    game.init();
    game.run();

    return 0;
}