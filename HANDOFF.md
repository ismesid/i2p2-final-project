# HANDOFF.md — Claude Session 交接

> 只在 Claude 判斷 session 太長、需要切換時更新。內容是**最近約 20 則對話的重點**，讓下一個 session 無縫接軌。
> 專案內容請看 `Plan.md`；偏好請看 `CLAUDE.md`；組員 A 私人時程與今日目標看 `CLAUDE.local.md`。

最後更新：2026-11-22 晚（session 1 結尾）

## 目前正在進行
**背景開發：計畫 001（核心框架）+ 002（搶蝸牛殼移植）**
- git worktree：`C:/Users/User/Documents/NTHU GRADE 3/I2P2/final_project_crown`，分支 `plan/001-002-core-and-crown`（尚未 push）。
- 計畫檔：worktree 內 `docs/plans/001-core-framework.md`、`docs/plans/002-crown-port.md`（草稿 commit `463a38d`）。
- 流程進度：計畫已寫 → **第 1 輪獨立審查進行中**（審查 AI 會把結果附在兩份計畫的「審查紀錄」並在 worktree commit）。
- 組員 A 授權：**AI 審查通過即視為核准**，可直接實作；實作完成 → 獨立 AI 程式審查 → push 分支 → 開 PR（大改動），由組員 A 自審 merge。
- 若新 session 接手：上一個 session 的子代理無法再接續，請改開新的子代理：
  1. 讀 worktree 兩份計畫的審查紀錄，看最新判定。
  2. 「需修改」→ 開撰寫子代理依意見修改 → 開**新的**審查子代理重審（最多 3 輪，3 輪未過問組員 A）。
  3. 「通過」→ 開實作子代理在 worktree 實作（用 `--screenshot` 參數 + Read PNG 驗證畫面）→ 程式審查子代理 → push + `gh pr create`。
  4. 提醒實作子代理：繪者是吳是悅（main 的 `assets/CREDITS.md` 已登記，避免衝突）；角色圖對應 `Conan`=Student、`Angel`=Roachy、`Heiji`=Bob、`Kid`=Mystery，複製時改名 snake_case；`Kazuha` 不用；worktree 是從較舊 main 切的，實作前先 `git merge main` 取得最新 proposal／design。

## 本 session 完成的事（摘要）
- 環境：MSYS2 UCRT64 + g++ 16.2 + Allegro 5.2.11 已裝並驗證；`C:\msys64\ucrt64\bin` 加入使用者 PATH；專案 `.vscode/settings.json` 指向 MSYS2（全域 VS Code 仍是 `C:\MinGW`，組員 A 其他作業不受影響）。
- Repo：https://github.com/ismesid/i2p2-final-project（private）；隊友 `kodama-suika` 已邀請；repo 內 git email 用 GitHub noreply。
- 文件：`AGENTS.md`（共同規定、工作流程、資料夾、分支規則）、`docs/workflow.md`、`docs/templates/`、`Plan.md`（含組員 B 待辦、計畫清單）、`docs/proposal/proposal.md`、`docs/design/crown.md`、`docs/design/fighting.md`、`assets/CREDITS.md`。
- 規則決策：組員 A 可直推 main（大改動開 PR 自審）；組員 B 一律 PR 由組員 A merge；計畫審查各自負責，組員 A 只審隊友最終程式碼。
- 設計決策：遊戲名《清大宿舍抽籤季》（King of the House）；故事模式（搶蝸牛殼 → 對打 → 織圍巾）＋自由模式；對打＝招式全保留、2 地圖、無補給箱、場外擊落；搶蝸牛殼維持俯視角；全作像素風＋清大。
- 舊作：繪者吳是悅同意沿用、無限制；助教確認可沿用舊作玩法與素材。

## 等待中
- 隊友補 proposal §7 織圍巾（及 §8 排行榜織圍巾項目）→ 開 PR → 組員 A merge → Claude 轉 PDF（存 `docs/proposal/proposal_submitted.pdf`）→ 繳交（截止 12/7，建議提早）。
- 背景 001/002 審查結果。

## 下一步
1. 處理 001/002 審查結果（見上方流程）。
2. 001/002 PR 開出後：協助組員 A 審查並**講解程式**（11/24 前要讀懂，Demo 要能解釋）。
3. 001 merge 後：寫計畫 003 對打核心（依 `docs/design/fighting.md`），11/29 前完成（半成品影片靠它）。
