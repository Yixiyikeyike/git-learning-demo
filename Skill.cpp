// ==========================================
//  Skill.cpp
// ==========================================

#include "Skill.h"
#include <algorithm>

void SkillCatalog::addSkill(SkillDefinition skill) {
    if (skill.id.empty()) return;

    // 同ID覆盖，方便后续从配置表加载/热更新
    auto it = std::find_if(skills.begin(), skills.end(),
                           [&](const SkillDefinition& existing) {
                               return existing.id == skill.id;
                           });
    if (it != skills.end()) {
        *it = std::move(skill);
    } else {
        skills.push_back(std::move(skill));
    }
}

const SkillDefinition* SkillCatalog::find(const std::string& id) const {
    auto it = std::find_if(skills.begin(), skills.end(),
                           [&](const SkillDefinition& skill) {
                               return skill.id == id;
                           });
    return it != skills.end() ? &(*it) : nullptr;
}

const SkillCatalog& SkillCatalog::builtin() {
    static const SkillCatalog catalog = [] {
        SkillCatalog result;

        SkillDefinition normalAttack;
        normalAttack.id = SkillIds::NORMAL_ATTACK;
        normalAttack.name = "普通攻击";
        normalAttack.description = "对单个敌人造成一次物理伤害。";
        normalAttack.mpCost = 0;
        normalAttack.powerPercent = 100;
        normalAttack.hitRate = 100;
        normalAttack.damageType = DamageType::PHYSICAL;
        normalAttack.scope = SkillTargetScope::SINGLE;
        normalAttack.hitCount = 1;
        result.addSkill(normalAttack);

        return result;
    }();
    return catalog;
}
