#pragma once
#include "DungeonMap.h"
#include "DirectorSystem.h"

// ============================================
// 地图生成器抽象接口（策略模式）
// 副号可以继承此类实现不同的地图算法：
//   - 迷宫型
//   - 树状型
//   - 环形型
//   - 随机图型
// ============================================
class IMapGenerator {
public:
    virtual ~IMapGenerator() = default;

    // 生成一层地图
    // floorLevel: 当前层数
    // director: 导演系统指针（用于获取伪随机参数）
    virtual DungeonMap* generate(int floorLevel, IDirectoSystem* director) = 0;

    // 生成器名称（用于调试/日志）
    virtual std::string getName() const = 0;
};