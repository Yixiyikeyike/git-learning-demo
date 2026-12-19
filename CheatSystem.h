#pragma once
#include <iosfwd>
#include <string>

class PlayerState;

// ============================================
//  CheatSystem
//  处理调试用作弊码指令，将指令映射为玩家实体上的状态。
//  作弊逻辑独立于地图、战斗引擎和正常游戏流程。
// ============================================
class CheatSystem {
public:
    // 处理一条输入指令。
    // 返回 true 表示这是作弊指令并已处理；false 表示交给正常游戏逻辑。
    bool handleCommand(const std::string& command, PlayerState& player,
                       std::ostream& out) const;

    // 主界面提示文本
    static const char* commandHint();
};
