# HANDOFF.md — Claude Session 交接

> 只在 Claude 判斷 session 太長、需要切換時更新。內容是**最近約 20 則對話的重點**，讓下一個 session 無縫接軌。
> 專案內容請看 `Plan.md`；偏好請看 `CLAUDE.md`；組員 A 私人時程與今日目標看 `CLAUDE.local.md`。

最後更新：2026-12-21（session 7：計畫 013 M1、M2 完成，M3 進行中；計畫 014 審查通過）

## ★★★ session 7 進度（2026-12-21）— **新 session 從這裡開始**
分支 `plan/013-demo-polish`（主 repo 資料夾），授權照舊「一路做完」（記憶 `autonomous-013-loop`）。

### 已完成（都已 commit＋push）
| 里程碑 | commit | 程式審查 |
|---|---|---|
| M1 設定、排行榜、結算角色名、BGM 音量 | `36b2748`、`8398593` | 通過 0 🔴（紀錄在 013 文末） |
| M2 暈眩動畫、狗腳印＋依距離狗叫、神秘人問號、拿掉頭上 P1/P2 | `7e3c7a0`、`3cef215` | 通過 0 🔴 |
- 組員 A 回饋已做：Settings／Leaderboard **全英文**；結算右側數據欄英文＋用角色名、**不寫 P1/P2**。
- **還沒做的文件**（留到最後）：Plan.md 決策紀錄（排行榜改成「單場勝利時間」、Settings/Leaderboard 改由 A 做、Plan.md:70 分工敘述）、計畫 014 條目、README 截圖。

### M3 美術（進行中；session 7 最後一個 commit 是「M3 進行中」）
- 已寫好、可編譯 0 warning、**還沒截圖驗證**：
  - `UiDraw::setPanelFrame()`＋`UiDraw::nineSlice()`，`panel()` 有框就畫九宮格（角 8 原圖像素、放大 3 倍、底色內縮 6）。
  - `CooldownIcon::setSlotFrame()`；`draw()` 新增 `dimmed`、`flashProgress`（有預設值，crown 不用改呼叫；M4 用）。
  - `DialogBox` 內側細線拿掉。
- **M3 還要做**：
  1. `Game` 在素材準備好後 `UiDraw::setPanelFrame(...frame_panel.png)`、`CooldownIcon::setSlotFrame(...frame_slot.png)`；用 `al_filename_exists` 判斷，缺檔傳 nullptr（`ResourceManager::bitmap()` 缺檔回洋紅圖，不是 null）。
  2. `VolumeSlider::draw` 改用 `slider_track/fill/knob.png`（track 133x11 內部 x3–130 y3–8；fill 128x7；knob 21x21）。
  3. 截圖檢查全部 15 個 `UiDraw::panel` 呼叫處（三款遊戲 ControlsGuide、DialogBox、CrownHud 技能格、Settings、Leaderboard、Result、PauseMenu…）。
  4. 搶殼抱殼動畫：`TopDownCharacter` 加 `carrying`，16 張 `carry_<dir>_0..3.png` 都存在才用，否則退回胸前殼；大招姿勢 → 胸前殼；`CrownPlayer::headDecorationHeight()` 抱殼時回 0、殼不畫在頭上。
  5. `StoryActor` 的 `POSE shell` 改用 `carry_right_0`（必要時翻轉）。**不改 lines.txt/scenes.txt（隊友的）**。
  6. ResultScene：搶殼勝者用 `carry_left_*` 往左走；對打勝者走到 WALK_TO_X 後跳 `dance_0..3`（以 walk_right_0 高度決定縮放，缺檔退回程式動畫）。
  7. `assets/CREDITS.md` 登記所有新 AI 圖（以吳是悅的角色為基準，GPT image 生成、Claude 後處理）。
  8. 0 warning → 截圖 → **新的**獨立審查子代理 → 結果貼 013 文末 → commit＋push。
- 已裝好的素材：`assets/images/ui/frame_panel.png`（112x69，內部已挖空）、`frame_slot.png`、`slider_*.png`、`ui/fighting/*.png`（hp_frame 242x40 內部 x41–234 y13–27、hp_fill、hp_lag、energy_frame 196x19 內部 x7–189 y6–15、energy_fill、energy_full、timer_frame 47x31、nameplate）、`effects/mystery_mark.png`、各角色 `carry_*`、`dance_*`（殼已改藍紫、Mystery 已貼回原頭）。
- **GPT 額度快沒了 → 不要重生圖**，有問題用後處理修。17 張生成圖都在 `reference/013-art/gen_<name>/<name>.png`，後處理腳本 `reference/013-art/{artlib,proc_carry,proc_dance,proc_sheet}.py`。

