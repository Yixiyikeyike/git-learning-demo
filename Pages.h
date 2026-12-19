#pragma once
#include "CharacterSystem.h"
#include "Page.h"

#include <string>

class PlayerState;

class MainMenuPage final : public Page {
public:
    void render(std::ostream& out) const override;
    PageAction handleInput(std::istream& in, std::ostream& out) override;
};

class DungeonEntryPage final : public Page {
public:
    void render(std::ostream& out) const override;
    PageAction handleInput(std::istream& in, std::ostream& out) override;
};

class PlaceholderPage final : public Page {
public:
    PlaceholderPage(std::string title, std::string message);

    void render(std::ostream& out) const override;
    PageAction handleInput(std::istream& in, std::ostream& out) override;

private:
    std::string title;
    std::string message;
};

class CharacterSelectPage final : public Page {
public:
    explicit CharacterSelectPage(const CharacterSystem& characters);

    void render(std::ostream& out) const override;
    PageAction handleInput(std::istream& in, std::ostream& out) override;

private:
    const CharacterSystem& characters;
};

class CharacterPanelPage final : public Page {
public:
    CharacterPanelPage(CharacterDefinition character, const PlayerState& player);

    void render(std::ostream& out) const override;
    PageAction handleInput(std::istream& in, std::ostream& out) override;

private:
    CharacterDefinition character;
    const PlayerState& player;
};
