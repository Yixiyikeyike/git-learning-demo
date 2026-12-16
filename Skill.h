#pragma once
#include "CombatStats.h"
#include <string>
#include <vector>

// ============================================
//  Skill.h
//  技能采用“数据表”设计：技能本身不携带行为，
//  战斗引擎读取 SkillDefinition 的字段完成结算。
//  实体的已学技能只保存技能ID，通过 SkillCatalog 查询数据。
// ============================================

namespace SkillIds {
constexpr const char* NORMAL_ATTACK = "normal_attack";
}

// 技能数据。部分字段为后续系统预留：
//   - statusIds：状态挂载，目前不结算
//   - guardPenetration：无视防御姿态的比例（0-100）
struct SkillDefinition {
    std::string id;
    std::string name;
    std::string description;

    int mpCost = 0;

    // 伤害公式：攻击力 * powerPercent / 100
    int powerPercent = 100;

    // 命中率（0-100）
    int hitRate = 100;

    // 属性与穿透
    DamageType damageType = DamageType::PHYSICAL;
    int physicalPenetration = 0;
    int magicPenetration = 0;
    int guardPenetration = 0;  // 0-100，穿透防御姿态的减伤

    // 作用范围与次数
    SkillTargetScope scope = SkillTargetScope::SINGLE;
    int hitCount = 1;

    // 预留：状态挂载（状态系统尚未实现）
    std::vector<std::string> statusIds;
};

// 技能数据表
class SkillCatalog {
public:
    void addSkill(SkillDefinition skill);

    const SkillDefinition* find(const std::string& id) const;
    const std::vector<SkillDefinition>& getAll() const { return skills; }

    // 内置技能表。目前只包含普通攻击，普通防御属于战斗行动而非技能。
    static const SkillCatalog& builtin();

private:
    std::vector<SkillDefinition> skills;
};
