#include "DirectorSystem.h"
#include <cstdlib>
#include <algorithm>
#include <cmath>

// ============================================
// 默认导演系统实现
// 核心思想：根据玩家状态 + 难度参数，动态调整随机数的"偏向"
// 类似求生之路2的AI Director
// ============================================
class DefaultDirectorSystem : public IDirectoSystem {
private:
    GameConfig config;
    int playerHp;
    int playerMaxHp;
    int playerLevel;
    int playerGold;

    // 内部工具：带种子的随机数
    int randomInt(int min, int max) const {
        if (min >= max) return min;
        return min + (rand() % (max - min + 1));
    }

    // 计算玩家生命值比例 (0.0 ~ 1.0)
    float getHpRatio() const {
        if (playerMaxHp <= 0) return 0.0f;
        return static_cast<float>(playerHp) / static_cast<float>(playerMaxHp);
    }

public:
    DefaultDirectorSystem() 
        : playerHp(100), playerMaxHp(100), playerLevel(1), playerGold(0) {}

    void setConfig(const GameConfig& cfg) { config = cfg; }

    // ---- 接口实现 ----

    int getRoomCount(int floorLevel) const override {
        // 基础房间数 + 层数加成，再乘以难度系数
        float diffMult = config.getDifficultyMultiplier();
        int base = config.baseRoomCount + floorLevel * 2;
        int adjusted = static_cast<int>(base * diffMult);
        // 加入少量随机波动
        return adjusted + randomInt(-2, 2);
    }

    int rollEventType(int floorLevel) const override {
        // 返回 0-99 的随机值
        // 调用方根据阈值判断事件类型
        // 导演系统可以通过调整随机范围来"偏向"某种事件
        //
        // 例如：玩家HP低于30%时，增加宝箱概率
        // 实现方式：缩小返回范围的上界，使宝箱阈值更容易命中
        
        float hpRatio = getHpRatio();
        int roll = randomInt(0, 99);

        // 如果玩家濒死（HP < 30%），有40%概率强制返回低值（偏向宝箱/治疗）
        if (hpRatio < 0.3f && randomInt(0, 99) < 40) {
            roll = randomInt(0, 20); // 强制偏向宝箱区间
        }

        // 高难度下，怪物事件概率增加
        if (config.difficulty >= Difficulty::HARD) {
            roll = std::min(roll + 10, 99); // 偏向高值（战斗区间）
        }

        return roll;
    }

    int getTreasureItemCount() const override {
        // 核心导演逻辑：玩家越虚弱，宝箱里恢复类道具越多
        float hpRatio = getHpRatio();
        int baseCount = randomInt(1, 3);

        if (hpRatio < 0.2f) {
            // 濒死：大幅增加恢复道具
            baseCount += randomInt(2, 4);
        } else if (hpRatio < 0.5f) {
            // 半血：适度增加
            baseCount += randomInt(1, 2);
        }

        // 难度越高，道具总量越少（但恢复比例不变）
        float diffMult = config.getDifficultyMultiplier();
        return std::max(1, static_cast<int>(baseCount / diffMult));
    }

    float getMonsterStrengthModifier() const override {
        // 玩家越强，怪物越强（动态难度）
        float levelFactor = 1.0f + (playerLevel - 1) * 0.1f;
        return config.getDifficultyMultiplier() * levelFactor;
    }

    float getMerchantPriceModifier() const override {
        // 玩家越有钱，商人越贵
        float goldFactor = 1.0f + (playerGold / 500.0f);
        return config.getDifficultyMultiplier() * goldFactor;
    }

    void updatePlayerState(int currentHp, int maxHp, int level, int gold) override {
        playerHp = currentHp;
        playerMaxHp = maxHp;
        playerLevel = level;
        playerGold = gold;
    }
};