### M4 之後
- M4 對打 HUD：處理 `gen_icons/icons.png`（4x2，每格約 351px，像素約 7）→ `assets/images/ui/icons/fight_<char>_heavy/skill.png`；第 1 列重攻擊（student 木板、roachy 踢、bob 弓、mystery 拳），第 2 列技能（書、翅膀、後跳、衝刺）。用 ui/fighting 的框、`CooldownIcon`（dimmed＝能量不足、flash＝冷卻剛好）、keyLabel 從 InputManager 取，更新 fighting.md §6。
- M6 對打地圖：`WORLD_VIEW_SCALE 0.85`、頂樓 v2 → 湖畔 v2（素材 `gen_roof_*`、`gen_lake_*` 尚未後處理），fighting.md §5/§7。
- 最後：Plan.md、README、PR（標註 ★ 共用介面：SaveManager、InputManager::mouseHeld、VolumeSlider、PauseMenu、MiniGame、UiDraw、CooldownIcon、DialogBox；告知組員 B：Settings/Leaderboard、supply BGM 音量、暫停選單/ControlsGuide/DialogBox 外觀、StoryActor）。

### 計畫 014 Demo 模式（按 0 切換、無冷卻、招式無限）
- `docs/plans/014-demo-mode.md`：審查 3 輪，**第 3 輪通過**（0 🔴，🟢 已併入計畫）。
- **等組員 A 核准才能寫 code**。核准後在 013 分支另開一個 commit `feat: 計畫 014 Demo 模式`。

### 截圖小抄
- Git Bash：`export PATH="/c/msys64/ucrt64/bin:$PATH"`（沒加會 exit 127）。
- 新增的 `--set`：crown `stun=1|2`；result `outcome=…`、`game=crown|fighting|dandori`；leaderboard `tab=`。截圖模式不寫存檔。
- 用 Python 改原始碼要 `newline=''`，不然會變 CRLF（HANDOFF.md 本身是 CRLF）。

---

## ★★ 計畫 013 Demo 前打磨（2026-12-21 session 6）— 計畫背景
- **計畫檔**：`docs/plans/013-demo-polish.md`。**組員 A 已核准**（2026-12-21，AI 審查 3 輪，不跑第 4 輪）。
- **授權：一路做完**。不停下等試玩，每個里程碑只簡短回報；自己截圖驗證，並找獨立子代理做程式審查；只有重大設計改變或程式審查 3 輪未過才停下來問。見記憶 `autonomous-013-loop`。
- **Demo 12/24** → 全部里程碑都做。搶蝸牛殼和對打頭上的 P1／P2 都拿掉。
- **來源**：組員 A 實機試玩 16 項回饋＋追加三項：
  - 對打地圖可以大改（平台配置也可以重設計）
  - HUD 血條等要更符合風格
  - 對打可以稍微縮小人物，讓地圖更豐富 → 計畫用 `WORLD_VIEW_SCALE = 0.85` 縮小整個世界的畫法，遊戲數值不動
  - 對打角色頭上不要 P1／P2 標籤
  - 劇情台詞改由隊友負責（我們只改劇情裡的持殼姿勢）
- **工具限制（組員 A 指定）**：
  - 美術只用 GPT image（不經 Astra，Claude 寫 prompt 和驗收）
  - 子代理只用 Sonnet／Opus 5.5
- **里程碑**：M1a 設定與結算 → M1b 排行榜 → M2 搶蝸牛殼 → M6 頂樓 → M3 美術 → M4 對打 HUD → M6 湖畔。**劇情台詞改由隊友負責，不做**；但劇情的持殼姿勢（`StoryActor` 的 `POSE shell`）由我們改成抱著。分支 `plan/013-demo-polish`，完成後開 PR，由組員 A 自審。
- **查證過的事實**（不用重查）：
  - Settings／Leaderboard 都是 `PlaceholderScene`。`SaveManager` 不存在。
  - `dog_footprint.png`、`stunned_particle.png` 素材都在，但沒被用到。
  - 舊作狗叫是循環播放，音量 = 1 − 距離/最大距離（`reference/crown-cocos/assets/scripts/Dog.ts`）。
  - `supply_courtyard.wav` 平均 −26 dB；其他 BGM 約 −12～−14 dB；`fighting.ogg` −19.6 dB。
  - 劇情模式對打固定用宿舍頂樓（`FightingGame.cpp:29-31`）。
  - 一段跳約 180 px（`JUMP_SPEED = 850`），可以二段跳。
  - `ResourceManager::bitmap()` 缺檔會回傳洋紅替代圖，不是 null。
