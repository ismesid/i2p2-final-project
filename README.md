# 清大宿舍抽籤季

I2P2 2026 期末專題：Allegro 5 + C++ 雙人同機小遊戲合集。

## 如何編譯與執行（Windows）

### 1. 安裝環境（已裝過 MSYS2 + Allegro 可跳過）
1. 安裝 MSYS2：`winget install --id MSYS2.MSYS2 -e`（或到 https://www.msys2.org 下載安裝檔，裝在預設的 `C:\msys64`）
2. 開啟「MSYS2 UCRT64」終端機，執行（可能要跑兩次，中途視窗會自動關閉就重開再跑）：
   ```bash
   pacman -Syu
   ```
3. 安裝編譯器與 Allegro 5：
   ```bash
   pacman -S --needed mingw-w64-ucrt-x86_64-toolchain mingw-w64-ucrt-x86_64-allegro mingw-w64-ucrt-x86_64-pkgconf mingw-w64-ucrt-x86_64-make
   ```
4. 把 `C:\msys64\ucrt64\bin` 加到 Windows 使用者環境變數 `PATH`，然後**重開**終端機。
   確認：`g++ --version` 與 `mingw32-make --version` 都能執行。

### 2. 下載並啟動
在 PowerShell 或「MSYS2 UCRT64」終端機：
```bash
git clone https://github.com/ismesid/i2p2-final-project.git
cd i2p2-final-project
mingw32-make run
```
- `mingw32-make run`：編譯後直接開啟遊戲（第一次編譯約 1 分鐘）。
- 之後也可以直接雙擊 `build\game.exe` 啟動（程式會自動找到 `assets/` 資料夾）。
- 想重新編譯全部：`mingw32-make clean` 再 `mingw32-make`。

### 常見問題
| 狀況 | 原因與解法 |
|---|---|
| `mingw32-make` / `g++` 找不到 | `C:\msys64\ucrt64\bin` 沒加進 PATH，或加了但沒重開終端機 |
| 雙擊 `game.exe` 說缺少 `allegro-5.2.dll` 等 DLL | 同上，PATH 沒設好；或改在終端機用 `mingw32-make run` 啟動 |
| `pkg-config` 錯誤、找不到 `allegro.h` | 第 3 步沒裝完整，重新執行該行 `pacman -S` |

## 操作
兩位玩家共用同一個鍵盤（預設鍵位）：

| | 移動 | 動作 1 / 2 / 3 |
|---|---|---|
| 玩家 1 | `W` `A` `S` `D` | `F` / `G` / `H` |
| 玩家 2 | 方向鍵 | `,` / `.` / `/` |

- 選單：上下移動、`Enter`／空白鍵／動作 1 確認，也可用滑鼠點選。
- 小遊戲開場會顯示該遊戲的按鍵說明；遊戲中按 `Esc` 暫停。

## 專案文件（組員用）
1. [AGENTS.md](AGENTS.md)：共同規定、工作流程、資料夾規則
2. [Plan.md](Plan.md)：專案總覽、分工、進度
3. [docs/proposal/proposal.md](docs/proposal/proposal.md)：Proposal
4. [docs/workflow.md](docs/workflow.md)：AI 協作流程
