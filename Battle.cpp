// ==========================================
//  Battle.cpp
//  ATB 充能、行动结算、伤害/防御/逃跑
// ==========================================

#include "Battle.h"
#include "CombatEntity.h"
#include "Random.h"
#include <algorithm>
#include <cmath>

namespace {
constexpr double kAtbFull = 100.0;
constexpr double kBaseChargePerTick = 20.0;

int countAlive(const std::vector<CombatEntity*>& combatants, Team team) {
    int count = 0;
    for (const CombatEntity* actor : combatants) {
        if (actor && actor->isAlive() && actor->getTeam() == team) ++count;
    }
    return count;
}
}  // namespace

Battle::Battle(CombatEntity& player, std::vector<CombatEntity*> enemies,
               const SkillCatalog& skillCatalog, Random& randomSource)
    : skills(skillCatalog), random(randomSource) {
    auto addCombatant = [this](CombatEntity* actor) {
        if (!actor) return;
        combatants.push_back(actor);
        slots.push_back(Slot{actor, 0.0, false});
    };

    addCombatant(&player);
    for (CombatEntity* enemy : enemies) {
        addCombatant(enemy);
    }

    updateOutcome();
}

Battle::Slot* Battle::findSlot(const CombatEntity& actor) {
    for (Slot& slot : slots) {
        if (slot.actor == &actor) return &slot;
    }
    return nullptr;
}

const Battle::Slot* Battle::findSlot(const CombatEntity& actor) const {
    for (const Slot& slot : slots) {
        if (slot.actor == &actor) return &slot;
    }
    return nullptr;
}

std::vector<CombatEntity*> Battle::aliveOpponentsOf(
    const CombatEntity& actor) const {
    std::vector<CombatEntity*> opponents;
    for (CombatEntity* candidate : combatants) {
        if (candidate && candidate->isAlive() &&
            candidate->getTeam() != actor.getTeam()) {
            opponents.push_back(candidate);
        }
    }
    return opponents;
}

void Battle::advanceAtb() {
    // 相对敏捷：只使用当前存活单位的平均敏捷作为基准
    double totalAgility = 0.0;
    int aliveCount = 0;
    for (const Slot& slot : slots) {
        if (!slot.actor || !slot.actor->isAlive()) continue;
        totalAgility += slot.actor->getAttributes().agility;
        ++aliveCount;
    }
    if (aliveCount == 0) return;

    const double averageAgility = totalAgility / aliveCount;

    for (Slot& slot : slots) {
        if (!slot.actor || !slot.actor->isAlive()) continue;

        double relativeSpeed = 1.0;
        if (averageAgility > 0.0) {
            relativeSpeed = slot.actor->getAttributes().agility / averageAgility;
        }
        // 保证极低敏捷单位也能缓慢充能
        relativeSpeed = std::max(relativeSpeed, 0.05);

        slot.atb = std::min(kAtbFull,
                            slot.atb + kBaseChargePerTick * relativeSpeed);
    }
}

void Battle::updateOutcome() {
    if (outcome == BattleOutcome::ESCAPED) return;

    const int alivePlayers = countAlive(combatants, Team::PLAYER);
    const int aliveEnemies = countAlive(combatants, Team::ENEMY);

    if (alivePlayers == 0) {
        outcome = BattleOutcome::PLAYER_DEFEAT;
    } else if (aliveEnemies == 0) {
        outcome = BattleOutcome::PLAYER_VICTORY;
    } else {
        outcome = BattleOutcome::ONGOING;
    }
}

CombatEntity* Battle::nextActor() {
    updateOutcome();
    if (isOver()) return nullptr;

    // 上一回合并未执行行动时复用当前行动者
    if (currentActor != nullptr) return currentActor;

    while (true) {
        int readyIndex = -1;
        for (int i = 0; i < static_cast<int>(slots.size()); ++i) {
            if (!slots[i].actor || !slots[i].actor->isAlive()) continue;
            if (slots[i].atb < kAtbFull) continue;

            if (readyIndex < 0 || slots[i].atb > slots[readyIndex].atb) {
                readyIndex = i;
            }
        }

        if (readyIndex >= 0) {
            // 防御姿态持续到该单位的下一次行动开始
            slots[readyIndex].guarding = false;
            currentActor = slots[readyIndex].actor;
            return currentActor;
        }

        advanceAtb();
    }
}

bool Battle::isGuarding(const CombatEntity& actor) const {
    const Slot* slot = findSlot(actor);
    return slot != nullptr && slot->guarding;
}

int Battle::getAtbPercent(const CombatEntity& actor) const {
    const Slot* slot = findSlot(actor);
    if (!slot) return 0;
    const double clamped = std::max(0.0, std::min(kAtbFull, slot->atb));
    return static_cast<int>(std::lround(clamped));
}

int Battle::fleeChance(const CombatEntity& actor) const {
    const std::vector<CombatEntity*> opponents = aliveOpponentsOf(actor);
    if (opponents.empty()) return 100;

    double totalAgility = 0.0;
    for (const CombatEntity* opponent : opponents) {
        totalAgility += opponent->getAttributes().agility;
    }
    const double averageAgility = totalAgility / opponents.size();
    const double actorAgility = actor.getAttributes().agility;

    double ratio = 1.0;
    if (averageAgility > 0.0) {
        ratio = actorAgility / averageAgility;
    }

    const int chance = static_cast<int>(std::lround(50.0 + (ratio - 1.0) * 30.0));
    return std::max(10, std::min(90, chance));
}

