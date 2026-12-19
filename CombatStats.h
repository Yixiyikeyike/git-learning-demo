#pragma once
#include <vector>

// ============================================
//  CombatStats.h
//  战斗基础数据类型与属性派生规则。
//
//  数据流：
//    等级 --(IAttributeGrowth)--> 三大基础属性
//         --(IDerivedStatCalculator)--> 派生的战斗数值
//         --> CombatPanel（运行时战斗面板）
//
//  实体只依赖抽象接口，玩家和怪物可以拥有不同的成长公式、
//  不同的属性转战斗数值公式，而无需修改实体或战斗引擎。
// ============================================

// 阵营
enum class Team {
    PLAYER,
    ENEMY
};

// 攻击属性
enum class DamageType {
    PHYSICAL,
    MAGICAL
};

// 技能作用范围
enum class SkillTargetScope {
    SINGLE,        // 单体
    RANDOM_MULTI,  // 每次命中随机选择一名敌人
    ALL            // 全体
};

// 战斗中可执行的行动
enum class ActionType {
    ATTACK,
    DEFEND,
    SKILL,
    FLEE
};

// 战斗结果（相对玩家）
enum class BattleOutcome {
    ONGOING,
    PLAYER_VICTORY,
    PLAYER_DEFEAT,
    ESCAPED
};

// 三大基础属性
struct PrimaryAttributes {
    int strength = 0;      // 力量
    int intelligence = 0;  // 智慧
    int agility = 0;       // 敏捷
};

// 由基础属性派生出的战斗数值
struct DerivedStats {
    int maxHp = 0;
    int maxMp = 0;
    int armor = 0;
    int magicResistance = 0;
    int attack = 0;
    int magicAttack = 0;
};

// 实体在战斗中的实时面板
struct CombatPanel {
    int maxHp = 0;
    int currentHp = 0;
    int maxMp = 0;
    int currentMp = 0;
    int armor = 0;
    int magicResistance = 0;
    int attack = 0;
    int magicAttack = 0;
};

// 状态效果对战斗面板的修正（正数增强，负数削弱）
struct StatModifier {
    int maxHp = 0;
    int maxMp = 0;
    int armor = 0;
    int magicResistance = 0;
    int attack = 0;
    int magicAttack = 0;
};

// 等级 -> 基础属性的成长公式
class IAttributeGrowth {
public:
    virtual ~IAttributeGrowth() = default;
    virtual PrimaryAttributes calculate(int level) const = 0;
};

// 线性成长：基础属性 + 每级成长 * (等级 - 1)
class LinearAttributeGrowth final : public IAttributeGrowth {
public:
    LinearAttributeGrowth(PrimaryAttributes base, PrimaryAttributes perLevel);

    PrimaryAttributes calculate(int level) const override;

private:
    PrimaryAttributes base;
    PrimaryAttributes perLevel;
};

// 基础属性 -> 派生战斗数值
class IDerivedStatCalculator {
public:
    virtual ~IDerivedStatCalculator() = default;
    virtual DerivedStats calculate(const PrimaryAttributes& attributes) const = 0;
};

// 默认派生公式，后续可以按职业/种族替换
class DefaultDerivedStatCalculator final : public IDerivedStatCalculator {
public:
    DerivedStats calculate(const PrimaryAttributes& attributes) const override;
};
