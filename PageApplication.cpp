#include "PageApplication.h"
#include "Pages.h"
#include "TextUi.h"

#include <ostream>
#include <utility>

PageApplication::PageApplication(std::istream& input, std::ostream& output,
                                 unsigned int seedValue,
                                 const CharacterSystem& characterSystem)
    : in(input),
      out(output),
      seed(seedValue),
      characters(characterSystem) {}

std::unique_ptr<PlayerState> PageApplication::takeSelectedPlayer() {
    return std::move(selectedPlayer);
}

std::unique_ptr<Page> PageApplication::makePage(PageId id) {
    switch (id) {
        case PageId::MainMenu:
            return std::make_unique<MainMenuPage>();
        case PageId::DungeonEntry:
            return std::make_unique<DungeonEntryPage>();
        case PageId::GameHistory:
            return std::make_unique<PlaceholderPage>(
                "游戏历史", "游戏历史记录功能尚未实现。");
        case PageId::Settings:
            return std::make_unique<PlaceholderPage>(
                "设置", "设置功能尚未实现。");
        case PageId::OldSave:
            return std::make_unique<PlaceholderPage>(
                "旧存档", "存档功能尚未实现。");
        case PageId::CharacterSelect:
            return std::make_unique<CharacterSelectPage>(characters);
        case PageId::CharacterPanel:
            if (selectedPlayer) {
                return std::make_unique<CharacterPanelPage>(
                    selectedCharacter, *selectedPlayer);
            }
            return nullptr;
    }
    return nullptr;
}

void PageApplication::pushPage(PageId id) {
    std::unique_ptr<Page> page = makePage(id);
    if (!page) {
        out << "无法创建页面。\n";
        quitRequestedFlag = true;
        return;
    }
    pageStack.push_back(std::move(page));
}

void PageApplication::handleAction(const PageAction& action) {
    switch (action.type) {
        case PageAction::Type::Push:
            if (action.nextPage == PageId::CharacterPanel) {
                const CharacterDefinition* definition =
                    characters.find(action.characterId);
                if (!definition) {
                    out << "找不到角色。\n";
                    quitRequestedFlag = true;
                    return;
                }

                std::unique_ptr<PlayerState> player =
                    characters.createPlayer(definition->id, 1);
                if (!player) {
                    out << "无法创建角色。\n";
                    quitRequestedFlag = true;
                    return;
                }

                selectedCharacter = *definition;
                selectedPlayer = std::move(player);
            }
            pushPage(action.nextPage);
            break;

        case PageAction::Type::Pop:
            if (!pageStack.empty()) pageStack.pop_back();
            break;

        case PageAction::Type::Quit:
            quitRequestedFlag = true;
            break;

        case PageAction::Type::StartGame:
            if (selectedPlayer) {
                gameRequestedFlag = true;
            } else {
                out << "尚未选择角色。\n";
            }
            break;
    }
}

void PageApplication::run(PageId startPage) {
    pushPage(startPage);

    while (!quitRequestedFlag && !gameRequestedFlag && !pageStack.empty()) {
        Page& page = *pageStack.back();

        TextUi::clearScreen();
        TextUi::printHeader(out, seed);
        page.render(out);

        PageAction action = page.handleInput(in, out);
        handleAction(action);
    }
}