int Battle::computeDamage(const CombatEntity& attacker,
                          const CombatEntity& target,
                          const SkillDefinition& skill,
                          bool targetGuarding) const {
    const CombatPanel& attackPanel = attacker.getPanel();
    const CombatPanel& defensePanel = target.getPanel();

    const double attackValue = (skill.damageType == DamageType::PHYSICAL)
                                   ? attackPanel.attack
                                   : attackPanel.magicAttack;
    double damage = attackValue * skill.powerPercent / 100.0;

    const int defense = (skill.damageType == DamageType::PHYSICAL)
                            ? defensePanel.armor
                            : defensePanel.magicResistance;
    const int penetration = (skill.damageType == DamageType::PHYSICAL)
                                ? skill.physicalPenetration
                                : skill.magicPenetration;
    const int effectiveDefense = std::max(0, defense - penetration);

    // 护甲减伤：护甲越高收益递减
    const double armorFactor = effectiveDefense * 0.06;
    const double damageReduction = armorFactor / (1.0 + armorFactor);
    damage *= (1.0 - damageReduction);

    if (targetGuarding) {
        const int guardPenetration = std::max(0, std::min(100, skill.guardPenetration));
        const double guardReduction =
            0.5 * (1.0 - guardPenetration / 100.0);
        damage *= (1.0 - guardReduction);
    }

    if (damage < 1.0) return 1;
    return static_cast<int>(std::llround(damage));
}

ActionResult Battle::resolveSkill(CombatEntity& actor,
                                  const SkillDefinition& skill,
                                  CombatEntity* preferredTarget,
                                  ActionType actionType) {
    ActionResult result;
    result.type = actionType;
    result.actor = &actor;
    result.skillId = skill.id;

    if (!actor.spendMana(skill.mpCost)) {
        return result;
    }

    result.valid = true;
    result.mpSpent = skill.mpCost;

    const int hitCount = std::max(1, skill.hitCount);

    for (int hitIndex = 0; hitIndex < hitCount; ++hitIndex) {
        std::vector<CombatEntity*> targets;

        const std::vector<CombatEntity*> opponents = aliveOpponentsOf(actor);
        if (opponents.empty()) break;

        switch (skill.scope) {
            case SkillTargetScope::SINGLE: {
                CombatEntity* target = preferredTarget;
                if (!target || !target->isAlive() ||
                    target->getTeam() == actor.getTeam()) {
                    target = opponents.front();
                }
                targets.push_back(target);
                break;
            }
            case SkillTargetScope::RANDOM_MULTI: {
                const int index = random.nextInt(
                    0, static_cast<int>(opponents.size()) - 1);
                targets.push_back(opponents[static_cast<std::size_t>(index)]);
                break;
            }
            case SkillTargetScope::ALL:
                targets = opponents;
                break;
        }

        for (CombatEntity* target : targets) {
            if (!target || !target->isAlive()) continue;

            HitResult hit;
            hit.target = target;
            hit.hit = random.chance(skill.hitRate);

            if (hit.hit) {
                const Slot* targetSlot = findSlot(*target);
                const bool targetGuarding = targetSlot != nullptr && targetSlot->guarding;
                const int damage = computeDamage(actor, *target, skill, targetGuarding);
                hit.damage = target->takeDamage(damage);
                hit.killed = !target->isAlive();
            }

            result.hits.push_back(hit);
        }
    }

    return result;
}

ActionResult Battle::performAction(CombatEntity& actor,
                                   const CombatAction& action) {
    ActionResult result;
    result.type = action.type;
    result.actor = &actor;

    Slot* actorSlot = findSlot(actor);
    if (!actorSlot || !actor.isAlive() || isOver() ||
        currentActor != &actor) {
        return result;
    }

    switch (action.type) {
        case ActionType::ATTACK: {
            const SkillDefinition* skill =
                skills.find(SkillIds::NORMAL_ATTACK);
            if (!skill) return result;
            result = resolveSkill(actor, *skill, action.target, ActionType::ATTACK);
            break;
        }
        case ActionType::DEFEND: {
            actorSlot->guarding = true;
            result.valid = true;
            result.guarding = true;

            const int recover = std::max(1, actor.getPanel().maxMp / 10);
            result.mpRecovered = actor.restoreMana(recover);
            break;
        }
        case ActionType::SKILL: {
            const SkillDefinition* skill = skills.find(action.skillId);
            if (!skill || !actor.knowsSkill(action.skillId)) return result;
            result = resolveSkill(actor, *skill, action.target, ActionType::SKILL);
            break;
        }
        case ActionType::FLEE: {
            result.valid = true;
            if (random.chance(fleeChance(actor))) {
                result.fled = true;
                outcome = BattleOutcome::ESCAPED;
            }
            break;
        }
    }

    if (result.valid) {
        actorSlot->atb = 0.0;
        currentActor = nullptr;
        updateOutcome();
    }

    return result;
}
