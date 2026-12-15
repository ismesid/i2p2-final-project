# HANDOFF.md — Claude Session 交接

> 只在 Claude 判斷 session 太長、需要切換時更新。內容是**最近約 20 則對話的重點**，讓下一個 session 無縫接軌。
> 專案內容請看 `Plan.md`；偏好請看 `CLAUDE.md`；組員 A 私人時程與今日目標看 `CLAUDE.local.md`。

最後更新：2026-12-15 12:45（session 3，token 即將用完而交接）

## 目前正在進行：計畫 011 對打演出升級（大招滿版動畫、格擋重做、細緻動畫）
- 計畫：`docs/plans/011-fighting-ultimate-guard-anim.md`。**組員 A 已核准**；第 3 輪審查需修改 → 組員 A 同意開第 4 輪 → **第 4 輪通過**。
- 分支 `plan/011-fighting-ultimate`（在主 repo 資料夾，不是 worktree），最新 commit `59a84fc` 已 push。**U1 程式大致完成、還沒做獨立程式審查、還沒給組員 A 試玩。**
- 組員 A 的決定：①大招發動時先凍結全場，在戰場內演角色專屬起手動畫（Mystery 整理領帶等），再播滿版插畫；②**凍結前就在格擋才擋得住大招**，凍結後才按擋不住。
- 美術構想由 GPT 6.3 Astra 發想（`codex.exe exec -m gpt-6.3-astra -s read-only --image=... -o reply.txt -`，見記憶 `art-generation-workflow`）。

### U1 已完成（截圖自測通過）
- `UltimateCutIn`（抽象）＋ `StudentCutIn`／`RoachyCutIn`／`BobCutIn`／`MysteryCutIn`：起手段＋滿版段一個計時器；工廠 `create()`。
- `FightingGame`：`updateFighting` 結尾 `checkUltimateEvents()` → `startCutIn`；演出中 `updateGame` 開頭 return（全場凍結）；同幀發動排隊；`ultimatePierce[2]`；`effects` 統一容器（`HitSpark`／`BlockBurst`）；`drawWindupLayer()`。
- `PlatformCharacter`：`ultimateEvent`、`isUsingHeavy`、`isInHeavyStartup`、`setUltimatePose`、`receiveHit(..., canBlock)`（打穿時 `guardStunTimer=0`）、拿掉藍條、格擋錨點高光 `drawGuardGlint`、擋下時繪製後縮。
- `Projectile::setPierceGuard`（Bob 重筆箭帶旗標）；`HitSpark` 移除 guard；刪 `guard_spark_*.png`；`FighterSprites` 加 `Ultimate`（`fight_ult_*`，缺圖退回重攻擊第 0 格）。
- 自測：四角色演出（含 P2 翻轉）、P2 凍結前格擋時冰藍高光、格擋規則 A–E（HP 條：凍結前擋＝只扣 2；凍結後才按＝扣 12，Student 與 Bob 都對）。截圖指令：`./build/game.exe --screenshot fighting 260 out.png --p1 bob --set p1energy=100 --set p1pos=560,600 --set p2pos=640,600 --input "120:P2_DOWN:down;130:P1_A2:tap" --shot-at 255`。

### U1 下一步
1. 截圖確認 `BlockBurst` 四角色的擋下特效、按住格擋的小高光（還沒看過）。
2. 開**新的**獨立子代理做程式審查（依 `docs/templates/review_template.md`），結果附在 011 文末。
3. 更新 `docs/design/fighting.md`（大招演出、凍結前格擋規則）、`Plan.md` 011 狀態。
4. 回報組員 A：U1 試玩清單（怎麼啟動＋做什麼→看到什麼），停下等回饋，再做 U2。

### 美術重畫（進行中，背景工作）
- 組員 A 回饋：新圖必須和**原作者 `walk_*` 圖**一致（不是 GPT 舊圖）；Roachy 格擋手臂太長、Bob 格擋看不出握什麼且沒有弓、Bob `fight_ult_0` 筆太靠近眼睛。Student 原圖就是只有左腳穿鞋。
- Astra 審查 36 格，列 17 格必須重畫（四角色 `fight_ult_0..2`、Student／Roachy／Bob `fight_guard_0`、Mystery `fight_light_1`、`fight_skill_0`），回覆：`scratchpad .../art2/astra_art_reply.txt`（含 prompt 與驗收清單）。
- 5 條 strip 已生成並後處理（已備份到 `reference/011-art/regen/`，gitignored：strip、`art_proc.py` 細顆粒版、`art_proc2.py` 對齊原作者像素格版、`montage.py`、`compare.png`、`out/`、Astra 驗收 `qa_reply.txt`）。
- Astra 驗收（對 art_proc v1）：動作與組員回饋大多改善（Roachy 手臂長度 OK、Bob 有弓有筆、筆離眼睛較遠、Student 單鞋正確），但 17 格都 FAIL，主因**像素顆粒太碎**：原作者每個邏輯像素約 Student/Roachy 4.75 px、Bob 4 px、Mystery 5 px。另有造型問題：Mystery 頭變小（約 -10~17%，建議直接貼回原頭）、Mystery skill_0 後腳碰地、Roachy ult 頭變小/觸角細/翅膀碎、Bob guard 握筆不明、Bob ult_0 筆再下移 2P。
- 組員 A 決定：Student/Bob/Mystery 用 art_proc2（對齊像素格）、Roachy 用 art_proc（細顆粒），Mystery 頭貼回原作者原圖（ult_2 旋轉 -12°）。**17 格已替換進 assets 並 commit**（成品備份 `reference/011-art/regen/final/`）。尚未處理的 Astra 意見（可給組員 A 試玩後再決定要不要再生）：Bob guard 握筆不明、Bob ult_0 筆再下移 2P、Mystery skill_0 後腳碰地、Roachy ult 頭略小/觸角細、Mystery ult_2 旋轉的問號鋸齒。
- 生成後：用 `scratchpad/.../cutin/wind_proc.py` 的流程（切格→以第 1 格校準縮放→鎖原色盤→去背→畫布對齊，頭頂超出就加高畫布）處理；**請 Astra 依原作者圖與退件條件驗收**，合格才給組員 A 看，再取代 assets 裡的檔案。scratchpad 可能被清掉：若不見了，重新照 `astra_art_reply.txt` 流程做（Astra 的 prompt 也可以重新請它寫）。

