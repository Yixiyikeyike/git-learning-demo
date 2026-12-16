// ==========================================
//  main.cpp
//  职责：程序入口，组装各模块，演示地图生成
// ==========================================

#include <iostream>
#include <cstdlib>
#include <ctime>

#ifdef _WIN32
#include <windows.h>  // Windows API，用于设置UTF-8编码
#endif

// 项目头文件
#include "GameConfig.h"
#include "DirectorSystem.h"
#include "DungeonMap.h"
#include "MapGenerator.h"
#include "RandomMapGenerator.h"
#include "FogOfWar.h"
#include "AsciiMapRenderer.h"

// ==========================================
//  简易命令行交互
// ==========================================
void printHeader() {
    std::cout << "╔════════════════════════════════════╗\n";
    std::cout << "║     简易地牢探险 v0.1 (STL 演示版)    ║\n";
    std::cout << "╚════════════════════════════════════╝\n\n";
}

// 清屏：Windows 用 cls，Linux/WSL 用 clear
void clearScreen() {
#ifdef _WIN32
    int result = system("cls");
#else
    int result = system("clear");
#endif
    (void)result;  // 清屏失败不影响游戏继续运行
}

void printGameInfo(const GameConfig& config, int floorLevel, int roomId) {
    std::cout << "┌─ 状态 ─────────────────────────────┐\n";
    std::cout << "│ 层数: " << floorLevel 
              << "  房间: " << roomId 
              << "  难度: ";
    
    switch (config.difficulty) {
        case Difficulty::EASY:      std::cout << "简单"; break;
        case Difficulty::NORMAL:    std::cout << "普通"; break;
        case Difficulty::HARD:      std::cout << "困难"; break;
        case Difficulty::NIGHTMARE: std::cout << "噩梦"; break;
    }
    
    std::cout << "\n│ HP: " << config.playerCurrentHp 
              << "/" << config.playerMaxHp
              << "  等级: " << config.playerLevel
              << "\n└────────────────────────────────────┘\n";
}

// 模拟玩家状态变化（演示导演系统效果）
void simulatePlayerDamage(GameConfig& config, int damage) {
    config.playerCurrentHp -= damage;
    if (config.playerCurrentHp < 0) config.playerCurrentHp = 0;
}

