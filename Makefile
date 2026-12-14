# 《清大宿舍抽籤季》Makefile
# 用法：mingw32-make                編譯出 build/game.exe（最佳化版）
#       mingw32-make run            編譯後執行
#       mingw32-make DEBUG=1        編譯出 build/debug/game.exe（含除錯資訊，給 VS Code F5 用）
#       mingw32-make DEBUG=1 run    編譯除錯版後執行
#       mingw32-make clean          刪除 build/
#
# macOS：make run                 編譯並執行 build/game
#
# 注意：Windows 下固定用 cmd.exe 執行指令，
#       這樣不管從 PowerShell 還是 Git Bash 呼叫，行為都一樣。
#       路徑一律用相對路徑（專案資料夾名稱含空白，用絕對路徑會出錯）。

ifeq ($(OS),Windows_NT)
SHELL := cmd.exe
endif

CXX := g++

# DEBUG=1 → 除錯版：不最佳化、加 -g，輸出到 build/debug/（和一般版分開，切換時不用 clean）
ifeq ($(DEBUG),1)
BUILD_DIR := build/debug
OPT_FLAGS := -O0 -g
else
BUILD_DIR := build
OPT_FLAGS := -O2
endif
ifeq ($(OS),Windows_NT)
TARGET := $(BUILD_DIR)/game.exe
else
TARGET := $(BUILD_DIR)/game
endif

# Allegro 需要的模組
ALLEGRO_MODULES := allegro-5 allegro_main-5 allegro_image-5 allegro_font-5 \
                   allegro_ttf-5 allegro_primitives-5 allegro_audio-5 allegro_acodec-5

CXXFLAGS := -std=c++17 -Wall -Wextra $(OPT_FLAGS) -MMD -MP -Isrc \
            $(shell pkg-config --cflags $(ALLEGRO_MODULES))
LDLIBS := $(shell pkg-config --libs $(ALLEGRO_MODULES))

# 遞迴找出 src/ 底下所有 .cpp（GNU make 沒有內建遞迴 wildcard）
rwildcard = $(foreach d,$(wildcard $(1:=/*)),$(call rwildcard,$d,$2) $(filter $(subst *,%,$2),$d))
SRCS := $(call rwildcard,src,*.cpp)
OBJS := $(patsubst src/%.cpp,$(BUILD_DIR)/obj/%.o,$(SRCS))
DEPS := $(OBJS:.o=.d)

.PHONY: all run clean

all: $(TARGET)

# Rebuild objects from older manual builds that did not generate header dependencies.
MISSING_DEPS := $(filter-out $(wildcard $(DEPS)),$(DEPS))
ifneq ($(strip $(MISSING_DEPS)),)
.PHONY: force-depfile
$(MISSING_DEPS:.d=.o): force-depfile
endif

$(TARGET): $(OBJS)
	$(CXX) $(OBJS) -o $@ $(LDLIBS)

# 每個 .cpp 編成 $(BUILD_DIR)/obj/ 底下對應路徑的 .o；資料夾不存在就先建立
$(BUILD_DIR)/obj/%.o: src/%.cpp
ifeq ($(OS),Windows_NT)
	@if not exist $(subst /,\,$(@D)) mkdir $(subst /,\,$(@D))
else
	@mkdir -p "$(@D)"
endif
	$(CXX) $(CXXFLAGS) -c $< -o $@

run: $(TARGET)
ifeq ($(OS),Windows_NT)
	$(subst /,\,$(TARGET))
else
	"$(TARGET)"
endif

clean:
ifeq ($(OS),Windows_NT)
	@if exist build rmdir /s /q build
else
	rm -rf build
endif

-include $(DEPS)