- **同一 session 也做了**：隊友 `plan/009-supply-game-d9r2` 已審查並合併（PR #13）。舊分支 `plan/009-dandori-d3r` 已刪除。隊友說的「合併劇情」在推上來的程式裡沒有看到，已請組員 A 問隊友有沒有沒推上來的 commit。
- **截圖指令**：`./build/game.exe --screenshot <scene> <frames> <out.png> [--mode story] [--p1 bob] [--set map=rooftop] [--input "5:ENTER:tap;..."] [--shot-at a,b]`
  - 小遊戲開場有按鍵說明（計畫 010），要先送 `ENTER` 才會開始計時。
  - 故事流程要從 `story --set scene=after2` 開始測；直接開 `dandori` 的話，`storyStep` 是 0。

---

## ★ 計畫 012 故事模式劇情：**已合併（PR #12 squash merge 進 main，2026-12-21，分支已刪）**
- 合併前依試玩回饋另修：故事模式對打站位固定 P1 左／P2 右（`527ee2a`，取消守護者換到右側）；劇情鬥志 BGM 換成 Walking Away（原曲太悲傷）。
- 等組員 A 實機試玩（PR 描述有試玩清單）後 Squash and merge。5 張清大背景已補齊（`ab8c783`），README §5.13 截圖已放。待組員 A 決定：轉告隊友第三關隊長改畫角色、README §9 分工敘述（B 寫「劇情系統」但實際由 A 做）。
- Windows 工作排程器已刪除；`/tr` 路徑含空白時要多包一層引號，否則回傳 0x80070002。

### （以下為進行中時的紀錄）
- **授權（組員 A 2026-12-21）**：不停下請組員 A 試玩或確認；AI 審查通過即核准；Claude 自己截圖驗證＋獨立子代理審查，一路做完（M1→M2→PR）。見記憶 `autonomous-story-loop`。**不改 `src/games/dandori/`**（隊友會改；第三關隊長改畫角色請隊友配合，計畫 §6-1）。高維園＝**校長**。
- 分支 `plan/012-story-mode`（主 repo 資料夾），未 push、PR 未開：`c853d25` 計畫 → `c14f9da` M1 程式 → `2f23a54` 程式審查第 1 輪修正（審查紀錄已貼計畫檔）→ `93e2c5d` 背景改白天＋像素化＋清大實景。
- 截圖：`bash <scratchpad>/shoot.sh <名稱> <幀數> --p1 roachy --p2 bob --set scene=ending --set outcome3=p1win --set skipto=1`（輸出 scratchpad/shots/）。
- **組員 A 美術回饋（都要遵守）**：背景要白天（時間線：序章白天→第一關後黃昏→第二關後夜→結局隔天早上→頂樓菜園當晚）；背景要像素化、不能太細緻（`reference/012-art/proc_bg.py`：背景 256 寬 32 色、CG 320 寬 48 色，最近鄰放大）；**校園要像清大**（參考照在 `reference/012-art/nthu_ref/`，Wikimedia Commons，作者已登記 CREDITS）；**宿舍＝雙人房，兩組「上面單人床、下面書桌＋衣櫃」**。
- 清大背景進度（prompt 都寫好在 `reference/012-art/gen_<name>/prompt.txt`，參考照已複製進各資料夾，用 `reference/012-art/run_nthu.sh <name...>` 生成）：
  - ✅ 已完成並 commit：`bg_bulletin`（清大木條公告欄＋大草坪＋工程一館）、`bg_room_luxury`（雙人架高床）、`bg_room_normal`（由 luxury 產生）。
  - ⏳ GPT 額度用完（02:44 恢復）待生：`bg_lake_sunset`（成功湖涼亭黃昏，after1）、`bg_tsmc_night`（台積館夜，after2）、`cg_shadow`（北校門白石柱＋校長逆光剪影）、`bg_room_shabby`（舊宿舍雙人架高床、雨天）、`bg_rooftop_garden`（頂樓菜園，遠景夜間旺宏館）。前版存成 `gen_*/<name>_v2.png`。劇本已改指向新檔，缺檔時 FALLBACKS 自動退回對打地圖。
  - 本 session 已用 CronCreate 排 02:47 自動續做（session-only）；換 session 就要重排。
