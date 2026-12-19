#include "CharacterSystem.h"
#include "CombatantFactory.h"
#include "PlayerState.h"

CharacterSystem::CharacterSystem() {
    definitions.push_back(
        CharacterDefinition{"ordinary", "普通人", "没有特殊能力的基础角色。"});
}

const CharacterDefinition* CharacterSystem::find(const std::string& id) const {
    for (const CharacterDefinition& definition : definitions) {
        if (definition.id == id) return &definition;
    }
    return nullptr;
}

std::unique_ptr<PlayerState> CharacterSystem::createPlayer(
    const std::string& id, int level) const {
    const CharacterDefinition* definition = find(id);
    if (!definition) return nullptr;

    return std::make_unique<PlayerState>(
        CombatantFactory::createPlayer(level, definition->name));
}
