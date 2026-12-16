#pragma once
#include <random>

// ============================================
// Random
// 职责：封装随机数，供战斗、怪物生成、掉落等模块使用。
// 允许注入固定种子，便于测试战斗逻辑。
// ============================================
class Random {
public:
    Random();
    explicit Random(unsigned int seed);

    // 返回 [min, max] 内的整数
    int nextInt(int min, int max);

    // percent: 0-100，表示成功概率
    bool chance(int percent);

private:
    std::mt19937 engine;
};