// ==========================================
//  主函数
// ==========================================
int main() {
#ifdef _WIN32
    // 设置控制台UTF-8编码（解决中文乱码）
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
#endif

    // 初始化随机种子
    srand(static_cast<unsigned int>(time(nullptr)));

    printHeader();

    // ---- 1. 初始化游戏配置 ----
    GameConfig config;
    config.difficulty = Difficulty::NORMAL;
    config.playerCurrentHp = 100;
    config.playerMaxHp = 100;
    config.playerLevel = 1;

    // ---- 2. 创建导演系统 ----
    DefaultDirectorSystem director;
    director.setConfig(config);
    director.updatePlayerState(
        config.playerCurrentHp, 
        config.playerMaxHp, 
        config.playerLevel, 
        0  // 初始金币
    );

    // ---- 3. 创建地图生成器 ----
    RandomMapGenerator generator;

    // ---- 4. 生成并展示多层地图 ----
    int currentFloor = 1;
    const int MAX_FLOOR = 3;  // 演示3层

    bool running = true;

    while (running && currentFloor <= MAX_FLOOR) {
        // 生成当前层地图
        DungeonMap* map = generator.generate(currentFloor, &director);

        // 进入房间（从起点开始），只有进入过的房间才会显形
        int currentRoomId = map->getStartRoomId();
        FogOfWar fog(*map);
        fog.onPlayerEnterRoom(currentRoomId);

        // 简单的主循环：显示地图，等待用户输入
        bool inFloor = true;
        while (inFloor) {
            // 清屏
            clearScreen();

            printHeader();
            printGameInfo(config, currentFloor, currentRoomId);
            
            // 渲染地图（传入迷雾状态）
            AsciiMapRenderer::render(std::cout, *map, fog, currentRoomId);

            // 显示当前房间信息
            Room* currentRoom = map->getRoom(currentRoomId);
            std::cout << "\n【当前房间】\n";
            switch (currentRoom->eventType) {
                case RoomEventType::NONE:
                    std::cout << "  这是一个空房间。\n";
                    break;
                case RoomEventType::COMBAT:
                    std::cout << "  ⚔️  这里有一只怪物！准备战斗！\n";
                    break;
                case RoomEventType::TREASURE:
                    std::cout << "  💰 你发现了一个宝箱！\n";
                    break;
                case RoomEventType::MERCHANT:
                    std::cout << "  🛒 这里有一个商人。\n";
                    break;
                case RoomEventType::PUZZLE:
                    std::cout << "  🧩 这里有一个谜题需要解开。\n";
                    break;
                case RoomEventType::BOSS:
                    std::cout << "  💀 强大的精英怪出现了！\n";
                    break;
                case RoomEventType::STAIRS:
                    std::cout << "  🪜 你找到了通往下一层的楼梯！\n";
                    break;
            }

            // 显示可走方向
            std::cout << "\n可走方向: ";
            if (currentRoom->hasExit(UP)) std::cout << "[W]上 ";
            if (currentRoom->hasExit(DOWN)) std::cout << "[S]下 ";
            if (currentRoom->hasExit(LEFT)) std::cout << "[A]左 ";
            if (currentRoom->hasExit(RIGHT)) std::cout << "[D]右 ";
            std::cout << "\n";

            // 获取用户输入
            std::cout << "\n请输入指令 (WASD移动 / N下一层 / Q退出): ";
            char input;
            std::cin >> input;

            // 处理输入
            Direction moveDir;
            bool validMove = false;

            switch (input) {
                case 'w': case 'W':
                    moveDir = UP;
                    validMove = currentRoom->hasExit(UP);
                    break;
                case 's': case 'S':
                    moveDir = DOWN;
                    validMove = currentRoom->hasExit(DOWN);
                    break;
                case 'a': case 'A':
                    moveDir = LEFT;
                    validMove = currentRoom->hasExit(LEFT);
                    break;
                case 'd': case 'D':
                    moveDir = RIGHT;
                    validMove = currentRoom->hasExit(RIGHT);
                    break;
                case 'n': case 'N':
                    if (currentRoom->eventType == RoomEventType::STAIRS) {
                        currentFloor++;
                        inFloor = false;
                        delete map;  // 释放当前层地图
                        if (currentFloor > MAX_FLOOR) {
                            std::cout << "\n🎉 恭喜！你完成了所有层数的探险！\n";
                            running = false;
                        }
                        continue;
                    } else {
                        std::cout << "  这里没有楼梯！\n";
                        std::cin.get();  // 等待回车
                        continue;
                    }
                case 'q': case 'Q':
                    running = false;
                    inFloor = false;
                    delete map;
                    continue;
                default:
                    std::cout << "  无效指令！\n";
                    std::cin.get();
                    continue;
            }

            // 执行移动
            if (validMove) {
                // 找到目标房间
                int nx = currentRoom->x, ny = currentRoom->y;
                switch (moveDir) {
                    case UP: ny--; break;
                    case DOWN: ny++; break;
                    case LEFT: nx--; break;
                    case RIGHT: nx++; break;
                    default: break;
                }

                // 查找目标房间ID
                Room* targetRoom = map->getRoomAt(nx, ny);
                int targetRoomId = targetRoom ? targetRoom->id : -1;

                if (targetRoomId >= 0) {
                    currentRoomId = targetRoomId;
                    fog.onPlayerEnterRoom(currentRoomId);

                    // 模拟进入房间的事件
                    Room* newRoom = map->getRoom(currentRoomId);
                    if (newRoom->eventType == RoomEventType::COMBAT) {
                        // 模拟战斗伤害
                        int damage = 10 + rand() % 15;
                        simulatePlayerDamage(config, damage);
                        director.updatePlayerState(
                            config.playerCurrentHp,
                            config.playerMaxHp,
                            config.playerLevel,
                            0
                        );
                        std::cout << "\n⚔️  战斗！你受到了 " << damage << " 点伤害！\n";
                        std::cout << "按回车继续...";
                        std::cin.get();
                    } else if (newRoom->eventType == RoomEventType::TREASURE) {
                        // 导演系统决定宝箱内容
                        int itemCount = director.getTreasureItemCount();
                        std::cout << "\n💰 打开宝箱，获得 " << itemCount << " 件物品！\n";
                        std::cout << "按回车继续...";
                        std::cin.get();
                    }
                }
            } else if (input != 'n' && input != 'N' && input != 'q' && input != 'Q') {
                std::cout << "  这个方向没有路！\n";
                std::cin.get();
            }
        }
    }

    std::cout << "\n感谢游玩！再见！\n";
    return 0;
}