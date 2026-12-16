// ==========================================
//  PlayerState.cpp
// ==========================================

#include "PlayerState.h"
#include <stdexcept>

PlayerState::PlayerState(std::unique_ptr<CombatEntity> combatant)
    : actor(std::move(combatant)) {
    if (!actor) {
        throw std::invalid_argument("PlayerState requires a combatant");
    }
}

void PlayerState::addGold(int amount) {
    if (amount > 0) gold += amount;
}

void PlayerState::addLoot(const LootDrop& drop) {
    if (drop.quantity <= 0 || drop.name.empty()) return;

    for (LootDrop& existing : inventory) {
        if (existing.name == drop.name) {
            existing.quantity += drop.quantity;
            return;
        }
    }
    inventory.push_back(drop);
}

int PlayerState::getTotalItemCount() const {
    int total = 0;
    for (const LootDrop& drop : inventory) {
        total += drop.quantity;
    }
    return total;
}
