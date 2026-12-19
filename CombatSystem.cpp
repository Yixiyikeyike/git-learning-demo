// ==========================================
//  CombatSystem.cpp
//  遭遇战流程、控制台交互与奖励展示
// ==========================================

#include "CombatSystem.h"
#include "CombatantFactory.h"
#include "CombatEntity.h"
#include "DirectorSystem.h"
#include "PlayerState.h"
#include "Random.h"
#include <algorithm>
#include <iostream>
#include <limits>
#include <memory>
#include <string>
#include <vector>

CombatSystem::CombatSystem(IDirectoSystem& directorSystem, Random& randomSource,
                           const SkillCatalog& skillCatalog,
                           std::istream& input, std::ostream& output)
    : director(directorSystem),
      random(randomSource),
      skills(skillCatalog),
      in(input),
      out(output) {}

BattleOutcome CombatSystem::runEncounter(PlayerState& player, int floorLevel) {
    const float strength = director.getMonsterStrengthModifier();
    std::unique_ptr<CombatEntity> monster =
        CombatantFactory::createMonster(floorLevel, strength, random);

    std::vector<CombatEntity*> enemies{monster.get()};
    Battle battle(player.getActor(), enemies, skills, random);

    out << "\n════════════════════════════════════\n";
    out << "遭遇战斗：一只 " << monster->getName()
        << " (Lv." << monster->getLevel() << ") 挡住了去路！\n";
    out << "════════════════════════════════════\n";

    printBattleStatus(battle, nullptr);

    while (!battle.isOver()) {
        CombatEntity* actor = battle.nextActor();
        if (!actor) break;

        CombatAction action;
        if (actor->getTeam() == Team::PLAYER) {
            printBattleStatus(battle, actor);
            action = choosePlayerAction(battle, *actor);
        } else {
            action = chooseEnemyAction(battle, *actor);
        }

        const ActionResult result = battle.performAction(*actor, action);
        if (!result.valid) {
            out << "  [行动无效]\n";
            continue;
        }
        printActionResult(result);
    }

    const BattleOutcome outcome = battle.getOutcome();
    if (outcome == BattleOutcome::PLAYER_VICTORY) {
        out << "\n【战斗胜利】\n";
        const BattleReward reward =
            RewardSettlement::calculate(enemies, floorLevel, random);
        const int levelsGained = RewardSettlement::apply(player, reward);
        printReward(reward, levelsGained, player.getActor().getLevel());
    } else if (outcome == BattleOutcome::PLAYER_DEFEAT) {
        out << "\n【战斗失败】你倒在了 " << monster->getName() << " 面前……\n";
    } else if (outcome == BattleOutcome::ESCAPED) {
        out << "\n你逃离了本次战斗，怪物仍留在房间里。\n";
    }

    waitForEnter();
    return outcome;
}

CombatEntity* CombatSystem::chooseTarget(const Battle& battle,
                                         CombatEntity& actor) {
    std::vector<CombatEntity*> targets;
    for (CombatEntity* candidate : battle.getCombatants()) {
        if (candidate && candidate->isAlive() &&
            candidate->getTeam() != actor.getTeam()) {
            targets.push_back(candidate);
        }
    }

    if (targets.empty()) return nullptr;
    if (targets.size() == 1) return targets.front();

    out << "  选择目标:\n";
    for (std::size_t i = 0; i < targets.size(); ++i) {
        out << "    " << (i + 1) << ". " << targets[i]->getName()
            << " (HP " << targets[i]->getPanel().currentHp
            << "/" << targets[i]->getPanel().maxHp << ")\n";
    }

    while (true) {
        out << "  目标编号: ";
        int index = 0;
        if (!(in >> index)) return targets.front();
        if (index >= 1 && index <= static_cast<int>(targets.size())) {
            return targets[static_cast<std::size_t>(index - 1)];
        }
        out << "  无效的目标编号。\n";
    }
}

