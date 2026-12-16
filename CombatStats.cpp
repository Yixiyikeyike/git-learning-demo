// ==========================================
//  CombatStats.cpp
//  属性成长与派生战斗数值的默认实现
// ==========================================

#include "CombatStats.h"

LinearAttributeGrowth::LinearAttributeGrowth(PrimaryAttributes baseAttributes,
                                             PrimaryAttributes perLevelGrowth)
    : base(baseAttributes), perLevel(perLevelGrowth) {}

PrimaryAttributes LinearAttributeGrowth::calculate(int level) const {
    const int safeLevel = level > 0 ? level : 1;
    const int steps = safeLevel - 1;

    PrimaryAttributes result;
    result.strength = base.strength + perLevel.strength * steps;
    result.intelligence = base.intelligence + perLevel.intelligence * steps;
    result.agility = base.agility + perLevel.agility * steps;
    return result;
}

DerivedStats DefaultDerivedStatCalculator::calculate(
    const PrimaryAttributes& attributes) const {
    DerivedStats stats;

    // 生命值 = 100 + 25 * 力量
    stats.maxHp = 100 + 25 * attributes.strength;
    // 魔法值 = 50 + 10 * 智慧
    stats.maxMp = 50 + 10 * attributes.intelligence;
    // 护甲与魔法抗性分别偏向敏捷、智慧
    stats.armor = 2 + attributes.agility / 2 + attributes.intelligence / 4;
    stats.magicResistance = 2 + attributes.intelligence / 2 + attributes.agility / 4;
    // 物理攻击偏向力量，魔法攻击偏向智慧
    stats.attack = 10 + 5 * attributes.strength + attributes.agility / 2;
    stats.magicAttack = 10 + 5 * attributes.intelligence + attributes.agility / 4;

    return stats;
}
