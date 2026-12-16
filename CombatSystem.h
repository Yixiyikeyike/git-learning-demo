#pragma once
#include "Battle.h"
#include "CombatReward.h"
#include <iosfwd>

class CombatEntity;
class IDirectoSystem;
class PlayerState;
class Random;
class SkillCatalog;

// ============================================
//  CombatSystem
//  负责一次完整遭遇战的控制台流程：
//    创建怪物 -> 驱动 Battle 回合 -> 展示信息 -> 结算奖励。
//
//  战斗规则本身在 Battle 中；这里只做输入输出和遭遇战编排，
//  因此未来换成图形界面或网络界面时不需要修改 Battle。
// ============================================
class CombatSystem {
public:
    CombatSystem(IDirectoSystem& director, Random& random,
                 const SkillCatalog& skills, std::istream& in, std::ostream& out);

    // 开始并打完一场遭遇战，返回战斗结果
    BattleOutcome runEncounter(PlayerState& player, int floorLevel);

private:
    CombatAction choosePlayerAction(const Battle& battle, CombatEntity& actor);
    CombatAction chooseEnemyAction(const Battle& battle, CombatEntity& actor);
    CombatEntity* chooseTarget(const Battle& battle, CombatEntity& actor);

    void printBattleStatus(const Battle& battle,
                           const CombatEntity* currentActor);
    void printActionResult(const ActionResult& result);
    void printReward(const BattleReward& reward, int levelsGained, int newLevel);
    void waitForEnter();

    IDirectoSystem& director;
    Random& random;
    const SkillCatalog& skills;
    std::istream& in;
    std::ostream& out;
};
