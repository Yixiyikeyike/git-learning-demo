#pragma once
#include "StatusEffect.h"

// 作弊状态的ID，供作弊系统查询/切换
namespace CheatStatusIds {
constexpr const char* INVINCIBLE = "cheat.invincible";
constexpr const char* INSTANT_KILL = "cheat.instant_kill";
}

// 无敌：大幅提升生命上限与护甲
class InvincibleStatus final : public StatusEffect {
public:
    InvincibleStatus();
    StatModifier getModifier(const CombatEntity& owner) const override;
};

// 秒杀：大幅提升魔法上限与攻击力（物理/魔法攻击同时提升）
class InstantKillStatus final : public StatusEffect {
public:
    InstantKillStatus();
    StatModifier getModifier(const CombatEntity& owner) const override;
};
