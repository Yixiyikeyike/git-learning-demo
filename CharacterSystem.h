#pragma once
#include <memory>
#include <string>
#include <vector>

class PlayerState;

// ============================================
// CharacterDefinition
// 角色的展示信息。当前只用于角色选择页面和角色面板。
// 真正的角色成长、装备和技能系统暂不在本类中实现。
// ============================================
struct CharacterDefinition {
    std::string id;
    std::string name;
    std::string description;
};

// ============================================
// CharacterSystem
// 页面系统使用的最小角色数据源：
//   - 提供可选角色列表；
//   - 根据角色 ID 创建对应的玩家状态。
// 多角色、属性平衡、装备与技能树等后续再扩展。
// ============================================
class CharacterSystem {
public:
    CharacterSystem();

    const std::vector<CharacterDefinition>& getDefinitions() const {
        return definitions;
    }

    const CharacterDefinition* find(const std::string& id) const;

    std::unique_ptr<PlayerState> createPlayer(const std::string& id, int level) const;

private:
    std::vector<CharacterDefinition> definitions;
};
