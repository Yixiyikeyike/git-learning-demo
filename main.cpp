// ==========================================
//  main.cpp
//  职责：程序入口，组装各模块，演示地图生成
// ==========================================

#include <iostream>
#include <cstdlib>
#include <ctime>
#include <cerrno>
#include <climits>
#include <memory>
#include <string>
#include <vector>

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
#include "CombatSystem.h"
#include "CombatantFactory.h"
#include "CombatEntity.h"
#include "PlayerState.h"
#include "Random.h"
#include "CheatSystem.h"
#include "CharacterSystem.h"
#include "Page.h"
#include "PageApplication.h"
#include "TextUi.h"

namespace {

bool parseSeedValue(const char* text, unsigned int& seed) {
    if (!text || *text == '\0' || *text == '-') return false;

    errno = 0;
    char* end = nullptr;
    const unsigned long value = std::strtoul(text, &end, 10);
    if (errno != 0 || end == text || *end != '\0' ||
        value > static_cast<unsigned long>(UINT_MAX)) {
        return false;
    }

    seed = static_cast<unsigned int>(value);
    return true;
}

void printUsage(const char* program) {
    std::cerr << "用法: " << program << " [--seed <无符号整数>]\n"
              << "未指定 --seed 时使用当前时间戳作为随机种子。\n";
}

}  // namespace

// ==========================================
//  简易命令行交互
// ==========================================
void printGameInfo(const GameConfig& config, const PlayerState& player,
                   int floorLevel, int roomId) {
    const CombatEntity& actor = player.getActor();
    const CombatPanel& panel = actor.getPanel();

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
    
    std::cout << "\n│ HP: " << panel.currentHp << "/" << panel.maxHp
              << "  MP: " << panel.currentMp << "/" << panel.maxMp
              << "  等级: " << actor.getLevel()
              << "\n│ 金币: " << player.getGold()
              << "  物品: " << player.getTotalItemCount()
              << "  攻击: " << panel.attack
              << "  护甲: " << panel.armor
              << "\n│ 状态: ";

    const std::vector<std::string> statusNames = actor.getStatusNames();
    if (statusNames.empty()) {
        std::cout << "无";
    } else {
        for (std::size_t i = 0; i < statusNames.size(); ++i) {
            if (i > 0) std::cout << "、";
            std::cout << statusNames[i];
        }
    }
    std::cout << "\n└────────────────────────────────────┘\n";
}

// 把战斗实体的最新状态同步给导演系统
void syncDirector(DefaultDirectorSystem& director, const PlayerState& player) {
    const CombatEntity& actor = player.getActor();
    const CombatPanel& panel = actor.getPanel();
    director.updatePlayerState(panel.currentHp, panel.maxHp,
                               actor.getLevel(), player.getGold());
}

// ==========================================
//  主函数
// ==========================================
int main(int argc, char** argv) {
#ifdef _WIN32
    // 设置控制台UTF-8编码（解决中文乱码）
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
#endif

    // 默认使用当前时间戳作为种子，也支持 --seed <数字> 指定种子
    unsigned int seed = static_cast<unsigned int>(std::time(nullptr));
    for (int i = 1; i < argc; ++i) {
        const std::string argument = argv[i];
        if (argument == "--seed" || argument == "-s") {
            if (i + 1 >= argc || !parseSeedValue(argv[i + 1], seed)) {
                printUsage(argv[0]);
                return 1;
            }
            ++i;
        } else if (argument.rfind("--seed=", 0) == 0) {
            if (!parseSeedValue(argument.c_str() + 7, seed)) {
                printUsage(argv[0]);
                return 1;
            }
        } else if (argument == "--help" || argument == "-h") {
            printUsage(argv[0]);
            return 0;
        } else {
            printUsage(argv[0]);
            return 1;
        }
    }

    // 先进入页面流程：主菜单 -> 进入地牢 -> 新游戏 -> 角色选择 -> 角色面板
    CharacterSystem characterSystem;
    PageApplication pages(std::cin, std::cout, seed, characterSystem);
    pages.run(PageId::MainMenu);

    if (!pages.gameRequested()) {
        return 0;
    }

    std::unique_ptr<PlayerState> selectedPlayer = pages.takeSelectedPlayer();
    if (!selectedPlayer) {
        return 0;
    }

    // 整个游戏唯一的随机源：地图、导演、战斗、掉落和敌方 AI 都共享它。
    // 它在页面流程结束后才创建，页面导航不会消耗游戏随机序列。
    Random random(seed);

    // ---- 1. 初始化游戏配置 ----
    GameConfig config;
    config.difficulty = Difficulty::NORMAL;
    config.playerLevel = selectedPlayer->getActor().getLevel();

    // ---- 2. 创建玩家实体与战斗系统 ----
    PlayerState& player = *selectedPlayer;
    CheatSystem cheatSystem;

    DefaultDirectorSystem director(random);
    director.setConfig(config);
    syncDirector(director, player);
    CombatSystem combatSystem(director, random, SkillCatalog::builtin(),
                              std::cin, std::cout);

    // ---- 3. 创建地图生成器 ----
    RandomMapGenerator generator(random);

    // ---- 4. 生成并展示多层地图 ----
    // 地图不设层数上限，玩家可以一直向下探索，直到输入 Q 退出
    int currentFloor = 1;

    bool running = true;

    while (running) {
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
            TextUi::clearScreen();

            TextUi::printHeader(std::cout, random.getSeed());
            printGameInfo(config, player, currentFloor, currentRoomId);
            
            // 渲染地图（传入迷雾状态）
            AsciiMapRenderer::render(std::cout, *map, fog, currentRoomId);

            // 显示当前房间信息
            Room* currentRoom = map->getRoom(currentRoomId);
            std::cout << "\n【当前房间】\n";
            if (currentRoom->eventResolved) {
                std::cout << "  这个房间的事件已经解决。\n";
            } else {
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
            }

            // 显示可走方向
            std::cout << "\n可走方向: ";
            if (currentRoom->hasExit(UP)) std::cout << "[W]上 ";
            if (currentRoom->hasExit(DOWN)) std::cout << "[S]下 ";
            if (currentRoom->hasExit(LEFT)) std::cout << "[A]左 ";
            if (currentRoom->hasExit(RIGHT)) std::cout << "[D]右 ";
            std::cout << "\n";

            // 获取用户输入（支持多字符作弊码）
            std::cout << "\n请输入指令 (WASD移动 / N下一层 / Q退出 / 作弊: "
                      << CheatSystem::commandHint() << "): ";
            std::string command;
            if (!(std::cin >> command)) {
                std::cout << "\n输入已结束，退出游戏。\n";
                running = false;
                inFloor = false;
                delete map;
                break;
            }

            // 作弊码优先处理，被识别后不进入正常移动逻辑
            if (cheatSystem.handleCommand(command, player, std::cout)) {
                syncDirector(director, player);
                continue;
            }

            const char input = command.size() == 1 ? command[0] : '\0';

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

                    // 进入房间后触发事件
                    Room* newRoom = map->getRoom(currentRoomId);
                    if (newRoom->eventType == RoomEventType::COMBAT &&
                        !newRoom->eventResolved) {
                        const BattleOutcome outcome =
                            combatSystem.runEncounter(player, currentFloor);
                        syncDirector(director, player);

                        if (outcome == BattleOutcome::PLAYER_VICTORY) {
                            newRoom->eventResolved = true;
                        } else if (outcome == BattleOutcome::PLAYER_DEFEAT) {
                            running = false;
                            inFloor = false;
                            delete map;
                            continue;
                        }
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