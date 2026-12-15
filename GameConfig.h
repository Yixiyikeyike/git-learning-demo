#pragma once
#include <string>

// 游戏难度枚举
enum class Difficulty {
    EASY = 0,
    NORMAL = 1,
    HARD = 2,
    NIGHTMARE = 3
};

// 全局游戏配置（导演系统会读取这些参数）
struct GameConfig {
    Difficulty difficulty = Difficulty::NORMAL;
    int baseRoomCount = 10;       // 基础房间数
    float monsterSpawnRate = 0.4f;// 怪物生成率
    float treasureRate = 0.2f;    // 宝箱生成率
    int playerCurrentHp = 100;    // 玩家当前HP（导演系统参考）
    int playerMaxHp = 100;        // 玩家最大HP
    int playerLevel = 1;          // 玩家等级

    // 获取难度系数（用于导演系统计算）
    float getDifficultyMultiplier() const {
        switch (difficulty) {
            case Difficulty::EASY: return 0.7f;
            case Difficulty::NORMAL: return 1.0f;
            case Difficulty::HARD: return 1.4f;
            case Difficulty::NIGHTMARE: return 1.8f;
            default: return 1.0f;
        }
    }
};