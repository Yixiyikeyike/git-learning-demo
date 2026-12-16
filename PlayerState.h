#pragma once
#include "CombatEntity.h"
#include <memory>
#include <string>
#include <vector>

// 掉落物/背包物品
struct LootDrop {
    std::string name;
    int quantity = 0;
};

// ============================================
//  PlayerState
//  玩家专有的战役状态：战斗实体 + 金币 + 背包。
//  把这些内容与 CombatEntity 分开，避免怪物实体被迫
//  携带玩家才需要的金币、背包字段。
// ============================================
class PlayerState {
public:
    explicit PlayerState(std::unique_ptr<CombatEntity> combatant);

    PlayerState(const PlayerState&) = delete;
    PlayerState& operator=(const PlayerState&) = delete;

    CombatEntity& getActor() { return *actor; }
    const CombatEntity& getActor() const { return *actor; }

    int getGold() const { return gold; }
    void addGold(int amount);

    void addLoot(const LootDrop& drop);
    const std::vector<LootDrop>& getInventory() const { return inventory; }

    int getTotalItemCount() const;

private:
    std::unique_ptr<CombatEntity> actor;
    int gold = 0;
    std::vector<LootDrop> inventory;
};
