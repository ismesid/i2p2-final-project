# 015 交接 prompt（給組員 B 的 AI：GPT Codex）

> 用法：組員 B 把下面「---」之間的整段貼給 Codex。
> 組員 A 2026-12-21 授權：**本計畫 015 特別允許直接 push 到 `main`**（例外於 `AGENTS.md`「組員 B 一律開 PR」的規定，只限計畫 015）。

---

你要接手實作本專案的**計畫 015：排行榜輸入名字**。專案是 C++17 + Allegro 5 的學生期末專題，文件用繁體中文。

## 開始前
1. `git pull origin main`，確認在最新的 `main`。
2. 依序讀：`AGENTS.md`、`docs/rules/project_rule.md`（只需看重點）、`Plan.md`、`HANDOFF.md` 最上面的「session 9」、**`docs/plans/015-leaderboard-name.md` 全文（含文末審查紀錄）**。
3. 計畫的設計以 015 計畫檔為準；**不要做計畫以外的功能**。

## 確認計畫審查狀態（必做）
看 015 計畫檔表頭的「狀態」和文末「審查紀錄」：
- **已有一輪判定「通過」** → 直接進入實作。
- **最後一輪是「需修改」，而且每條意見都已有「回覆」、計畫本文也已照改** → 你要扮演**獨立審查者**做下一輪審查：依 `docs/templates/review_template.md` 格式，對照實際程式碼檢查，結果附加在審查紀錄最後。通過就實作；有 🔴 就修改計畫、在意見下回覆，再審一次。**最多到第 3 輪**，第 3 輪仍未通過就停下來，請組員 B 轉告組員 A。
- **最後一輪是「需修改」但意見還沒回覆** → 先依意見逐條修改計畫並填「回覆」，再照上一點做下一輪審查。
- 組員 A 已決定（不用再問）：只有擠進前 5 名才跳輸入框；故事模式三關結束後依序輸入 P1、P2 名字，輸入完顯示排行榜。

## 實作
1. 照計畫 §4 的步驟做，計畫 §3 的設計為準。
2. 這次會改到**組員 A 負責的共用介面**：`src/core/SaveManager`、`InputManager`、`GameSession.h`、`DebugOptions`、`Game.cpp`，以及 `src/scenes/ResultScene`、`StoryFlow`、`LeaderboardScene`、`SceneFactory`，並新增 `src/ui/NameInput`、`src/scenes/NameEntryScene`。這是計畫內容，可以改，但**只改計畫列到的地方**。
3. 程式要簡單易讀，關鍵處寫中文註解說明「為什麼這樣設計」（組員要能在 Demo 解釋）。
4. 遵守 `AGENTS.md` 程式風格：類別 PascalCase、函式變數 camelCase、`#pragma once`、標頭不用 `using namespace std;`。

## 驗證
1. Windows（MSYS2 UCRT64）：`mingw32-make` 必須 **0 warning**。在 Git Bash 要先 `export PATH="/c/msys64/ucrt64/bin:$PATH"`。macOS 若無法完整建置，至少確保程式碼可編譯、不含平台專屬寫法，並在 commit 訊息註明未在 Windows 驗證。
2. 照計畫 §5 驗收清單逐項檢查。可用截圖模式：`./build/game.exe --screenshot <scene> <frames> <out.png> [--p1 bob] [--set key=value] [--input "幀:鍵:tap;..."]`，截圖存到 repo 外的暫存資料夾，打開圖片確認。截圖模式不會寫存檔。
3. 遊戲開著時編譯會連結失敗（`game.exe` 被鎖），要先關掉遊戲。

## 程式審查
實作完成後，用一個**新的、沒有參與實作的** AI 對話做程式審查（範圍：本計畫的 diff），依 `docs/templates/review_template.md` 輸出，結果貼到 015 計畫檔文末「程式審查紀錄」。有 🔴 就修好再審，最多 3 輪。

## 收尾與提交（本計畫特別允許直推 main）
1. 更新文件：
   - `README.md` §5.11（結算）、§5.12（Leaderboard）加上「輸入名字」的說明。
   - `Plan.md` 計畫清單加 015 一列，狀態寫「已完成」；決策紀錄加一列「排行榜可登記名字（組員 A 決定；組員 B 的 AI 依審查通過的計畫實作）」。
   - 015 計畫檔表頭狀態改成「完成」。
2. 再確認一次 `mingw32-make` 0 warning、遊戲能跑。
3. Commit 訊息：`feat: 計畫 015 排行榜輸入名字`，內文列出改到的共用介面（SaveManager、InputManager、GameSession、DebugOptions、Game.cpp、NameInput）。
4. `git pull --rebase origin main` 後 **直接 `git push origin main`**（組員 A 已特別授權，不用開 PR）。
5. 回報組員 B：做了什麼、驗收結果、要請組員 A 實機測的項目（真的用鍵盤打名字、Backspace、Esc 跳過、故事模式跑完三關輸入名字）。

## 注意
- 存檔格式會從 5 欄變 6 欄：**舊版程式會把新紀錄洗掉**，推上去之後提醒兩位組員都先 pull，Demo 機只用最新版。
- 不要改 `docs/proposal/`、`docs/rules/`、`AGENTS.md`、`CLAUDE.md`。
- 不要 commit `build/`、`save/`、`*.exe`、`reference/`。

---
