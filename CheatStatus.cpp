// ==========================================
//  CheatStatus.cpp
//  调试用作弊状态：通过修改战斗面板实现，
//  不修改 CombatEntity 的正常成长和战斗规则。
// ==========================================

#include "CheatStatus.h"

namespace {
constexpr int kInvincibleMaxHpBonus = 1000000;
constexpr int kInvincibleArmorBonus = 100000;

constexpr int kInstantKillMaxMpBonus = 100000;
constexpr int kInstantKillAttackBonus = 1000000;
}  // namespace

InvincibleStatus::InvincibleStatus()
    : StatusEffect(CheatStatusIds::INVINCIBLE, "无敌") {}

StatModifier InvincibleStatus::getModifier(const CombatEntity& owner) const {
    (void)owner;

    StatModifier modifier;
    modifier.maxHp = kInvincibleMaxHpBonus;
    modifier.armor = kInvincibleArmorBonus;
    return modifier;
}

InstantKillStatus::InstantKillStatus()
    : StatusEffect(CheatStatusIds::INSTANT_KILL, "秒杀") {}

StatModifier InstantKillStatus::getModifier(const CombatEntity& owner) const {
    (void)owner;

    StatModifier modifier;
    modifier.maxMp = kInstantKillMaxMpBonus;
    modifier.attack = kInstantKillAttackBonus;
    modifier.magicAttack = kInstantKillAttackBonus;
    return modifier;
}
