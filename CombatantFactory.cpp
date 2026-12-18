// ==========================================
//  CombatantFactory.cpp
// ==========================================

#include "CombatantFactory.h"
#include "CombatEntity.h"
#include "CombatStats.h"
#include "Random.h"
#include <algorithm>
#include <cmath>
#include <memory>
#include <string>

namespace {
int scaleValue(int value, float multiplier) {
    const float safeMultiplier = std::max(0.1f, multiplier);
    return std::max(1, static_cast<int>(std::lround(value * safeMultiplier)));
}
}  // namespace

std::unique_ptr<CombatEntity> CombatantFactory::createPlayer(
    int level, const std::string& name) {
    PrimaryAttributes base{3, 2, 3};
    PrimaryAttributes growth{2, 1, 1};

    return std::make_unique<CombatEntity>(
        name, Team::PLAYER, level,
        std::make_unique<LinearAttributeGrowth>(base, growth));
}

std::unique_ptr<CombatEntity> CombatantFactory::createMonster(
    int floorLevel, float strengthMultiplier, Random& random) {
    static const char* const names[] = {
        "洞穴史莱姆", "地精斥候", "骷髅战士", "石甲虫"
    };
    constexpr int nameCount = static_cast<int>(sizeof(names) / sizeof(names[0]));

    const int level = std::max(1, floorLevel + random.nextInt(0, 1));
    const std::string name =
        names[random.nextInt(0, nameCount - 1)];

    // 怪物基础属性略低于玩家；成长受导演系统强度修正影响
    PrimaryAttributes base{
        scaleValue(1, strengthMultiplier),
        scaleValue(1, strengthMultiplier),
        scaleValue(2, strengthMultiplier)
    };
    PrimaryAttributes growth{
        scaleValue(1, strengthMultiplier),
        scaleValue(1, strengthMultiplier),
        scaleValue(1, strengthMultiplier)
    };

    return std::make_unique<CombatEntity>(
        name, Team::ENEMY, level,
        std::make_unique<LinearAttributeGrowth>(base, growth));
}
