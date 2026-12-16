// ==========================================
//  CombatReward.cpp
// ==========================================

#include "CombatReward.h"
#include "CombatEntity.h"
#include "Random.h"
#include <algorithm>
#include <array>

BattleReward RewardSettlement::calculate(
    const std::vector<CombatEntity*>& defeatedEnemies,
    int floorLevel, Random& random) {
    BattleReward reward;

    int totalLevel = 0;
    int defeatedCount = 0;
    for (const CombatEntity* enemy : defeatedEnemies) {
        if (!enemy) continue;
        totalLevel += std::max(1, enemy->getLevel());
        ++defeatedCount;
    }
    if (defeatedCount == 0) return reward;

    // 经验与金币与怪物总等级挂钩
    reward.experience = totalLevel * 15 + random.nextInt(0, 4);
    reward.gold = totalLevel * 4 + random.nextInt(0, 3);

    // 每只怪物有概率掉落一件物品；层数越高掉率略高
    static const std::array<const char*, 4> dropNames = {
        "怪物精华", "粗糙兽皮", "魔力结晶", "生锈铁片"
    };
    const int dropChance = std::min(80, 50 + std::max(0, floorLevel) * 5);

    for (int i = 0; i < defeatedCount; ++i) {
        if (!random.chance(dropChance)) continue;

        const std::string name =
            dropNames[static_cast<std::size_t>(
                random.nextInt(0, static_cast<int>(dropNames.size()) - 1))];

        bool merged = false;
        for (LootDrop& drop : reward.drops) {
            if (drop.name == name) {
                ++drop.quantity;
                merged = true;
                break;
            }
        }
        if (!merged) {
            reward.drops.push_back(LootDrop{name, 1});
        }
    }

    return reward;
}

int RewardSettlement::apply(PlayerState& player, const BattleReward& reward) {
    const int levelsGained = player.getActor().gainExperience(reward.experience);
    player.addGold(reward.gold);
    for (const LootDrop& drop : reward.drops) {
        player.addLoot(drop);
    }
    return levelsGained;
}
