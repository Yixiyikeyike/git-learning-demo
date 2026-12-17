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

    StatModifier statusModifier;
    for (const std::unique_ptr<StatusEffect>& status : statuses) {
        if (!status) continue;

        const StatModifier delta = status->getModifier(*this);
        statusModifier.maxHp += delta.maxHp;
        statusModifier.maxMp += delta.maxMp;
        statusModifier.armor += delta.armor;
        statusModifier.magicResistance += delta.magicResistance;
        statusModifier.attack += delta.attack;
        statusModifier.magicAttack += delta.magicAttack;
    }

    const int oldMaxHp = panel.maxHp;
    const int oldMaxMp = panel.maxMp;

    panel.maxHp = derived.maxHp + statusModifier.maxHp;
    panel.maxMp = derived.maxMp + statusModifier.maxMp;
    panel.armor = derived.armor + statusModifier.armor;
    panel.magicResistance = derived.magicResistance + statusModifier.magicResistance;
    panel.attack = derived.attack + statusModifier.attack;
    panel.magicAttack = derived.magicAttack + statusModifier.magicAttack;

    if (restore) {
        panel.currentHp = panel.maxHp;
        panel.currentMp = panel.maxMp;
    } else {
        // 状态带来的上限提升同时补入当前值；上限下降时只做钳制，避免状态结束直接致死
        if (panel.maxHp > oldMaxHp) {
            const long long increased =
                static_cast<long long>(panel.currentHp) + (panel.maxHp - oldMaxHp);
            panel.currentHp = static_cast<int>(
                std::min<long long>(panel.maxHp, increased));
        } else {
            panel.currentHp = std::min(panel.currentHp, panel.maxHp);
        }

        if (panel.maxMp > oldMaxMp) {
            const long long increased =
                static_cast<long long>(panel.currentMp) + (panel.maxMp - oldMaxMp);
            panel.currentMp = static_cast<int>(
                std::min<long long>(panel.maxMp, increased));
        } else {
            panel.currentMp = std::min(panel.currentMp, panel.maxMp);
        }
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

bool CombatEntity::addStatus(std::unique_ptr<StatusEffect> status) {
    if (!status) return false;

    const std::string statusId = status->getId();
    if (statusId.empty() || hasStatus(statusId)) return false;

    statuses.push_back(std::move(status));
    recalculateStats(false);
    return true;
}

bool CombatEntity::removeStatus(const std::string& statusId) {
    for (auto it = statuses.begin(); it != statuses.end(); ++it) {
        if (*it && (*it)->getId() == statusId) {
            statuses.erase(it);
            recalculateStats(false);
            return true;
        }
    }
    return false;
}

bool CombatEntity::hasStatus(const std::string& statusId) const {
    for (const std::unique_ptr<StatusEffect>& status : statuses) {
        if (status && status->getId() == statusId) return true;
    }
    return false;
}

std::vector<std::string> CombatEntity::getStatusNames() const {
    std::vector<std::string> names;
    names.reserve(statuses.size());
    for (const std::unique_ptr<StatusEffect>& status : statuses) {
        if (status) names.push_back(status->getName());
    }
    return names;
}