- 立繪：Sonnet C 已輸出 `assets/images/story/portrait_*.png` 與對照圖 `docs/plans/images/012-portraits.png`（Claude 看過：對齊、只嘴/眼不同，可用；遊戲內截圖已正常顯示），**尚未 commit**（等 Sonnet C 回報後一起 commit）。
- **新 session 第一件事**：CronCreate 一次性任務 05:03（cron `3 5 21 12 *`），prompt「讀 reference/012-art/RESUME_012.md 並照做，繼續計畫 012」；若 02:47 前換 session 也補排 02:47 的生圖續做。
- **2026-12-21 02:00 進度（session 5）**：立繪已 commit（`6d25259`）；程式審查第 2 輪**通過**，意見已處理並 commit（`447aa3a`，含 README §5.13 故事模式段落，README 內留 `<!-- STORY_SHOTS -->` 等截圖）。因 Claude 用量上限，02:47 生圖排程已取消，改由 05:03 排程接手：剩下 5 張背景、README 截圖、Plan.md、push、PR。
- **下一步**：
  1. 生剩下 5 張 → 逐張驗收（像清大、無文字、地面留空）→ `proc_bg.py` → 截圖 → commit。
  2. commit 立繪。
  3. 程式審查第 2 輪（新的獨立子代理，範圍 `2f23a54` 之後＋M2 整合）→ 結果貼計畫檔。
  4. README 故事模式段落、Plan.md 012 狀態 → push → `gh pr create`（不 merge）。
  5. 回報組員 A：轉告隊友第三關隊長改畫角色（`DandoriCaptain::draw()`）；`GameSession.h` 共用介面只新增 `storyOutcomes`（告知組員 B）；README 分工敘述由組員 A 決定。

---


## 計畫 011 對打演出升級：已合併（2026-12-16，PR #11 squash 進 main，分支已刪）
最後更新：2026-12-16（session 3 尾聲）
- 分支 `plan/011-fighting-ultimate`（主 repo 資料夾），全部已 push。**PR 尚未開**。
- 計畫檔 `docs/plans/011-fighting-ultimate-guard-anim.md` 末尾有完整「U1 試玩回饋與調整」與「U2 進度」紀錄（每一輪回饋改了什麼）。
- U1 程式審查：獨立子代理第 1 輪通過（0 🔴），之後又依試玩回饋改了很多 → **開 PR 前要再做一次獨立程式審查**。

### 這個 session 依組員 A 試玩回饋做的事（都已 commit）
- 大招演出：起手時鏡頭以發動者「原地」為中心拉近 2.2 倍、四周壓黑（不要把角色拉到中間）；起手放慢 3 倍、滿版插畫放慢 1.5 倍並在標題後定格 1.2 秒（`ULT_WINDUP_SLOW / ULT_SCENE_SLOW / ULT_SCENE_HOLD / ULT_WINDUP_ZOOM`）。
- 大招音效：OpenGameArt CC0「OoOoOo」（AuraVoice），凍結時單獨播放、已壓縮放大（組員 A 決定不用神魔之塔原音）。
- 攻擊範圍：`SwingArc` 用角色專屬刀光圖（`assets/images/effects/fighting/fx_*`，Astra 設計、GPT 畫、Astra 驗收）；大招前搖畫 `_warn` 預告框；Bob 大招前搖畫答案卡瞄準線（長度＝射程 650）。
- 數值：輕攻擊可邊走（×0.6）、Student／Mystery 大招判定 220×70、飛行道具射程（筆 450、重筆箭 650、書 500）、Bob 筆傷害 3。
- 美術：17 格 guard/ult 重畫（對齊原作者像素格、Mystery 貼原頭）；Bob 一般攻擊改成用弓速射、格擋改為只持弓（`reference/011-art/bob2_old/` 有舊圖）。
- Mystery 大圖標題改為插畫上方橫幅、只出現一次「這題會考嗎？」。

### 下一步
1. GPT 額度恢復後：U2 美術 16 格（見計畫檔 U2 進度）。流程：Astra 先寫 prompt（附原作者 walk 圖＋該角色現有 heavy_0..2、hit_0）→ GPT 生 strip（第 1 格 walk_right_0 校準）→ 後處理（參考 `reference/011-art/regen/art_proc2.py`、`reference/011-art/bob2/` 的處理方式）→ Astra 驗收 → 原圖改名 0→1、1→3、2→5，新圖放 0、2、4 → 截圖確認。
2. 給組員 A U2 試玩清單（灰塵、壓扁拉伸、強受擊、6 格重攻擊、Bob 拖尾）。
3. 獨立子代理程式審查（整個分支）→ 開 PR（Squash and merge，由組員 A 合併）。
- 注意：等 codex 生圖時**不要**用「等 codex.exe 結束」判斷，VS Code 擴充套件常駐一個 codex.exe；直接檢查輸出檔或用 run_in_background。
- 遊戲開著時 `mingw32-make` 會連結失敗（game.exe 被鎖），請組員關掉遊戲。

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