CombatAction CombatSystem::choosePlayerAction(const Battle& battle,
                                              CombatEntity& actor) {
    while (true) {
        out << "\n请选择行动: [1]攻击  [2]防御  [3]技能  [4]逃跑\n> ";
        char choice = 0;
        if (!(in >> choice)) {
            out << "\n输入已结束，自动选择防御。\n";
            return CombatAction::defend();
        }

        switch (choice) {
            case '1':
                return CombatAction::attack(chooseTarget(battle, actor));
            case '2':
                return CombatAction::defend();
            case '4':
                return CombatAction::flee();
            case '3': {
                std::vector<const SkillDefinition*> learnedSkills;
                for (const std::string& id : actor.getSkillIds()) {
                    if (id == SkillIds::NORMAL_ATTACK) continue;
                    const SkillDefinition* skill = skills.find(id);
                    if (skill) learnedSkills.push_back(skill);
                }

                if (learnedSkills.empty()) {
                    out << "  你还没有学会任何技能。\n";
                    break;
                }

                out << "  已学技能:\n";
                for (std::size_t i = 0; i < learnedSkills.size(); ++i) {
                    const SkillDefinition* skill = learnedSkills[i];
                    out << "    " << (i + 1) << ". " << skill->name
                        << " (MP " << skill->mpCost << ")";
                    if (actor.getPanel().currentMp < skill->mpCost) {
                        out << " [MP不足]";
                    }
                    out << "\n";
                }

                out << "  选择技能编号（0 返回）: ";
                int index = 0;
                if (!(in >> index)) {
                    out << "\n输入已结束，自动选择防御。\n";
                    return CombatAction::defend();
                }
                if (index == 0) break;
                if (index < 1 ||
                    index > static_cast<int>(learnedSkills.size())) {
                    out << "  无效的技能编号。\n";
                    break;
                }

                const SkillDefinition* chosen =
                    learnedSkills[static_cast<std::size_t>(index - 1)];
                if (actor.getPanel().currentMp < chosen->mpCost) {
                    out << "  魔法值不足，无法使用 " << chosen->name << "。\n";
                    break;
                }

                CombatEntity* target = nullptr;
                if (chosen->scope == SkillTargetScope::SINGLE) {
                    target = chooseTarget(battle, actor);
                }
                return CombatAction::skill(chosen->id, target);
            }
            default:
                out << "  无效选择，请输入 1-4。\n";
                break;
        }
    }
}

CombatAction CombatSystem::chooseEnemyAction(const Battle& battle,
                                             CombatEntity& actor) {
    std::vector<CombatEntity*> opponents;
    for (CombatEntity* candidate : battle.getCombatants()) {
        if (candidate && candidate->isAlive() &&
            candidate->getTeam() != actor.getTeam()) {
            opponents.push_back(candidate);
        }
    }

    const CombatPanel& panel = actor.getPanel();

    // 残血时有一定概率防御，演示敌方也能使用防御
    if (panel.maxHp > 0 && panel.currentHp * 100 <= panel.maxHp * 30 &&
        random.chance(35)) {
        return CombatAction::defend();
    }

    // 如果后续通过装备/事件教会了怪物技能，AI会尝试使用
    std::vector<const SkillDefinition*> usableSkills;
    for (const std::string& id : actor.getSkillIds()) {
        if (id == SkillIds::NORMAL_ATTACK) continue;
        const SkillDefinition* skill = skills.find(id);
        if (skill && skill->mpCost <= panel.currentMp) {
            usableSkills.push_back(skill);
        }
    }

    if (!usableSkills.empty() && random.chance(40)) {
        const SkillDefinition* skill =
            usableSkills[static_cast<std::size_t>(
                random.nextInt(0, static_cast<int>(usableSkills.size()) - 1))];

        CombatEntity* target = nullptr;
        if (skill->scope == SkillTargetScope::SINGLE && !opponents.empty()) {
            target = opponents.front();
        }
        return CombatAction::skill(skill->id, target);
    }

    CombatEntity* target = opponents.empty() ? nullptr : opponents.front();
    return CombatAction::attack(target);
}

