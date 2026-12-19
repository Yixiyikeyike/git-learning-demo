#pragma once
#include <memory>
#include <string>

class CombatEntity;
class Random;

// ============================================
//  CombatantFactory
//  集中创建玩家和怪物实体，避免主流程了解具体的
//  属性成长配置。玩家与怪物共用 CombatEntity 类。
// ============================================
class CombatantFactory {
public:
    static std::unique_ptr<CombatEntity> createPlayer(
        int level = 1, const std::string& name = "冒险者");

    // strengthMultiplier 一般来自导演系统的怪物强度修正
    static std::unique_ptr<CombatEntity> createMonster(
        int floorLevel, float strengthMultiplier, Random& random);
};
