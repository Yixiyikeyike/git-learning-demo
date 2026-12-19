#include "TextUi.h"

#include <cstdlib>
#include <ostream>

namespace TextUi {

void clearScreen() {
#ifdef _WIN32
    int result = std::system("cls");
#else
    int result = std::system("clear");
#endif
    (void)result;  // 清屏失败不影响游戏继续运行
}

void printHeader(std::ostream& out, unsigned int seed) {
    out << "╔════════════════════════════════════╗\n";
    out << "║     简易地牢探险 v0.1 (STL 演示版)    ║\n";
    out << "╚════════════════════════════════════╝\n";
    out << "  当前种子: " << seed << "\n\n";
}

}  // namespace TextUi
