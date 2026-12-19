#pragma once
#include "CombatStats.h"
#include <string>

class CombatEntity;

// ============================================
//  StatusEffect
//  战斗状态（buff/debuff）抽象基类。
//
//  状态只负责声明它给战斗面板带来的修正；
//  状态的新增、移除和面板重算由 CombatEntity 统一管理。
//  这样战斗引擎和UI不需要认识任何具体状态类型。
// ============================================
class StatusEffect {
public:
    StatusEffect(std::string statusId, std::string statusName);
    virtual ~StatusEffect() = default;

    const std::string& getId() const { return id; }
    const std::string& getName() const { return name; }

    // 返回对战斗面板的修正；owner 供未来按实体属性动态计算
    virtual StatModifier getModifier(const CombatEntity& owner) const = 0;

private:
    std::string id;
    std::string name;
};
