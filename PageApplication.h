#pragma once
#include "CharacterSystem.h"
#include "Page.h"
#include "PlayerState.h"

#include <iosfwd>
#include <memory>
#include <vector>

// ============================================
// PageApplication
// 负责页面的入栈/出栈、输入输出驱动以及页面之间的导航。
// 具体页面只返回 PageAction，不直接操作页面栈。
// ============================================
class PageApplication {
public:
    PageApplication(std::istream& in, std::ostream& out,
                    unsigned int seed, const CharacterSystem& characters);

    void run(PageId startPage);

    bool gameRequested() const { return gameRequestedFlag; }
    std::unique_ptr<PlayerState> takeSelectedPlayer();

private:
    std::unique_ptr<Page> makePage(PageId id);
    void pushPage(PageId id);
    void handleAction(const PageAction& action);

    std::istream& in;
    std::ostream& out;
    unsigned int seed;
    const CharacterSystem& characters;

    std::vector<std::unique_ptr<Page>> pageStack;
    std::unique_ptr<PlayerState> selectedPlayer;
    CharacterDefinition selectedCharacter;
    bool gameRequestedFlag = false;
    bool quitRequestedFlag = false;
};
