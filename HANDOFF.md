# HANDOFF.md — Claude Session 交接

> 只在 Claude 判斷 session 太長、需要切換時更新。內容是**最近約 20 則對話的重點**，讓下一個 session 無縫接軌。
> 專案內容請看 `Plan.md`；偏好請看 `CLAUDE.md`；組員 A 私人時程與今日目標看 `CLAUDE.local.md`。

最後更新：2026-12-08 15:15（session 2，因 token 額度即將用完而交接；18:20 重置後繼續）

## 目前正在進行：搶蝸牛殼自主實作循環
- **授權（組員 A 2026-12-08）**：搶蝸牛殼（計畫 005 + 002 M3–M6）由 Claude 連續實作：實作子代理 → **新的**獨立審查子代理（依 `docs/templates/review_template.md`，結果附在計畫檔文末並 commit）→ 有 🔴 就修再重審（3 輪未過問組員 A）→ 通過就直接做下一個里程碑。**不用每個里程碑停下試玩**；只有重大設計改變（偏離已核准計畫／proposal、砍功能、改 `Character`/`Skill` 等共用介面）才停下問。每階段在對話簡短回報。見記憶 `autonomous-crown-loop`。
- worktree：`C:/Users/User/Documents/NTHU GRADE 3/I2P2/final_project_crown`，分支 `plan/001-002-core-and-crown`（每個里程碑都已 commit + push）。
- 進度：
  | 里程碑 | commit | 審查 |
  |---|---|---|
  | 005 校園地圖（M2 增補） | `c4e9381` | 通過（`aea3976`），🟡 已在 M3 修 |
  | M3 搶殼／計時／勝負／倒數／HUD | `f9a2857` | 通過（`58fd709`），🟡 已在 M4 修 |
  | M4 加速＋四大招＋`src/ui/CooldownIcon`（★共用元件） | `173bf3a` | 通過（`3df5984`），🟡 在 M5 修 |
  | M5 狗＋6 道具＋狀態圖示 | `db2d64c` | 通過（`d1cac71`），🟡 在 M6 修 |
  | M6 舍監＋跳下高台＋BGM/音效＋收尾 | **實作子代理執行中**（若中斷：看分支有無 `feat: M6` commit，沒有就重開；先修 002 文末 M5 審查 🟡） | — |

## 下一步
1. 確認 M4 審查結果（002 文末）。有 🔴 → 開實作子代理修 → 新審查子代理重審。
2. 開 M5 實作子代理（prompt 格式同前：工作目錄、讀 AGENTS/HANDOFF(worktree 內 Codex 版)/002 全文、0 warning、跑 002 §5 [M5] 截圖並 Read PNG、勾選與更新文件、commit+push、不開 PR、回報試玩清單）。**M5 開頭先修**：
   - M4 審查的 🟡（若有）。
   - Roachy 範圍圈（及 Mystery 原點標記）改畫在最上層，不被圍欄等地標蓋住（Claude 已決定）。
   - 冷卻秒數「6」與按鍵提示「G」字型易混淆 → 調整（例如按鍵提示改小字/不同顏色或位置）。
   - 開局中央附近有紅色小「]」符號（M4 前就存在），查原因並修。
3. M5 審查 → M6 實作 → M6 審查 → 全部完成後：`git merge main` 進分支（main 有 `f87b94c`、`ecba916` 兩個文件 commit）、開 PR 到 main（標註 ★ `src/ui/CooldownIcon`），附**完整試玩清單**給組員 A 一次實機測完。

## 其他狀態
- Proposal 12/7 已繳交，存為 `docs/proposal/proposal_submitted.pdf`。之後改 proposal 功能要先寫信問助教。
- 對打：見下方「對打自主實作循環」（另一個 session 負責，兩邊互不干擾）。
- 組員 B 自 11/22 後沒有新進度（織圍巾程式、大廳/設定計畫都還沒開始）；半成品影片 12/14 截止；對打 F1 已完成，預計 12/12 前 merge 到 main。

---

## 對打自主實作循環（另一個 Claude session，2026-12-08 15:20）
- **授權（組員 A 2026-12-08）**：對打 003 F1→F2、006 F3、007 美術音效由 AI 自主連續做；每個里程碑自行截圖驗證動畫／打擊／手感＋獨立 AI 程式審查後直接進下一個；只有重大設計修改才停下問；每階段在對話框簡短回報。**不碰** `../final_project_crown` 與 `plan/001-002-core-and-crown`。
- worktree：`C:/Users/User/Documents/NTHU GRADE 3/I2P2/final_project_fighting`，分支 `plan/003-fighting-core`（已 push）。
- 編譯／截圖（Git Bash）：先 `export PATH="/c/msys64/ucrt64/bin:$PATH"`，再 `mingw32-make`；`./build/game.exe --screenshot fighting <frames> <out.png> --input "125:P1_RIGHT:down;195:P1_A1:tap" --set p1hp=5 --shot-at a,b [--debug-draw]`（`--set` 支援 p1hp/p2hp/p1pos/p2pos/time）。PATH 加了 msys 後 python 找不到 PIL，拼圖要另外執行。

| 項目 | 狀態 |
|---|---|
| 計畫 003 F1 | 完成 `b3ff63d`＋試玩回饋 `27d416d`（推擠不可穿透、站在平台上不會被推出邊緣、跳躍初速 850） |
| F1 程式審查 | 獨立子代理審查進行中（若中斷 → 重開新的審查子代理，審 `git diff main...HEAD -- src/`） |
| F1 PR | 審查通過後開 PR → squash merge 到 main（已授權，**12/12 前**，供組員 B 錄影）→ 分支 `git merge main` 後繼續 F2 |
| F2 | 未開始（003 步驟 9–15） |
| 計畫 006 F3 角色差異與地圖 | 草稿 `0d231e6`，尚未審查 |
| 計畫 007 F4 美術動畫音效 | 草稿 `0d231e6`，尚未審查；背景要封面圖水準：成功湖畔黃昏、宿舍頂樓入夜 |

- 下一步：F1 審查 → 修 → PR/merge → 006、007 各開獨立審查子代理 → F2 實作 → 006 → 007。
- 美術：GPT 圖像模型以原素材為參考（原作者同意），呼叫方式見記憶 `gpt-image-via-codex`。對打技能類別不可與 crown 的 `MysteryDashSkill`、`RoachPullSkill` 同名。
