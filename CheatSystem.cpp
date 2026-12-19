// ==========================================
//  CheatSystem.cpp
//  输入指令 -> 玩家状态切换
// ==========================================

#include "CheatSystem.h"
#include "CheatStatus.h"
#include "CombatEntity.h"
#include "PlayerState.h"
#include <algorithm>
#include <cctype>
#include <iostream>
#include <memory>
#include <string>

namespace {

std::string toLowerCopy(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(),
                   [](unsigned char ch) {
                       return static_cast<char>(std::tolower(ch));
                   });
    return text;
}

template <typename StatusType>
bool toggleStatus(PlayerState& player, std::ostream& out) {
    CombatEntity& actor = player.getActor();

    StatusType prototype;
    const std::string statusId = prototype.getId();

    if (actor.hasStatus(statusId)) {
        actor.removeStatus(statusId);
        out << "[作弊] " << prototype.getName() << " 已关闭。\n";
    } else {
        actor.addStatus(std::make_unique<StatusType>());
        out << "[作弊] " << prototype.getName() << " 已开启。\n";
    }
    return true;
}

}  // namespace

bool CheatSystem::handleCommand(const std::string& command, PlayerState& player,
                                std::ostream& out) const {
    const std::string normalized = toLowerCopy(command);

    if (normalized == "god" || normalized == "g" || normalized == "invincible") {
        return toggleStatus<InvincibleStatus>(player, out);
    }

    if (normalized == "kill" || normalized == "k" ||
        normalized == "instakill" || normalized == "oneshot") {
        return toggleStatus<InstantKillStatus>(player, out);
    }

    return false;
}

const char* CheatSystem::commandHint() {
    return "god/g 无敌，kill/k 秒杀";
}
