#pragma once
#include <random>

// ============================================
// Random
// 职责：封装全局统一的随机数源。
// 随机数必须由上层用同一个种子创建并注入到各模块，
// 不允许多个模块各自创建独立随机源。
// 作弊/调试功能如果需要随机数，应使用独立的 Random 或确定性逻辑，
// 不要额外消耗主游戏的随机序列，否则同一种子无法复现。
// ============================================
class Random {
public:
    explicit Random(unsigned int seed);

    // 当前随机源的初始种子
    unsigned int getSeed() const { return seedValue; }

    // 返回 [min, max] 内的整数
    int nextInt(int min, int max);

    // percent: 0-100，表示成功概率
    bool chance(int percent);

private:
    std::mt19937 engine;
    unsigned int seedValue;
};
