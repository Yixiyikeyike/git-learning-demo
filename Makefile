# ============================================
# Makefile - 编译当前目录下的所有 .cpp 文件
# 用法（WSL / Linux）: make
# 用法（Windows）: 使用 GNU Make 4.x，或在 WSL 里运行 make
# ============================================

CXX := g++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -O2
LDFLAGS ?=

OUT_DIR := output

# 自动识别 Windows / Linux，决定可执行文件后缀和产物目录
ifeq ($(OS),Windows_NT)
    EXE        := .exe
    BUILD_DIR  := build/windows
    RUN_TARGET = $(OUT_DIR)\main$(EXE)
else
    EXE        :=
    BUILD_DIR  := build/linux
    RUN_TARGET = ./$(OUT_DIR)/main$(EXE)
endif

# 目录操作统一用 sh 命令：WSL 原生支持；本机 Windows 的 GNU make 也会调用 sh.exe
MKDIR_P = mkdir -p "$(1)"
RMDIR   = rm -rf "$(1)"

# 迷雾与字符画渲染模块（显式登记，确保包含在构建中）
MAP_MODULES := FogOfWar.cpp AsciiMapRenderer.cpp

# 战斗系统模块（显式登记，确保包含在构建中）
COMBAT_MODULES := \
    CombatStats.cpp \
    CombatEntity.cpp \
    Skill.cpp \
    Random.cpp \
    Battle.cpp \
    CombatantFactory.cpp \
    PlayerState.cpp \
    CombatReward.cpp \
    CombatSystem.cpp

# 作弊码与状态系统模块（显式登记，确保包含在构建中）
CHEAT_MODULES := \
    StatusEffect.cpp \
    CheatStatus.cpp \
    CheatSystem.cpp

# 扫描当前目录所有 .cpp（并合并上面显式登记的模块，sort 负责去重），
# 自动生成对应的 .o 文件
SOURCES := $(sort $(wildcard *.cpp) $(MAP_MODULES) $(COMBAT_MODULES) $(CHEAT_MODULES))
OBJECTS := $(patsubst %.cpp,$(BUILD_DIR)/%.o,$(SOURCES))
DEPS    := $(OBJECTS:.o=.d)
TARGET  := $(OUT_DIR)/main$(EXE)

.PHONY: all run clean rebuild

all: $(TARGET)

# 链接：把所有 .o 合成一个可执行文件
$(TARGET): $(OBJECTS)
	@$(call MKDIR_P,$(@D))
	$(CXX) $(LDFLAGS) -o $@ $^

# 编译：一个 .cpp 对应一个 .o；-MMD -MP 自动记录头文件依赖
$(BUILD_DIR)/%.o: %.cpp
	@$(call MKDIR_P,$(@D))
	$(CXX) $(CXXFLAGS) -MMD -MP -c $< -o $@

run: $(TARGET)
	$(RUN_TARGET)

clean:
	@$(call RMDIR,build)
	@$(call RMDIR,$(OUT_DIR))

rebuild: clean all

# 读取编译器生成的依赖文件，改头文件后相关 .cpp 会自动重编
-include $(DEPS)