void CombatSystem::printBattleStatus(const Battle& battle,
                                     const CombatEntity* currentActor) {
    out << "\n── 战斗状态 ──\n";
    for (const CombatEntity* actor : battle.getCombatants()) {
        if (!actor) continue;

        const CombatPanel& panel = actor->getPanel();
        out << (actor->getTeam() == Team::PLAYER ? "  [我方] " : "  [敌方] ")
            << actor->getName() << " Lv." << actor->getLevel()
            << "  HP " << panel.currentHp << "/" << panel.maxHp
            << "  MP " << panel.currentMp << "/" << panel.maxMp
            << "  ATB " << battle.getAtbPercent(*actor) << "%";

        if (!actor->isAlive()) {
            out << "  (倒下)";
        } else if (battle.isGuarding(*actor)) {
            out << "  [防御]";
        }

        const std::vector<std::string> statusNames = actor->getStatusNames();
        if (!statusNames.empty()) {
            out << "  [状态: ";
            for (std::size_t i = 0; i < statusNames.size(); ++i) {
                if (i > 0) out << "、";
                out << statusNames[i];
            }
            out << "]";
        }
        out << "\n";
    }

    if (currentActor) {
        out << "  当前行动: " << currentActor->getName() << "\n";
    }
}

void CombatSystem::printActionResult(const ActionResult& result) {
    const std::string actorName =
        result.actor ? result.actor->getName() : std::string("未知单位");

    switch (result.type) {
        case ActionType::DEFEND:
            out << "  " << actorName << " 进入防御姿态，恢复 "
                << result.mpRecovered << " 点魔法值。\n";
            break;

        case ActionType::FLEE:
            if (result.fled) {
                out << "  " << actorName << " 成功逃离了战斗！\n";
            } else {
                out << "  " << actorName << " 逃跑失败！\n";
            }
            break;

        case ActionType::ATTACK:
        case ActionType::SKILL: {
            const SkillDefinition* skill = skills.find(result.skillId);
            const std::string skillName = skill ? skill->name : std::string("攻击");

            if (result.hits.empty()) {
                out << "  " << actorName << " 使用了 " << skillName
                    << "，但没有目标。\n";
                break;
            }

            for (const HitResult& hit : result.hits) {
                const std::string targetName =
                    hit.target ? hit.target->getName() : std::string("未知目标");

                if (!hit.hit) {
                    out << "  " << actorName << " 的 " << skillName
                        << " 未命中 " << targetName << "。\n";
                } else {
                    out << "  " << actorName << " 使用 " << skillName
                        << " 对 " << targetName << " 造成 "
                        << hit.damage << " 点伤害。\n";
                    if (hit.killed) {
                        out << "  " << targetName << " 倒下了！\n";
                    }
                }
            }
            break;
        }
    }
}

void CombatSystem::printReward(const BattleReward& reward, int levelsGained,
                               int newLevel) {
    out << "获得经验: " << reward.experience
        << "，金币: " << reward.gold << "\n";

    if (reward.drops.empty()) {
        out << "本次没有物品掉落。\n";
    } else {
        out << "获得物品: ";
        for (std::size_t i = 0; i < reward.drops.size(); ++i) {
            if (i > 0) out << "、";
            out << reward.drops[i].name << " x" << reward.drops[i].quantity;
        }
        out << "\n";
    }

    if (levelsGained > 0) {
        out << "升级！当前等级 Lv." << newLevel
            << "，生命与魔法已回满。\n";
    }
}

void CombatSystem::waitForEnter() {
    out << "\n按回车继续...";
    out.flush();
    // 先清掉 operator>> 留下的行尾换行，再等待玩家真正按下回车
    in.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    in.get();
}
