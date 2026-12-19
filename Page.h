#pragma once
#include <iosfwd>
#include <string>

enum class PageId {
    MainMenu,
    DungeonEntry,
    GameHistory,
    Settings,
    OldSave,
    CharacterSelect,
    CharacterPanel
};

struct PageAction {
    enum class Type {
        Push,
        Pop,
        Quit,
        StartGame
    };

    Type type = Type::Pop;
    PageId nextPage = PageId::MainMenu;
    std::string characterId;

    static PageAction push(PageId next, const std::string& selectedCharacterId = {}) {
        PageAction action;
        action.type = Type::Push;
        action.nextPage = next;
        action.characterId = selectedCharacterId;
        return action;
    }

    static PageAction pop() {
        PageAction action;
        action.type = Type::Pop;
        return action;
    }

    static PageAction quit() {
        PageAction action;
        action.type = Type::Quit;
        return action;
    }

    static PageAction startGame() {
        PageAction action;
        action.type = Type::StartGame;
        return action;
    }
};

// ============================================
// Page
// 页面只负责展示内容和解析输入，真正的页面导航由 PageApplication 执行。
// ============================================
class Page {
public:
    virtual ~Page() = default;

    virtual void render(std::ostream& out) const = 0;
    virtual PageAction handleInput(std::istream& in, std::ostream& out) = 0;
};
