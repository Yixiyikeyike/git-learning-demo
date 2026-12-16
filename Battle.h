#pragma once
#include "CombatStats.h"
#include "Skill.h"
#include <string>
#include <vector>

class CombatEntity;
class Random;

// 一次战斗行动
struct CombatAction {
    ActionType type = ActionType::ATTACK;
    std::string skillId;
    CombatEntity* target = nullptr;

    static CombatAction attack(CombatEntity* target = nullptr) {
        CombatAction action;
        action.type = ActionType::ATTACK;
        action.target = target;
        return action;
    }

    static CombatAction defend() {
        CombatAction action;
        action.type = ActionType::DEFEND;
        return action;
    }

    static CombatAction skill(const std::string& id,
                              CombatEntity* target = nullptr) {
        CombatAction action;
        action.type = ActionType::SKILL;
        action.skillId = id;
        action.target = target;
        return action;
    }

    static CombatAction flee() {
        CombatAction action;
        action.type = ActionType::FLEE;
        return action;
    }
};

// 技能/攻击对单个目标的一次判定结果
struct HitResult {
    CombatEntity* target = nullptr;
    bool hit = false;
    int damage = 0;
    bool killed = false;
};

// 一次行动的完整结算结果，供UI展示
struct ActionResult {
    ActionType type = ActionType::ATTACK;
    CombatEntity* actor = nullptr;
    std::string skillId;

    bool valid = false;       // 行动是否被接受并消耗了回合
    bool fled = false;        // 逃跑是否成功
    bool guarding = false;    // 是否进入防御姿态
    int mpSpent = 0;
    int mpRecovered = 0;

    std::vector<HitResult> hits;
};

// ============================================
//  Battle
//  纯战斗逻辑，不处理输入输出。
//
//  ATB 规则：
//    - 每个存活单位拥有充能条，充满 100 后可行动一次，行动后重置。
//    - 每跳充能速度 = 基础充能 * (自身敏捷 / 全场存活单位平均敏捷)。
//      使用相对敏捷，避免后期所有单位敏捷膨胀时先手优势被无限放大。
//    - 防御姿态持续到该单位的下一次行动开始。
// ============================================
class Battle {
public:
    Battle(CombatEntity& player, std::vector<CombatEntity*> enemies,
           const SkillCatalog& skills, Random& random);

    // 推进ATB直到出现可行动单位；战斗结束时返回 nullptr
    CombatEntity* nextActor();

    // 执行当前行动者的行动
    ActionResult performAction(CombatEntity& actor, const CombatAction& action);

    BattleOutcome getOutcome() const { return outcome; }
    bool isOver() const { return outcome != BattleOutcome::ONGOING; }

    const std::vector<CombatEntity*>& getCombatants() const { return combatants; }
    const SkillCatalog& getSkillCatalog() const { return skills; }

    bool isGuarding(const CombatEntity& actor) const;
    int getAtbPercent(const CombatEntity& actor) const;

private:
    struct Slot {
        CombatEntity* actor = nullptr;
        double atb = 0.0;
        bool guarding = false;
    };

    Slot* findSlot(const CombatEntity& actor);
    const Slot* findSlot(const CombatEntity& actor) const;

    std::vector<CombatEntity*> aliveOpponentsOf(const CombatEntity& actor) const;
    void advanceAtb();
    void updateOutcome();
    int fleeChance(const CombatEntity& actor) const;

    int computeDamage(const CombatEntity& attacker, const CombatEntity& target,
                      const SkillDefinition& skill, bool targetGuarding) const;

    ActionResult resolveSkill(CombatEntity& actor,
                              const SkillDefinition& skill,
                              CombatEntity* preferredTarget,
                              ActionType actionType);

    std::vector<CombatEntity*> combatants;
    std::vector<Slot> slots;
    const SkillCatalog& skills;
    Random& random;

    BattleOutcome outcome = BattleOutcome::ONGOING;
    CombatEntity* currentActor = nullptr;
};
