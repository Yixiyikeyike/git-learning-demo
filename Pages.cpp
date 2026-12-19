#include "Pages.h"
#include "PlayerState.h"

#include <istream>
#include <ostream>
#include <sstream>
#include <utility>

namespace {

bool isQuitCommand(const std::string& token) {
    return token == "q" || token == "Q";
}

bool readToken(std::istream& in, std::string& token) {
    return static_cast<bool>(in >> token);
}

bool parseIndex(const std::string& token, int maxValue, int& value) {
    std::istringstream parser(token);
    int parsed = -1;
    if (!(parser >> parsed)) return false;
    parser >> std::ws;
    if (!parser.eof() || parsed < 1 || parsed > maxValue) return false;
    value = parsed;
    return true;
}

}  // namespace

void MainMenuPage::render(std::ostream& out) const {
    out << "\n【主菜单】\n";
    out << "  [1] 进入地牢\n";
    out << "  [2] 游戏历史\n";
    out << "  [3] 设置\n";
    out << "  [0/Q] 退出\n";
}

PageAction MainMenuPage::handleInput(std::istream& in, std::ostream& out) {
    std::string choice;
    while (true) {
        out << "请选择: ";
        if (!readToken(in, choice)) return PageAction::quit();

        if (choice == "1") return PageAction::push(PageId::DungeonEntry);
        if (choice == "2") return PageAction::push(PageId::GameHistory);
        if (choice == "3") return PageAction::push(PageId::Settings);
        if (choice == "0" || isQuitCommand(choice)) return PageAction::quit();

        out << "无效选项，请重新输入。\n";
    }
}

void DungeonEntryPage::render(std::ostream& out) const {
    out << "\n【进入地牢】\n";
    out << "  [1] 旧存档\n";
    out << "  [2] 新游戏\n";
    out << "  [0] 返回\n";
    out << "  [Q] 退出\n";
}

PageAction DungeonEntryPage::handleInput(std::istream& in, std::ostream& out) {
    std::string choice;
    while (true) {
        out << "请选择: ";
        if (!readToken(in, choice)) return PageAction::quit();

        if (choice == "1") return PageAction::push(PageId::OldSave);
        if (choice == "2") return PageAction::push(PageId::CharacterSelect);
        if (choice == "0") return PageAction::pop();
        if (isQuitCommand(choice)) return PageAction::quit();

        out << "无效选项，请重新输入。\n";
    }
}

PlaceholderPage::PlaceholderPage(std::string pageTitle, std::string pageMessage)
    : title(std::move(pageTitle)), message(std::move(pageMessage)) {}

void PlaceholderPage::render(std::ostream& out) const {
    out << "\n【" << title << "】\n";
    out << message << "\n";
    out << "  [0] 返回\n";
    out << "  [Q] 退出\n";
}

PageAction PlaceholderPage::handleInput(std::istream& in, std::ostream& out) {
    std::string choice;
    while (true) {
        out << "请选择: ";
        if (!readToken(in, choice)) return PageAction::quit();

        if (choice == "0") return PageAction::pop();
        if (isQuitCommand(choice)) return PageAction::quit();

        out << "无效选项，请重新输入。\n";
    }
}

CharacterSelectPage::CharacterSelectPage(const CharacterSystem& characterSystem)
    : characters(characterSystem) {}

void CharacterSelectPage::render(std::ostream& out) const {
    out << "\n【选择角色】\n";
    const std::vector<CharacterDefinition>& definitions = characters.getDefinitions();

    for (std::size_t i = 0; i < definitions.size(); ++i) {
        out << "  [" << (i + 1) << "] " << definitions[i].name;
        if (!definitions[i].description.empty()) {
            out << " - " << definitions[i].description;
        }
        out << "\n";
    }

    out << "  [0] 返回\n";
    out << "  [Q] 退出\n";
}

PageAction CharacterSelectPage::handleInput(std::istream& in, std::ostream& out) {
    const std::vector<CharacterDefinition>& definitions = characters.getDefinitions();
    std::string choice;

    while (true) {
        out << "请选择角色: ";
        if (!readToken(in, choice)) return PageAction::quit();

        if (choice == "0") return PageAction::pop();
        if (isQuitCommand(choice)) return PageAction::quit();

        int index = 0;
        if (parseIndex(choice, static_cast<int>(definitions.size()), index)) {
            return PageAction::push(PageId::CharacterPanel,
                                    definitions[static_cast<std::size_t>(index - 1)].id);
        }

        out << "无效角色编号，请重新输入。\n";
    }
}

CharacterPanelPage::CharacterPanelPage(CharacterDefinition selectedCharacter,
                                       const PlayerState& playerState)
    : character(std::move(selectedCharacter)), player(playerState) {}

void CharacterPanelPage::render(std::ostream& out) const {
    const CombatEntity& actor = player.getActor();
    const PrimaryAttributes& attributes = actor.getAttributes();
    const CombatPanel& panel = actor.getPanel();

    out << "\n【角色面板】\n";
    out << "角色: " << character.name << "\n";
    if (!character.description.empty()) {
        out << "介绍: " << character.description << "\n";
    }
    out << "等级: " << actor.getLevel()
        << "  经验: " << actor.getExperience() << "/"
        << actor.getExperienceToNextLevel() << "\n";
    out << "生命: " << panel.currentHp << "/" << panel.maxHp
        << "  魔法: " << panel.currentMp << "/" << panel.maxMp << "\n";
    out << "力量: " << attributes.strength
        << "  智慧: " << attributes.intelligence
        << "  敏捷: " << attributes.agility << "\n";
    out << "攻击: " << panel.attack
        << "  护甲: " << panel.armor
        << "  魔法攻击: " << panel.magicAttack
        << "  魔法抗性: " << panel.magicResistance << "\n";
    out << "金币: " << player.getGold() << "\n";

    out << "装备: 无\n";
    out << "携带物品: ";
    const std::vector<LootDrop>& inventory = player.getInventory();
    if (inventory.empty()) {
        out << "无\n";
    } else {
        out << "\n";
        for (const LootDrop& drop : inventory) {
            out << "  - " << drop.name << " x" << drop.quantity << "\n";
        }
    }

    out << "\n  [1] 开始游戏\n";
    out << "  [0] 返回\n";
    out << "  [Q] 退出\n";
}

PageAction CharacterPanelPage::handleInput(std::istream& in, std::ostream& out) {
    std::string choice;
    while (true) {
        out << "请选择: ";
        if (!readToken(in, choice)) return PageAction::quit();

        if (choice == "1") return PageAction::startGame();
        if (choice == "0") return PageAction::pop();
        if (isQuitCommand(choice)) return PageAction::quit();

        out << "无效选项，请重新输入。\n";
    }
}
