# 《清大宿舍抽籤季》Makefile
# 用法：mingw32-make        編譯出 build/game.exe
#       mingw32-make run    編譯後執行
#       mingw32-make clean  刪除 build/
#
# 注意：Windows 下固定用 cmd.exe 執行指令，
#       這樣不管從 PowerShell 還是 Git Bash 呼叫，行為都一樣。
#       路徑一律用相對路徑（專案資料夾名稱含空白，用絕對路徑會出錯）。

ifeq ($(OS),Windows_NT)
SHELL := cmd.exe
endif

CXX := g++
TARGET := build/game.exe

# Allegro 需要的模組
ALLEGRO_MODULES := allegro-5 allegro_main-5 allegro_image-5 allegro_font-5 \
                   allegro_ttf-5 allegro_primitives-5 allegro_audio-5 allegro_acodec-5

CXXFLAGS := -std=c++17 -Wall -Wextra -O2 -MMD -MP -Isrc \
            $(shell pkg-config --cflags $(ALLEGRO_MODULES))
LDLIBS := $(shell pkg-config --libs $(ALLEGRO_MODULES))

# 遞迴找出 src/ 底下所有 .cpp（GNU make 沒有內建遞迴 wildcard）
rwildcard = $(foreach d,$(wildcard $(1:=/*)),$(call rwildcard,$d,$2) $(filter $(subst *,%,$2),$d))
SRCS := $(call rwildcard,src,*.cpp)
OBJS := $(patsubst src/%.cpp,build/obj/%.o,$(SRCS))
DEPS := $(OBJS:.o=.d)

.PHONY: all run clean

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(OBJS) -o $@ $(LDLIBS)

# 每個 .cpp 編成 build/obj/ 底下對應路徑的 .o；資料夾不存在就先建立
build/obj/%.o: src/%.cpp
	@if not exist $(subst /,\,$(@D)) mkdir $(subst /,\,$(@D))
	$(CXX) $(CXXFLAGS) -c $< -o $@

run: $(TARGET)
	build\game.exe

clean:
	@if exist build rmdir /s /q build

-include $(DEPS)
