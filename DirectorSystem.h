#pragma once
#include "GameConfig.h"
#include <string>

// ============================================
// 导演系统抽象接口
// 所有需要"伪随机"的模块都通过此接口获取数值
// 这样地图、战斗、掉落等模块都只依赖此接口（星型拓扑中心）
// ============================================
class IDirectoSystem {
public:
    virtual ~IDirectoSystem() = default;

    // 获取房间数量（根据层数和玩家状态）
    virtual int getRoomCount(int floorLevel) const = 0;

    // 获取某房间内事件类型的概率分布
    // 返回 0-100 的随机值，由调用方决定阈值
    virtual int rollEventType(int floorLevel) const = 0;

    // 获取宝箱内物品数量（会根据玩家HP动态调整）
    virtual int getTreasureItemCount() const = 0;

    // 获取怪物强度修正值
    virtual float getMonsterStrengthModifier() const = 0;

    // 获取商人物品价格修正
    virtual float getMerchantPriceModifier() const = 0;

    // 更新玩家状态（每次玩家状态变化时调用）
    virtual void updatePlayerState(int currentHp, int maxHp, int level, int gold) = 0;
};