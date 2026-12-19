#pragma once
#include "CombatStats.h"
#include "StatusEffect.h"
#include <memory>
#include <string>
#include <vector>

// ============================================
//  CombatEntity
//  玩家与怪物共用的战斗实体。
//
//  职责：
//    - 持有等级、经验、基础属性、战斗面板、已学技能；
//    - 通过注入的 IAttributeGrowth / IDerivedStatCalculator 计算数值；
//    - 管理生命/魔法变化和升级。
//
//  不负责：战斗流程、怪物生成、UI、掉落结算。
// ============================================
class CombatEntity {
public:
    CombatEntity(std::string name, Team team, int level,
                 std::unique_ptr<IAttributeGrowth> growth,
                 std::unique_ptr<IDerivedStatCalculator> statCalculator =
                     std::make_unique<DefaultDerivedStatCalculator>());

    CombatEntity(const CombatEntity&) = delete;
    CombatEntity& operator=(const CombatEntity&) = delete;
    CombatEntity(CombatEntity&&) = default;
    CombatEntity& operator=(CombatEntity&&) = default;

    const std::string& getName() const { return name; }
    Team getTeam() const { return team; }
    int getLevel() const { return level; }
    int getExperience() const { return experience; }
    int getExperienceToNextLevel() const { return 40 * level; }

    const PrimaryAttributes& getAttributes() const { return attributes; }
    const DerivedStats& getDerivedStats() const { return derived; }
    const CombatPanel& getPanel() const { return panel; }

    bool isAlive() const { return panel.currentHp > 0; }

    // 受到伤害，返回实际扣除的生命值
    int takeDamage(int amount);
    // 恢复生命值，返回实际恢复量
    int heal(int amount);
    // 恢复魔法值，返回实际恢复量
    int restoreMana(int amount);
    // 消耗魔法值；不足时返回 false 且不扣除
    bool spendMana(int amount);

    // 获得经验，返回本次提升的等级数；升级时会重新计算属性并回满状态
    int gainExperience(int amount);

    // 学会技能（保存技能ID，技能数据由 SkillCatalog 管理）
    bool learnSkill(const std::string& skillId);
    bool knowsSkill(const std::string& skillId) const;
    const std::vector<std::string>& getSkillIds() const { return skillIds; }

    // 状态（buff/debuff）管理
    bool addStatus(std::unique_ptr<StatusEffect> status);
    bool removeStatus(const std::string& statusId);
    bool hasStatus(const std::string& statusId) const;
    std::vector<std::string> getStatusNames() const;

private:
    void recalculateStats(bool restore);

    std::string name;
    Team team;
    int level = 1;
    int experience = 0;

    PrimaryAttributes attributes;
    DerivedStats derived;
    CombatPanel panel;

    std::unique_ptr<IAttributeGrowth> growth;
    std::unique_ptr<IDerivedStatCalculator> statCalculator;
    std::vector<std::string> skillIds;
    std::vector<std::unique_ptr<StatusEffect>> statuses;
};
