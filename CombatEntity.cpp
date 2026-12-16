// ==========================================
//  CombatEntity.cpp
// ==========================================

#include "CombatEntity.h"
#include <algorithm>

CombatEntity::CombatEntity(std::string entityName, Team entityTeam, int entityLevel,
                           std::unique_ptr<IAttributeGrowth> growthFormula,
                           std::unique_ptr<IDerivedStatCalculator> calculator)
    : name(std::move(entityName)),
      team(entityTeam),
      level(entityLevel > 0 ? entityLevel : 1),
      growth(std::move(growthFormula)),
      statCalculator(std::move(calculator)) {
    recalculateStats(true);
}

void CombatEntity::recalculateStats(bool restore) {
    attributes = growth ? growth->calculate(level) : PrimaryAttributes{};
    derived = statCalculator ? statCalculator->calculate(attributes) : DerivedStats{};

    panel.maxHp = derived.maxHp;
    panel.maxMp = derived.maxMp;
    panel.armor = derived.armor;
    panel.magicResistance = derived.magicResistance;
    panel.attack = derived.attack;
    panel.magicAttack = derived.magicAttack;

    if (restore) {
        panel.currentHp = panel.maxHp;
        panel.currentMp = panel.maxMp;
    } else {
        panel.currentHp = std::min(panel.currentHp, panel.maxHp);
        panel.currentMp = std::min(panel.currentMp, panel.maxMp);
    }
}

int CombatEntity::takeDamage(int amount) {
    if (amount <= 0 || !isAlive()) return 0;

    const int actual = std::min(amount, panel.currentHp);
    panel.currentHp -= actual;
    return actual;
}

int CombatEntity::heal(int amount) {
    if (amount <= 0 || !isAlive()) return 0;

    const int actual = std::min(amount, panel.maxHp - panel.currentHp);
    panel.currentHp += actual;
    return actual;
}

int CombatEntity::restoreMana(int amount) {
    if (amount <= 0) return 0;

    const int actual = std::min(amount, panel.maxMp - panel.currentMp);
    panel.currentMp += actual;
    return actual;
}

bool CombatEntity::spendMana(int amount) {
    if (amount < 0) return false;
    if (panel.currentMp < amount) return false;

    panel.currentMp -= amount;
    return true;
}

int CombatEntity::gainExperience(int amount) {
    if (amount <= 0) return 0;

    experience += amount;
    int levelsGained = 0;

    while (experience >= getExperienceToNextLevel()) {
        experience -= getExperienceToNextLevel();
        ++level;
        ++levelsGained;
    }

    if (levelsGained > 0) {
        recalculateStats(true);
    }
    return levelsGained;
}

bool CombatEntity::learnSkill(const std::string& skillId) {
    if (skillId.empty()) return false;
    if (knowsSkill(skillId)) return false;

    skillIds.push_back(skillId);
    return true;
}

bool CombatEntity::knowsSkill(const std::string& skillId) const {
    return std::find(skillIds.begin(), skillIds.end(), skillId) != skillIds.end();
}
