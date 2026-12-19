#pragma once
#include <iosfwd>

namespace TextUi {

// 清屏：Windows 用 cls，Linux/WSL 用 clear
void clearScreen();

// 页面和游戏共用的标题栏，同时显示当前全局种子
void printHeader(std::ostream& out, unsigned int seed);

}  // namespace TextUi
