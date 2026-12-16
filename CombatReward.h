#pragma once
#include "PlayerState.h"
#include <vector>

class CombatEntity;
class Random;

// 一次战斗的奖励
struct BattleReward {
    int experience = 0;
    int gold = 0;
    std::vector<LootDrop> drops;
};

// ============================================
//  RewardSettlement
//  战斗结束后计算并发放奖励。与战斗流程解耦，
//  掉落表/公式以后可以独立调整。
// ============================================
class RewardSettlement {
public:
    static BattleReward calculate(
        const std::vector<CombatEntity*>& defeatedEnemies,
        int floorLevel, Random& random);

    // 发放经验、金币、掉落；返回升级次数
    static int apply(PlayerState& player, const BattleReward& reward);
};
