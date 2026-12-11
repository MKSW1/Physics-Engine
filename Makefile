# Physics Engine -- 跨平台构建脚本
#
# Linux / macOS 上用于跑单元测试和基准测试（不链接 EasyX，用 tests/mock 里的
# graphics.h 替身把渲染层也一起编译，保证它的语法和逻辑没有问题）。
#
#   make test       编译并运行单元测试
#   make bench      跑 n=1..14 的完整模拟，与解析值逐位比对
#   make count      打印 n=8 的精确碰撞次数
#   make gui-check  只做编译检查（含 Windows 专属的 GUI 层）
#   make clean
#
# Windows 上的正式构建请直接用 Visual Studio 打开 Physics Engine.sln。

CC      ?= gcc
CXX     ?= g++
CFLAGS  ?= -std=c99 -O2 -Wall -Wextra -Wpedantic
CXXFLAGS?= -std=c++17 -O2 -Wall -Wextra
INC      = -I"Physics Engine" -Itests/mock
BUILD    = build

CORE_SRC = "Physics Engine/physics.c" "Physics Engine/analysis.c"
GUI_SRC  = "Physics Engine/render.cpp" "Physics Engine/app.cpp" "Physics Engine/main.cpp"

.PHONY: all test bench count gui-check clean

all: test

$(BUILD):
	@mkdir -p $(BUILD)

PE = Physics\ Engine

$(BUILD)/physics.o: $(PE)/physics.c | $(BUILD)
	$(CC) $(CFLAGS) $(INC) -c "$<" -o $@

$(BUILD)/analysis.o: $(PE)/analysis.c | $(BUILD)
	$(CC) $(CFLAGS) $(INC) -c "$<" -o $@

$(BUILD)/render.o: $(PE)/render.cpp | $(BUILD)
	$(CXX) $(CXXFLAGS) $(INC) -c "$<" -o $@

$(BUILD)/mock.o: tests/mock/mock_graphics.c | $(BUILD)
	$(CC) $(CFLAGS) $(INC) -c "$<" -o $@

$(BUILD)/test_core.o: tests/test_core.c | $(BUILD)
	$(CC) $(CFLAGS) $(INC) -c "$<" -o $@

$(BUILD)/test_core: $(BUILD)/test_core.o $(BUILD)/render.o $(BUILD)/mock.o $(BUILD)/physics.o $(BUILD)/analysis.o
	$(CXX) $(CXXFLAGS) $^ -o $@ -lm

test: $(BUILD)/test_core
	./$(BUILD)/test_core

$(BUILD)/main.o: $(PE)/main.cpp | $(BUILD)
	$(CXX) $(CXXFLAGS) $(INC) -DPE_NO_GUI -c "$<" -o $@

$(BUILD)/bench: $(BUILD)/main.o $(BUILD)/physics.o $(BUILD)/analysis.o $(BUILD)/mock.o
	$(CXX) $(CXXFLAGS) $^ -o $@ -lm

bench: $(BUILD)/bench
	./$(BUILD)/bench --bench 14

count: $(BUILD)/bench
	./$(BUILD)/bench --count 8

gui-check: | $(BUILD)
	$(CXX) $(CXXFLAGS) $(INC) -fsyntax-only $(GUI_SRC)
	@echo "gui-check: OK"

clean:
	rm -rf $(BUILD)