---

## （舊）搶蝸牛殼自主實作循環
- **授權（組員 A 2026-12-08）**：搶蝸牛殼（計畫 005 + 002 M3–M6）由 Claude 連續實作：實作子代理 → **新的**獨立審查子代理（依 `docs/templates/review_template.md`，結果附在計畫檔文末並 commit）→ 有 🔴 就修再重審（3 輪未過問組員 A）→ 通過就直接做下一個里程碑。**不用每個里程碑停下試玩**；只有重大設計改變（偏離已核准計畫／proposal、砍功能、改 `Character`/`Skill` 等共用介面）才停下問。每階段在對話簡短回報。見記憶 `autonomous-crown-loop`。
- worktree：`C:/Users/User/Documents/NTHU GRADE 3/I2P2/final_project_crown`，分支 `plan/001-002-core-and-crown`（每個里程碑都已 commit + push）。
- 進度：
  | 里程碑 | commit | 審查 |
  |---|---|---|
  | 005 校園地圖（M2 增補） | `c4e9381` | 通過（`aea3976`），🟡 已在 M3 修 |
  | M3 搶殼／計時／勝負／倒數／HUD | `f9a2857` | 通過（`58fd709`），🟡 已在 M4 修 |
  | M4 加速＋四大招＋`src/ui/CooldownIcon`（★共用元件） | `173bf3a` | 通過（`3df5984`），🟡 在 M5 修 |
  | M5 狗＋6 道具＋狀態圖示 | `db2d64c` | 通過（`d1cac71`），🟡 在 M6 修 |
  | M6 舍監＋跳下高台＋BGM/音效＋收尾 | `d915bbd`＋修正 | 通過 → **PR #5 已 squash merge 到 main（`c41fef2`，2026-12-09）**；待組員 A 依 PR #5 試玩清單實機試玩，問題走小修 |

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

## 對打自主實作循環（另一個 Claude session，2026-12-09 更新：**003／006／007 全部 merge，循環結束**）
- **授權（組員 A 2026-12-08）**：對打 003 F1→F2、006 F3、007 美術音效由 AI 自主連續做；每個里程碑自行截圖驗證動畫／打擊／手感＋獨立 AI 程式審查後直接進下一個；只有重大設計修改才停下問；每階段在對話框簡短回報。**不碰** `../final_project_crown` 與 `plan/001-002-core-and-crown`。
- worktree：`C:/Users/User/Documents/NTHU GRADE 3/I2P2/final_project_fighting`（007 分支已 merge 並刪除遠端；之後新工作從 main 開新分支）。
- 編譯／截圖（Git Bash）：先 `export PATH="/c/msys64/ucrt64/bin:$PATH"`，再 `mingw32-make`；`./build/game.exe --screenshot fighting <frames> <out.png> [--p1 bob] [--mode story] --set map=lakeside|rooftop --set guardian=p1 --set p1pos=x,y --set p1energy=100 --input "125:P1_A3:tap" --shot-at a,b [--debug-draw]`（map=/guardian= 寫最前面；Intro 120 幀）。拼圖腳本 `scratchpad/tools/montage.py`，用 `/c/Python314/python` 且不要加 msys PATH。

| 項目 | 狀態 |
|---|---|
| 計畫 003 F1＋F2 | **已 merge**（PR #3、#4） |
| 計畫 006 F3 | **已 merge**（PR #6，審查第 2 輪通過） |
| 計畫 007 F4 | **已 merge**（PR #7，2026-12-09，程式審查第 2 輪通過）：四角色各 15 張影格、兩張背景＋自製圖塊、火花、BGM＋8 個音效 |

- 下一步：等組員 A 實機試玩對打並判斷背景是否達封面水準（對照圖 `docs/plans/images/007-maps-vs-cover.png`）；回饋再開 `tune/` 或 `fix/` 分支。可選小修：影格中心偏 1–3 px、腳底透明邊約 3 px（007 審查 🟢-4）。
- 美術：GPT 圖像模型以原素材為參考（原作者同意），呼叫方式見記憶 `gpt-image-via-codex`。對打技能類別不可與 crown 的 `MysteryDashSkill`、`RoachPullSkill` 同名（已用 BookThrow／Flutter／Backstep／DashStrike）。
