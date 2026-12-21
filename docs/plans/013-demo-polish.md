# 013 — Demo 前整體打磨：設定與排行榜、搶蝸牛殼手感美術、對打 HUD 與地圖、結算

| 欄位 | 內容 |
|---|---|
| 狀態 | **組員 A 核准**（2026-12-21；AI 審查 3 輪，第 3 輪意見已全部處理，組員 A 決定不跑第 4 輪），待實作 |
| 負責組員 | 組員 A |
| 撰寫 AI | Claude（Opus 5.5） |
| 建立日期 | 2026-12-21 |
| 核准日期 | 2026-12-21 |
| 對應 proposal 章節 | §6 系統功能（主選單 Settings／Leaderboard、音量設定、本地排行榜、故事模式劇情）；§5 各小遊戲的表現（不改玩法規則） |

**流程授權（組員 A 2026-12-21）**：
- **一路做完**：每個里程碑完成後不停下等試玩，只在對話簡短回報（附試玩清單，但不等待回覆）。Claude 自己截圖驗證，並找獨立子代理做程式審查；沒問題就做下一個，一路做到 PR。
- **Demo 日期是 12/24**，所以全部里程碑都做（§6-7 的 12/22 縮減方案不用）。
- 只有遇到重大設計改變才停下來問：偏離本計畫、要砍功能、或程式審查 3 輪未過。

**來源**：組員 A 2026-12-21 實機試玩後的 16 項回饋（附 9 張截圖），加上追加的「對打地圖平台與物件風格」。本計畫只寫計畫；**實作在新 session 進行**。

**工具限制（組員 A 指定）**（劇情台詞已改由組員 B 負責，Astra 這次用不到）：
- 美術一律用 **GPT image**（`codex.exe`，呼叫方式見記憶 `gpt-image-via-codex`）。**本計畫的美術不經過 GPT 6.3 Astra**：prompt 由 Claude 撰寫，驗收也由 Claude 做，仍以原作者的 `walk_*` 圖為比例基準。
- 子代理只用 **Sonnet 5.5 或 Opus 5.5**。

## 1. 目標
做完後，Demo 時：
1. 主選單的 **Settings** 可以用**拉桿**調整音樂和音效音量，設定會存檔；遊戲中的暫停選單也改用同樣的拉桿。
2. 主選單和大廳的 **Leaderboard** 是真的本地排行榜（proposal §6 有承諾；目前只是「製作中」的佔位畫面）。
3. 搶蝸牛殼：
   - 暈眩時角色本身有暈眩動畫，頭上不再出現小方塊圖示。HUD 旁邊的狀態小圖保留，但拿掉外框。
   - 狗走路會留下腳印粒子，而且越靠近狗，狗叫聲越大。
   - 神秘人瞬移的起點是地上的一個問號。
   - 拿到蝸牛殼時，角色**用手抱著**殼，不再頂在頭上。
4. 對打的血條和技能顯示更有設計感：技能改成搶蝸牛殼那種小方塊，加上冷卻（CD）轉圈動畫。
5. 結算畫面：
   - 標題寫角色名稱（例如「Bob Wins!」），不寫 P1／P2。
   - 故事模式下，游標預設停在 **Next Stage**。
   - 第二關（對打）的勝方會跳舞。
6. 不符合像素風的「框框」（HUD 面板、技能格、音量列、設定面板）改用 GPT image 重新生成的像素風框。
7. 第三關音樂和其他場景一樣大聲。
8. ~~劇情台詞重寫~~ → **改由組員 B 負責**（組員 A 2026-12-21 決定），本計畫不做（§3.9）。
9. 對打兩張地圖（宿舍頂樓、成功湖畔）重新設計平台配置（左右對稱、更有層次），平台和物件改成與背景同一種像素風，不再潦草（§3.10）。

## 2. 範圍
- **要做**：上面第 1–7、9 項，拆成 M1a–M4、M6（§4；M5 劇情台詞已移除，改由組員 B 負責），**依 Demo 重要性排序**。時間不夠時，從最後一個里程碑開始砍。
- **不做**：
  - 不改任何小遊戲的**玩法規則與數值**（勝負條件、傷害、時間、道具效果）。唯一例外是 §3.10 對打地圖的**平台配置**（組員 A 授權可以大改）。
  - **不改第三關的程式碼**（`src/games/supply_game/`，組員 B）。第三關只換 BGM 素材音量（§3.7），並請隊友知悉。
  - 不做線上排行榜、帳號、成就。
  - 不改 proposal：Settings 音量設定、本地排行榜、劇情對話都已在 proposal §6 承諾，這次是補齊和打磨。
  - **劇情台詞**（`assets/data/story/lines.txt`、`scenes.txt`）不改，由組員 B 負責。
  - 對打大招插圖（`MysteryCutIn`「這題會考嗎？」）**保留**。
- **改到組員 B 的部分（PR 與 commit 要標註，並告知隊友）**：
  - Settings／Leaderboard 原本分給組員 B（proposal §13），但一直是佔位畫面。組員 A 決定這次由 A 完成。
  - `assets/audio/bgm/supply_courtyard.wav` 只調整音量，不改程式。
  - `SupplyGame` 繼承 `MiniGame`，所以 §3.2 的 `PauseMenu` 拉桿和 §3.8 的九宮格框會讓**第三關按 ESC 的暫停選單、開場按鍵說明（`ControlsGuide`）也跟著變**。不改第三關的程式，但 PR 驗收要測第三關的暫停選單和按鍵說明（第 1 輪 🟡11、第 2 輪 🟡7）。

## 3. 設計

### 3.1 存檔：`SaveManager`（新增，★ 共用 `src/core/`）
| 檔案 | 類別 | 職責 |
|---|---|---|
| `src/core/SaveManager.h/.cpp` | `SaveManager` | 讀寫 `save/settings.txt`（`bgm=0.6`、`sfx=0.8`）和 `save/leaderboard.txt`（一行一筆紀錄） |
| `src/core/Game.h/.cpp` | `Game` | 持有 `SaveManager`，啟動時讀設定並套用到 `AudioManager`；提供 `game.save()` |

- 格式用純文字 `key=value` 和 `|` 分隔欄位，用 `<fstream>` 讀寫，**不用第三方 JSON**（AGENTS 硬性規則）。
- `save/` 資料夾不存在時用 `std::filesystem::create_directories` 建立（C++17）。存檔讀不到或格式壞掉 → 用預設值，不當機。
- **存檔時機**（第 1 輪 🟡7）：一律在「離開」時存，不在每次按鍵時存：
  - `SettingsScene` 按 Back 或離開場景時。
  - `MiniGame` 關閉暫停選單時：**任何讓暫停選單關閉的路徑都要存**，包括 Resume、Restart、Exit、再按一次 ESC、從 Controls 回到開場說明。集中寫在一個 `MiniGame::closePause()` 函式裡，所有路徑都呼叫它（第 3 輪 🟢11）。
  - 這兩處呼叫 `game.save().saveSettings(audio.bgmVolume(), audio.sfxVolume())`；`PauseMenu` 本身不碰存檔（它只拿得到 `AudioManager&`）。
- **截圖模式（`--screenshot`）不寫入存檔**，避免測試污染真實排行榜。

### 3.2 音量拉桿：`VolumeSlider`（新增，★ 共用 `src/ui/`）
| 檔案 | 類別 | 職責 |
|---|---|---|
| `src/ui/VolumeSlider.h/.cpp` | `VolumeSlider` | 一列「標籤 + 軌道 + 把手 + 百分比」，可畫成選取中／未選取兩種狀態（操作規格見下方） |
| `src/ui/PauseMenu.cpp` | `PauseMenu` | 音量那兩列改成 `VolumeSlider`（取代目前的「◀ 60% ▶」） |
| `src/scenes/SettingsScene.h/.cpp`（新增） | `SettingsScene : Scene` | 主選單 Settings：音樂、音效兩條拉桿 + Back；調整時即時套用，音效拉桿每動一格播一次試聽音效 |
| `src/scenes/SceneFactory.cpp` | — | `createSettings()` 改回傳 `SettingsScene`（取代 `PlaceholderScene`） |

- **操作規格**（第 1 輪 🟡8）：
  - 鍵盤：左右鍵每次 ±5%。按住時，按下 0.35 秒後每 0.06 秒再動一格（用 `InputManager::isDown(玩家, Left/Right)` 加一個重複計時器）。P1、P2 的方向鍵都可以操作。
    - 計時需要 `dt`：`PauseMenu::update()` 加一個 `double dt` 參數（★ 共用介面；呼叫端只有 `MiniGame`）（第 3 輪 🟡2）。
  - 滑鼠：點軌道或拖曳把手 → 直接設到該位置，不能比現在的「點左半邊減、右半邊加」退步。
    - 拖曳需要「左鍵按住中」的狀態，`InputManager` 目前只有 `mouseClicked()`、`mouseMoved()`。新增 `bool mouseHeld() const`，在 `MOUSE_BUTTON_DOWN`／`UP` 事件時更新（★ 共用介面，第 3 輪 🟡2）。
- 美術：軌道、填滿條、把手用 GPT image 生成的像素圖（§3.8）。
- 設計理由（Demo 解說用）：暫停選單和設定畫面共用同一個 `VolumeSlider` 類別（**組合**），兩個地方不會長得不一樣，也不用把同樣的程式寫兩次。

### 3.3 本地排行榜：`LeaderboardScene`（新增）
| 檔案 | 類別 | 職責 |
|---|---|---|
| `src/scenes/LeaderboardScene.h/.cpp` | `LeaderboardScene : Scene` | 三個分頁，用左右鍵切換：搶蝸牛殼／對打／物資爭奪戰；每頁列出前 5 名 |
| `src/scenes/ResultScene.cpp` | `ResultScene` | 進入結算時，有勝方就呼叫 `save().addRecord(...)`；如果進了前 5 名，顯示「New Record!」 |
| `src/scenes/SceneFactory.cpp` | — | `createLeaderboard(game, backToLobby)` 改回傳 `LeaderboardScene`（Back 的去向照舊） |

| 分頁 | 排序依據 | 欄位 |
|---|---|---|
| 搶蝸牛殼 Snail Scramble | 獲勝用時，**越短越好**（`GameResult::elapsedSeconds`，`CrownGame` 已經有設） | 名次、勝方角色名、用時、日期 |
| 對打 Shell Showdown | 獲勝用時，越短越好（`FightingGame` 已經有設） | 同上 |
| 物資爭奪戰 Dorm Supply Showdown | 分數，越高越好（`GameResult::score`，`SupplyGame` 已經有設） | 名次、勝方角色名、分數、日期 |

- 平手不記錄。故事模式和自由模式都記錄。
- `docs/design/fighting.md` §7 原本寫對打排行榜是「各角色累積勝場數」。這次改成「獲勝用時」，讓三個分頁都是單場紀錄、格式一致。實作時同步更新 `fighting.md` §7，並在 Plan.md 決策紀錄寫一句（第 1 輪 🟡10）。
- 只讀現有的 `GameResult` 欄位，**不改第三關程式**。

### 3.4 結算畫面（`src/scenes/ResultScene.cpp`）
1. 標題和勝方標籤改成**角色英文名**：用 `p1Char`／`p2Char` 對應 Student／Roachy／Bob／Mystery。只取英文名，不要直接用 `CharacterInfo::displayName()`（那是中英混合，標題字型 `FONT_NUMBER` 不一定有中文字形）。排行榜若要顯示中文名，改用 `FONT_CHINESE`（第 3 輪 🟢8）。例如「Snail Scramble - Bob Wins!」、「Bob Wins」。平手維持「Draw!」。
   - 自由模式兩人可以選同一個角色（`takenByOther()` 只在故事模式擋）。這時改寫成「Bob (P1) Wins!」，敗方標「Bob (P2)」（第 1 輪 🟡9）。
2. 故事模式下，按鈕游標預設停在 **Next Stage**（自由模式維持 Restart）。
3. **對打（`GameId::Fighting`）的勝方跳舞**：勝方角色用 4 格跳舞動畫循環播放（`assets/images/characters/<角色>/dance_0..3.png`，GPT image 生成，§3.8），敗方維持現在的灰暗圖。素材缺檔時，退回程式動畫：用現有的 idle 圖做左右翻轉、上下彈跳、擠壓伸展。
   - 時機：勝方走到定位（`WALK_TO_X`）之後才開始循環跳舞（第 1 輪 🟢17）。
   - 尺寸：結算畫面走路用 `walk_right_*`。若 `dance_*` 和 `walk_right_*` 的畫布高度不同，切換時角色會忽大忽小，所以跳舞的縮放倍率用 `walk_right_0` 的高度算。實作時截圖比對（第 3 輪 🟢14）。
   - 設計理由：只有對打有完整的側面全身動作圖，最適合跳舞。另外兩關維持原樣，避免範圍膨脹。
4. **搶蝸牛殼結算的殼也改成抱著**（第 1 輪 🔴2）：`ResultScene::drawWinner()` 目前在勝方走出畫面那段把 `SHELL_IMAGE` 畫在頭上（`headY - SHELL_GAP - height`）。改成用 §3.5-5 的 `carry_left_*` 圖：`ResultScene::setupCharacters()` 對搶蝸牛殼用 `"left"` 方向，勝方往左走出畫面；用 right 會看起來像倒退走（第 3 輪 🟡4）。該角色的抱殼圖不齊時，走 §3.5-5 的退回方案（殼畫在胸前）。

### 3.5 搶蝸牛殼（`src/games/crown/`）
1. **暈眩動畫**（`TopDownCharacter::draw()`）：
   - 刪掉頭上的 `ICON_DIZZY` 小方塊。
   - 暈眩期間角色有三種動態：
     - 左右搖晃：以腳底為軸旋轉 ±8°，用 `al_draw_tinted_scaled_rotated_bitmap`。
     - 輕微上下晃動。
     - 頭頂一圈星星繞行：用現有素材 `assets/images/effects/stunned_particle.png`，3 顆星沿橢圓繞行，後半圈畫在頭後面並變淡。
   - `CrownHud::drawStatusIcon()` 拿掉 `UiDraw::panel` 外框，只畫圖示和秒數（秒數保留黑色描邊，在任何背景上都看得清楚）。
2. **狗腳印**（`Dog`）：
   - 狗移動時，每走約 28 px 在身後留下一個 `assets/images/effects/dog_footprint.png`（素材已存在，但一直沒用到）。
   - 左右腳交錯偏移，方向跟著移動方向旋轉；1.5 秒內淡出。最多同時 24 個，超過就丟掉最舊的。
   - 腳印畫在地面層（角色下面）：在 `CrownGame::drawWorld()` 的 `drawGround()` 之後，另外呼叫一次 `dog.drawFootprints()`（第 1 輪 🟢14）。
   - 狗消失（`present = false`）之後，已經留下的腳印照樣淡出完。
   - 用一個小類別 `DogFootprint`（`src/games/crown/DogFootprint.h/.cpp`）管理位置、角度、剩餘時間。
3. **狗叫依距離**（`Dog` + `CrownGame`）：
   - 舊作是「循環播放、音量 = 1 − 距離/最大距離」。這次不改 `AudioManager`，改成每 1.6～2.4 秒（隨機）叫一聲。
   - 音量 = `max(0, 1 − d/MAX_DIST)²`，`d` 是狗到最近玩家的距離，`MAX_DIST = 700`。音量 < 0.05 就不叫。
   - 碰到狗時照舊叫一聲（最大音量）。
   - 平方的理由：遠處幾乎聽不到，靠近才明顯變大，玩家能「聽聲辨位」。
4. **神秘人瞬移起點的地上問號**（`MysteryDashSkill::draw()`）：
   - 目前的紫色橢圓改成一張「平貼在地上的問號」圖（`assets/images/effects/mystery_mark.png`，GPT image 生成，§3.8），用俯視的透視畫，看起來像畫在地上。
   - 問號會輕微脈動（縮放 0.95–1.05）並發紫光。
   - **只換外觀，可見性和繪製順序都不變**（第 1 輪 🔴1）：
     - 現在兩位玩家都看得到這個標記，維持原樣。
     - 繪製順序照舊畫在所有世界物件之上（`drawWorld()` 註解寫的 M4 試玩回饋：不能被圍欄、樹蓋住）。
5. **抱著蝸牛殼**：
   - 新增抱殼走路圖：`assets/images/characters/<角色>/carry_<down|up|left|right>_0..3.png`，4 角色 × 4 方向 × 4 格 = 64 張，GPT image 生成（§3.8）。**殼直接畫在圖裡**，雙手抱在胸前。
   - `TopDownCharacter` 用一個 `carrying` 旗標決定拿 `carry` 或 `walk` 動畫。
   - `SnailShell` 在持殼時不再畫在頭上（`CrownPlayer::headDecorationHeight()` 持殼時回傳 0）。
   - 向上走（背對鏡頭）時看不到殼，所以額外在角色身體兩側露出一點殼邊（畫在圖裡）。
   - Bob 隱形時照舊半透明或隱藏，殼跟著角色一起處理。
   - **持殼時放大招**（第 1 輪 🔴2）：`ultPoseTimer > 0` 時 `currentFrame()` 會改用 `ult_*` 圖，圖裡沒有殼。這段時間照退回方案，在胸前補畫殼，殼不會消失。
   - **缺檔退回**（第 1 輪 🔴3）：
     - `ResourceManager::bitmap()` 找不到檔案時**不會回傳 null**，而是回傳 64×64 的洋紅色替代圖，所以不能用它來判斷有沒有檔案。
     - 改成在角色載入時，用 Allegro 的 `al_filename_exists()` 檢查該角色 16 張 `carry_*` 是否**全部存在**。全部都在才用新圖（`hasCarryFrames = true`），否則整個角色都走退回方案，避免生到一半時有些方向出現洋紅方塊。
     - 退回方案：殼畫在胸前（角色圖上面、腰部高度），不畫回頭上。
     - `dance_*`（§3.4-3）、對打 HUD 素材（§3.6-5）、地圖素材（§3.10）的缺檔判斷全部照這個做法，不改 `ResourceManager` 的介面。
6. **劇情裡的持殼姿勢**（`StoryActor` 的 `POSE shell`）：改用 `carry_right_0`，站在右邊時照現有的 `flip` 規則水平翻轉，不再把殼疊在頭上（對應截圖 6；第 1 輪 🟢17）。圖不齊時，同樣在胸前畫殼。
7. **拿掉頭上的 P1／P2 標記**（組員 A 2026-12-21 決定）：刪除 `TopDownCharacter::draw()` 最後畫三角形和「P1／P2」文字的那段。頭上只剩暈眩星星。Bob 隱形時對手看不到他的規則不受影響（原本標記就跟著 alpha）。

### 3.6 對打 HUD（`src/games/fighting/FightingHud.cpp`）
1. **血條**：
   - 改成 GPT image 生成的像素框（`assets/images/ui/fighting/hp_frame.png`，左右鏡像共用）。
   - 內部分三層：底色、延遲紅條（沿用現有常數 `HP_GHOST_DELAY = 0.4`、`HP_GHOST_SPEED = 60`）、本體條。本體條用 `hp_fill.png` 依血量比例裁切寬度，顏色用 tint 從原色（血量 > 50%）漸變到紅色（血量 ≤ 25%）（第 2 輪 🟢14）。
   - 框左端放角色頭像圓框（沿用 `portraits/` 頭像）。
2. **能量條**：放在血條下方的細條，滿格時閃光。
3. **技能**：
   - 改成搶蝸牛殼那種小方塊，**直接重用 `src/ui/CooldownIcon`**（已有 CD 扇形遮罩和秒數）：重攻擊／大招和技能各一格，按鍵字母放右下角。字母**不寫死**，和搶蝸牛殼一樣用 `InputManager::keyLabel(player, Action::Action2/Action3)` 取得（現在的 HUD 把「H」寫死在兩邊，P2 是錯的，第 2 輪 🟢13）。
   - 藍色「H」圓圈其實是**技能冷卻**（`FightingHud.cpp:112–124`），由這裡的技能 `CooldownIcon` 取代（第 2 輪 🟡3）。
   - **圖示來源**（第 1 輪 🟡4）：目前沒有對打用的技能圖示 → 在 §3.8 一起生成 4 角色 × 2 = 8 張 `assets/images/ui/icons/fight_<角色>_heavy.png`、`fight_<角色>_skill.png`。缺檔時用 `effects/fighting/` 裡該角色的刀光圖縮圖。
   - **資料**：`PlatformCharacter` 目前只有 `heavyCooldownRatio()`／`skillCooldownRatio()`。新增 `heavyCooldownRemaining()`／`skillCooldownRemaining()`（回傳秒數），這是對打模組內部的類別，不是共用介面。
   - 能量不足時圖示變暗；冷卻轉好的那一刻，小方塊彈一下並閃白。
   - **`CooldownIcon` 介面變更（★ 共用，第 1 輪 🟡6）**：`CooldownIcon` 沒有狀態、`draw()` 是 const，所以不知道冷卻「剛轉好」。做法是：
     - 底框圖片：`CooldownIcon` 沒有 `ResourceManager`，現在的底框是程式畫的圓角矩形（`CooldownIcon.cpp:28`）。新增 static `CooldownIcon::setSlotFrame(ALLEGRO_BITMAP*)`，由 `Game` 在 `ResourceManager` 準備好之後設定 `frame_slot.png`。未設定時退回程式畫法。**`CrownHud` 的技能格會跟著變**，要截圖確認（第 3 輪 🟡3）。
     - `draw()` 新增兩個參數，都有預設值，`CrownHud` 不用改呼叫：`bool dimmed = false`（變暗）、`double flashProgress = 0`（0 = 不閃，0–1 = 閃白和彈跳的進度）。
     - 「剛轉好」由呼叫端 `FightingHud` 判斷，寫在 `FightingHud::update()` 裡（`draw()` 是 const，只負責讀取，第 3 輪 🟢10）。`cooldownRatio` 的慣例是 0 = 可用、1 = 剛開始冷卻（`CooldownIcon.h:17`）。所以記住每格上一幀的 ratio，**上一幀 > 0、這一幀 ≤ 0** 時開始 0.3 秒閃光計時，把進度傳進去。重攻擊格還要加條件：能量也足夠（`energy() >= HEAVY_COST`）才閃（第 2 輪 🟡4）。
4. **回合點**（目前的圓點）：改成小蝸牛殼圖示（拿到 1 勝就點亮）。
5. **整套 HUD 素材都改用像素風圖片**（組員 A 2026-12-21 追加：「血條那些也都可以更符合風格」）：
   - 目前的平塗黃色長條、黑色細條、藍色「H」圓圈、空心圓點、程式畫的字，全部換成 GPT image 生成的素材。
   - 配色和描邊沿用現有紅色按鈕（`button_red.png`）和結算畫面的木框，讓 HUD 和其他 UI 看起來是同一套。

   | 素材（`assets/images/ui/fighting/`） | 用途 |
   |---|---|
   | `hp_frame.png` | 血條外框（含左端頭像框；右邊玩家水平鏡像使用） |
   | `hp_fill.png`、`hp_lag.png` | 血量填滿條（像素漸層與高光）、延遲紅條；依血量比例裁切寬度繪製 |
   | `energy_frame.png`、`energy_fill.png` | 能量條外框與填滿；滿格時改畫閃光版 `energy_full.png` |
   | `timer_frame.png` | 中央計時器底框（目前數字直接畫在背景上） |
   | `nameplate.png` | 角色名牌底板（取代目前直接畫在背景上的「P1 Student 學生」字） |
   | （不另外生成）| 回合點：直接用 `assets/images/objects/snail_shell.png` 縮小，點亮＝原色、未點亮＝灰暗半透明（第 1 輪 🟢12） |
   | （刪除）| ~~`guard_badge.png`~~：藍色「H」圓圈是技能冷卻，不是格擋，由 §3.6-3 的 `CooldownIcon` 取代。格擋本身沒有冷卻，所以不需要這張圖（第 2 輪 🟡3） |

   - 驗收重點：
     - 縮成實際大小後仍清楚。
     - 在夕陽和夜景兩張背景上都看得清楚。
     - 外框四角的像素不變形：外框用九宮格繪製，或依實際尺寸生成。
   - 缺檔時退回目前的程式畫法。
- 設計理由：兩款遊戲的技能都用同一個 `CooldownIcon` 類別呈現，玩家換遊戲不用重新學 UI；Demo 時也可以指出這是共用元件的重用。

### 3.7 第三關 BGM 音量（只改素材）
- `supply_courtyard.wav` 平均 −26.0 dB、峰值 −14.6 dB；其他 BGM 平均約 −12～−14 dB。
- 用 ffmpeg 放大約 +12 dB（`-af volume=12dB`，確認峰值不超過 −0.5 dB，否則改用 `loudnorm` 對齊到平均約 −13 dB），檔名不變，**不改程式**。
- 對打 BGM `fighting.ogg` 也偏小（−19.6 dB），一併放大到約 −14 dB。
- `CREDITS.md` 不用改（同一個來源）。commit 訊息註明「只調音量」，並告知組員 B。

### 3.8 美術清單（GPT image；Claude 撰寫 prompt、Claude 驗收）
| 素材 | 數量 | 參考圖 | 驗收重點 |
|---|---|---|---|
| UI 九宮格框：`assets/images/ui/frame_panel.png`（大面板）、`frame_slot.png`（技能格） | 2 | `button_red.png`、`panel_settings.png`、`text_box.png` | 像素風、與現有紅色按鈕同一套配色和描邊；九宮格四角不變形 |
| 音量拉桿：`slider_track.png`、`slider_fill.png`、`slider_knob.png` | 3 | 同上 | 同上 |
| 神秘人地上問號 `effects/mystery_mark.png` | 1 | `mystery/walk_down_0.png`（問號頭的黃色） | 俯視、平貼地面的透視；紫色光暈；透明背景 |
| 抱殼走路 `carry_*` | 64 | 各角色 `walk_<dir>_0..3`（原作者）+ `assets/images/objects/` 的蝸牛殼圖 | 臉、頭身比、四肢長度、調色盤、描邊與原作者一致；殼的大小約頭的 0.8 倍；手臂長度正常 |
| 跳舞 `dance_0..3` | 16 | 各角色 `fight_idle_0`、原作者 `walk_*` | 同上；4 格可以循環；腳底對齊同一條基準線 |
| 對打技能圖示 `ui/icons/fight_<角色>_heavy.png`、`fight_<角色>_skill.png` | 8 | 搶蝸牛殼的 `skill_*.png`（風格）、各角色 `fight_heavy_*`／`fight_skill_*`（招式內容） | 與搶蝸牛殼技能圖示同風格；縮到 52 px 仍看得出招式 |
| 對打 HUD 整套（§3.6-5 表格） | 8 | `button_red.png`、結算畫面木框 | 見 §3.6-5 |
| 對打地圖平台與裝飾（§3.10 表格） | 約 17 | `rooftop_bg.png`、`lakeside_bg.png` | 見 §3.10 |

- **畫布尺寸**（第 1 輪 🟢13）：`TopDownCharacter` 的縮放倍率是用 `walk_down_0` 的高度算的。所以 `carry_*` 的畫布寬高要和同角色的 `walk_*` **完全一樣**，否則抱殼時角色會忽大忽小。`dance_*` 要和同角色的 `fight_idle_0` 一樣大。後處理時強制裁切或補邊到相同尺寸，並對齊腳底。
- 生成方式：每個角色和方向一條 4 格 strip，第 1 格放原作者 `walk_<dir>_0` 校準比例。後處理沿用 `reference/011-art/regen/art_proc2.py` 的縮圖、鎖調色盤、去背流程。
- 驗收不過就重生，同一張最多 3 次。3 次仍不行 → 用 §3.4／§3.5 寫的程式退回方案，並在回報中列出。
- 新素材全部登記到 `assets/CREDITS.md`（AI 生成，以原作者吳是悅的角色為參考）。

### 3.9 劇情台詞重寫 → 不做（改由組員 B 負責）
- 組員 A 2026-12-21 決定：劇情台詞（`lines.txt`、`scenes.txt`）交給隊友改，本計畫不碰這兩個檔案。
- 本計畫仍然會改 `src/scenes/StoryActor.cpp` 的持殼姿勢（§3.5-6，組員 A 指定「抱殼的你也直接改」），只改繪製程式，不碰劇本。
- 為了避免和隊友衝突：PR 描述寫明「動到 `StoryActor.cpp`（只改 `POSE shell` 的畫法）」，並請組員 A 轉告隊友；合併前先 `git merge main`，確認沒有衝突。

### 3.10 對打地圖平台與物件美術（組員 A 2026-12-21 追加）
**問題**（Claude 截圖確認，`--screenshot fighting 200 --set map=rooftop|lakeside`）：背景圖（`lakeside_bg.png`、`rooftop_bg.png`）很精緻，但上面的平台是程式用小貼圖重複拼出來的，風格落差大、看起來潦草：
- **宿舍頂樓（劇情模式固定用這張，`FightingGame.cpp:29-31`，優先處理）**：
  - 左右兩棟是灰色方磚塊，邊緣有紅白警示條。
  - 中間吊籃是純黃色長方形加細線。
  - 兩片木條平台很單調。
- **成功湖畔**：
  - 地面是格子狀泥土，兩側有棋盤格邊緣、紅白警示條。
  - 三片木條平台很單調。

**組員 A 授權（2026-12-21）**：「地圖的調整可以更大，假如你認為目前地圖無聊、不夠豐富的話」。

Claude 的判斷：兩張地圖都偏單調。
- 湖畔：一塊平地加三片一樣的木條，沒有高低變化。
- 頂樓：左低右高、不對稱。劇情模式固定 P1 左、P2 右，等於 P2 一開場就站在高處，不公平。

所以這次**連平台配置一起重新設計**，不只換美術。

**配置設計原則**（避免改完不好玩）：
1. **左右鏡像對稱**：兩位玩家的出生點和可用地形完全一樣（劇情模式 P1 固定在左，對稱才公平）。
2. **每個平台都跳得上去**：用現有跳躍數值（`JUMP_SPEED = 850`，一段跳約 180 px，可二段跳）。
   - 相鄰平台的高低差 ≤ 130 px，水平空隙 ≤ 230 px：一段跳就到得了，和現有設計註解的規則相同。
   - 只有最高的平台允許要用二段跳。
3. 最高的平台在螢幕上的 y ≥ 300，不能被上方 HUD（M4 像素風 HUD 約到螢幕 y 140）蓋住，頭上也要留出跳躍空間。
4. 場外出局邊界 `standardSafeArea()` 不變。主地面兩側要留「掉下去會出局」的邊，保留對打的擊飛出局樂趣。
5. 浮空小平台一律 `passThrough`（可以下穿）。只有主地面和兩棟大樓是實心。

**鏡頭縮小，讓場地變大**（組員 A 2026-12-21 追加：「對打地圖也可以稍稍把人物縮小，讓地圖更豐富」）：
- 做法：對打的「世界」整個用 `WORLD_VIEW_SCALE = 0.85` 縮小來畫，不是只把角色圖改小。
  - 繪製分兩段（第 2 輪 🔴1）：
    - `FightingMap::draw()` 拆成 `drawBackground(res)`（**螢幕座標**，填滿 1280×720）和 `drawPlatforms(res)`（**世界座標**，含裝飾物件）。
    - `FightingGame::drawGame()` 的順序：
      1. 在震動 transform 下畫背景（背景跟著震動，和現在一樣）。
      2. 疊上世界縮放 transform，畫平台、裝飾、角色、飛行道具、特效、大招前搖預告、debug 框。
      3. 還原成螢幕 transform，畫 HUD。
    - 自由模式的選地圖預覽（`drawMapSelect()`，`FightingGame.cpp:72–81`）也照這兩段畫：背景照舊縮 0.4 倍，平台用 `0.4 × WORLD_VIEW_SCALE`，才不會超出 512 寬的卡片。
  - 角色在畫面上的高度從約 95 px 變成約 80 px。
  - 世界大小用**整數常數** `WORLD_W = 1506`、`WORLD_H = 847`。縮放倍率由它算出：`WORLD_VIEW_SCALE = 1280.0 / WORLD_W`（約 0.85；要寫成浮點數，否則兩個 int 相除會得到 0，第 3 輪 🟢7），這樣世界剛好塞滿畫面，鏡像算式也精確（第 2 輪 🟡6）。
- **所有遊戲數值都不用改**：受擊框（`BODY_W/H`）、攻擊判定、跳躍高度、飛行道具射程都是世界單位，縮放只影響「畫出來多大」。手感不變，Demo 時也好解釋。
- 背景圖（`lakeside_bg`／`rooftop_bg`）和 HUD 照舊用**螢幕座標**畫，不受縮放影響，背景仍然填滿畫面。
- 要改的地方：對打模組裡用 `Game::SCREEN_W/H` 代表「世界大小」的地方改用 `FightingConfig::WORLD_W/H`。
  - 例如 `standardSafeArea()`、地圖配置、飛行道具出界判斷、`PlatformCharacter` 的邊界。
  - grep 結果：`FightingMap.cpp` 7 處、`FightingGame.cpp` 5 處、`Projectile.cpp` 1 處、`PlatformCharacter.cpp` 1 處。
  - 大招插圖（`*CutIn.cpp`）是螢幕座標，**不改**。
  - **`FightingHud.cpp` 有兩處要改**（第 3 輪 🔴1）：`drawHeadLabel()`（頭上 P1／P2 標籤）和 `drawOffscreenArrow()`（出畫面時的邊緣箭頭）用的是角色的 `bodyRect()`，也就是**世界座標**，但 HUD 是在還原成螢幕 transform 之後才畫（`FightingGame.cpp:648-650`）。
    - **頭上 P1／P2 標籤直接拿掉**（組員 A 2026-12-21：「對打角色頭上不用有 P1P2」）：刪除 `drawHeadLabel()` 和它的呼叫。兩位玩家改用 HUD 名牌、角色外觀和左右站位分辨。
    - `drawOffscreenArrow()` 保留：先把世界座標乘上 `WORLD_VIEW_SCALE` 換成螢幕座標再畫（不加震動位移，箭頭保持穩定）。
    - 出畫面判斷改用 `WORLD_W/H`。
    - 箭頭維持螢幕大小，不要搬進世界 transform 裡畫，否則會跟著縮小。
    - 用 grep 找不到這兩處（它們沒用到 `SCREEN_W`），實作時要特別注意。
  - 實作時逐一判斷每處是「世界」還是「螢幕」，寫在 commit 說明裡。
- **大招前搖層**（`drawWindupLayer()`，`FightingGame.cpp:322–353`，畫在 HUD 之後，第 2 輪 🟡2）：這層裡的角色、聚光燈、前搖特效都用世界座標，所以**整層**都要套世界縮放。
  - transform 組法：先套世界縮放 → 再以 `focus × WORLD_VIEW_SCALE`（螢幕座標）為中心放大 `zoom` → 最後 compose `old`。
  - `drawWindupBackdrop()` 和 `fillScreen` 維持螢幕座標。
- **只支援這個倍率**（第 2 輪 🟡6）：配置表是絕對世界座標，對稱中心是 753。改倍率的話，世界寬度和中心都會變，配置要整個重排。若組員 A 試玩後覺得角色太小，要回到這份計畫重新排配置，不能只改一個常數。

以下座標都是**世界座標**（1506×847）。中央部分和原本的設計相同，只平移到新世界的中間；多出來的外圍空間放新平台。

**宿舍頂樓 v2**（劇情模式用，優先做）：
| 平台 | Rect（x, y, w, h） | 類型 | 外觀 |
|---|---|---|---|
| 左棟頂樓 | 173, 687, 400, 到底 | 實心 | 女兒牆、防水地面、樓身外牆與窗 |
| 右棟頂樓 | 933, 687, 400, 到底 | 實心 | 同上（鏡像） |
| 擦窗吊籃 | 573, 627, 160, 16；在 x 573–773 間來回，`startX = 673`（吊籃中心剛好在對稱中心 753），每回合從中間開始（第 2 輪 🟢10） | 可下穿、移動 | 金屬吊籃與吊索（沿用 `GONDOLA_SPEED`） |
| 左水塔頂 | 283, 557, 160, 16 | 可下穿 | 水塔（站在塔頂） |
| 右水塔頂 | 1063, 557, 160, 16 | 可下穿 | 同上（鏡像） |
| 中央晾衣架 | 653, 457, 200, 16 | 可下穿 | 晾衣架和被單；要用二段跳，或從水塔頂跳上去（水平空隙 210、高低差 100） |
| 左外側冷氣機架 | 50, 617, 110, 16 | 可下穿 | 掛在大樓外牆的冷氣室外機鐵架；被打飛到外側時可以踩它救回（與頂樓水平空隙 13、高低差 70） |
| 右外側冷氣機架 | 1346, 617, 110, 16 | 可下穿 | 同上（鏡像） |
| 左高處天線台 | 120, 437, 130, 16 | 可下穿 | 天線的維修平台（從左水塔頂：水平空隙 33、高低差 120） |
| 右高處天線台 | 1256, 437, 130, 16 | 可下穿 | 同上（鏡像） |
- 出生點：P1 (373, 687)、P2 (1133, 687)。
- 兩棟大樓中間空隙 360 px，掉下去就出局。過去有三種走法：最快是搭吊籃；也可以從水塔繞上層晾衣架；或者冒險二段跳（第 2 輪 🟢9，Demo 時這樣介紹）。

**成功湖畔 v2**：
| 平台 | Rect（x, y, w, h） | 類型 | 外觀 |
|---|---|---|---|
| 湖心島主地面 | 303, 727, 900, 到底 | 實心 | 草皮頂面和石砌岸邊 |
| 左木棧板 | 373, 607, 180, 16 | 可下穿 | 木棧板和木樁 |
| 右木棧板 | 953, 607, 180, 16 | 可下穿 | 同上（鏡像） |
| 涼亭屋頂 | 613, 527, 280, 16 | 可下穿 | 成功湖涼亭的屋頂（涼亭柱子是裝飾，畫在主地面上、角色後面） |
| 左柳樹枝 | 200, 487, 160, 16 | 可下穿 | 湖邊垂柳的粗枝（從左木棧板：水平空隙 13、高低差 120） |
| 右柳樹枝 | 1146, 487, 160, 16 | 可下穿 | 同上（鏡像） |
| 左小船 | 150, 717, 130, 16；在 y 697–737 間上下浮動，`speedY = 25` px/s，左右兩艘同相位（第 2 輪 🟢10） | 可下穿、移動 | 小木船；被打飛到場邊時可以踩它救回 |
| 右小船 | 1226, 717, 130, 16；同上 | 可下穿、移動 | 同上（鏡像） |
- 出生點：P1 (513, 727)、P2 (993, 727)。
- **小船上下浮動需要新功能**：
  - `Platform` 目前只能左右移動（`speedX`、`deltaX`）。要新增 `speedY`、`minY`、`maxY`、`startY`、`deltaY`，並讓 `PlatformCharacter` 站在平台上時也跟著 `deltaY` 移動。
  - `FightingMap::reset()`、`update()` 目前只看 `speedX != 0`，要一併處理 `speedY`。
  - `rideMovingPlatform()` 要在 `moveAndCollide()` **之前**套用 `deltaY`（現在的呼叫順序 `PlatformCharacter.cpp:61` 剛好符合，程式註解要寫明）。否則平台往上移時，角色沒先跟上，`prevFeetY <= box.y` 不成立，角色會穿過平台掉下去。
  - 這兩個都是對打模組內部的類別，不是共用介面。
  - 若實作有問題（例如角色抖動、穿透），退回成**固定不動**的小船（y 717），配置的其他部分不受影響。
- 出局邊界：`standardSafeArea()` 改成以世界大小計算（左右各超出世界 100、下方超出 100），比例和原本一樣。
- 湖畔最高平台是柳枝 y = 487（世界）≈ 414（螢幕）；頂樓最高是天線台 y = 437 ≈ 371。兩者都在 HUD（螢幕 y 110 以下）之下，頭上也有跳躍空間（第 2 輪 🟢11）。

**畫法**：
- `drawPlatforms()` 從「重複貼小圖」改成每個平台貼一張**整張繪製**的圖（依平台寬度生成，最近鄰縮放到剛好的大小）。平台頂面要對齊碰撞線，角色腳底才不會浮空或陷進去。
- **資料結構**（第 2 輪 🟡5）：
  - `Platform` 新增 `const char* image = nullptr`（平台圖，`nullptr` 時用舊貼圖畫法）和 `double imageTopOffset = 0`（平台頂面在圖中的 y 位置）。很多圖的本體會延伸到碰撞線下方，例如水塔塔身、涼亭柱子、木樁、冷氣架支架，所以需要這個偏移，頂面才對得準。
  - `FightingMap` 新增 `struct Decoration { const char* image; Rect drawRect; }` 和 `std::vector<Decoration> decorations`，在平台之前畫。
- 拿掉紅白警示條。「場外邊緣」改用平台本身的造型表現（頂樓的女兒牆邊緣、湖畔的石砌岸邊）。
- 加上**不參與碰撞的裝飾物件**，讓場景有清大宿舍和成功湖的感覺：
  - 頂樓：冷氣室外機、欄杆、天線，放在兩棟頂樓的後方或邊上。
  - 湖畔：岸邊石塊、蘆葦、路燈、涼亭柱子。
  - 裝飾物件畫在角色後面，不擋住角色和判定。
- 選地圖預覽要跟著拆成兩段畫（見上方「繪製分兩段」）。
- `--debug-draw` 現在只畫角色受擊框、判定框、飛行道具（`FightingGame.cpp:630–643`）。M6 加畫 `map.platforms()` 的 `box`（藍色），才能驗收「碰撞線和圖片頂面對齊」（第 2 輪 🟢8）。
- 中央晾衣架懸在半空，美術上要畫出支撐（從兩邊水塔拉過來的晾衣繩），避免看起來又「潦草」；吊籃吊索的位置也不要穿過晾衣架主體（第 2 輪 🟢15）。
- **其他文件**（第 2 輪 🟢12）：M4 同步更新 `docs/design/fighting.md` §6（HUD：延遲紅條、蝸牛殼回合點、技能 `CooldownIcon`，第 3 輪 🟢13）；M6 同步更新 `docs/design/fighting.md` §5（舊的「左低右高」配置、座標、出生點、圖塊畫法）和 §7，並在 Plan.md 決策紀錄寫「對打配置改為左右對稱、鏡頭約 0.85」。

| 素材（`assets/images/maps/fighting/`） | 內容 | 參考圖 |
|---|---|---|
| `roof_left.png`、`roof_right.png` | 兩棟宿舍頂樓的完整樓頂和樓身：水泥女兒牆、樓頂防水地面、樓身是外牆磚和窗；下緣漸暗，接到畫面底部 | `rooftop_bg.png`（配色、光線）、`assets/images/maps/rooftop/`（舊作頂樓地板） |
| `gondola.png` | 擦窗吊籃：金屬框、護欄、兩條吊索接點；寬 160 px 平台 | 同上 |
| `roof_water_tank.png` | 水塔，塔頂是平台（寬 160） | 同上 |
| `roof_laundry.png` | 中央晾衣架：橫桿和被單，頂面是平台（寬 200） | 同上 |
| `roof_ac_rack.png` | 外牆冷氣機架平台：鐵架上放冷氣室外機（寬 110，支架在碰撞線下方） | 同上 |
| `roof_antenna_deck.png` | 天線維修平台：鐵格柵平台加天線桿（寬 130） | 同上 |
| `deco_ac_unit.png`、`deco_railing.png` | 頂樓裝飾物件（頂樓地面上的冷氣機、女兒牆欄杆） | 同上 |
| `lake_ground.png` | 湖畔主地面：草皮頂面 + 石砌岸邊側面，左右兩端是石塊收邊 | `lakeside_bg.png`、`assets/images/maps/campus/`（舊作校園素材的草、石頭） |
| `lake_dock.png` | 左右木棧板，下方有支撐木樁（寬 180） | 同上 |
| `lake_pavilion.png` | 成功湖涼亭：屋頂是平台（寬 280），柱子和基座是裝飾 | `reference/012-art/nthu_ref/` 的成功湖涼亭實景照、`lakeside_bg.png` 遠景涼亭 |
| `lake_boat.png` | 小木船（寬 130） | `lakeside_bg.png` |
| `lake_willow.png` | 垂柳粗枝平台：枝幹頂面是平台（寬 160），含一段樹幹和垂下的柳條 | `lakeside_bg.png` 兩側的垂柳 |
| `deco_reed.png`、`deco_lamp.png`、`deco_rock.png` | 湖畔裝飾物件 | 同上 |

- 生成方式：同 §3.8（GPT image、Claude 寫 prompt 並驗收）。驗收重點：
  - 像素密度和配色要與背景一致（背景是夕陽或夜景）。
  - 平台頂面是**水平直線**，和碰撞線一致。
  - 沒有文字和 logo。
  - 透明背景乾淨。
- 缺檔判斷照 §3.5-5 的做法（`al_filename_exists()`），缺檔時退回目前的貼圖畫法，保證永遠能跑。
- `tile_*.png` 舊素材保留，作為退回用。

## 4. 實作步驟（里程碑；分支 `plan/013-demo-polish`，PR 給組員 A 自審）
| 里程碑 | 內容 | 預估 |
|---|---|---|
| **M1a 設定與結算** | §3.1 SaveManager（只做設定）、§3.2 拉桿（先用程式畫的暫時樣式）、SettingsScene、§3.4-1／-2（角色名、預設 Next Stage）、§3.7 BGM 音量 | 2 小時 |
| **M1b 排行榜** | §3.1 排行榜存檔、§3.3 LeaderboardScene、ResultScene 寫入紀錄、更新 `fighting.md` §7 | 1.5–2 小時 |
| **M2 搶蝸牛殼** | §3.5-1 暈眩動畫與狀態圖示、-2 腳印、-3 狗叫距離、-4 問號（先用程式畫的問號）、-7 拿掉 P1／P2 | 2 小時 |
| **M3 美術** | §3.8 角色與 UI 素材生成與驗收 → 接上 §3.5-4／-5／-6、§3.4-3 跳舞、§3.4-4 結算抱殼、§3.2 拉桿美術、§3.8 九宮格框（套用範圍見 §5「像素風框」那條驗收） | 4–6 小時（受 GPT 額度影響） |
| **M4 對打 HUD** | §3.6（含 §3.6-5 整套 HUD 素材與技能圖示） | 3 小時 |
| **M6 對打地圖** | §3.10：先做鏡頭縮小（`WORLD_VIEW_SCALE`、世界座標）→ 宿舍頂樓 v2（配置 + 美術）→ 成功湖畔 v2（小船浮動可退回成固定） | 4–5 小時（受 GPT 額度影響） |

- 每個里程碑：0 warning 編譯 → Claude 截圖自驗 → **新的**獨立子代理（Sonnet／Opus 5.5）依 `docs/templates/review_template.md` 做程式審查 → 修到通過 → commit + push 分支。
- **試玩停點**（`CLAUDE.md` 規則，第 1 輪 🟡5）→ **組員 A 已授權一路做完**（見表頭），以下原規則不適用：每個里程碑完成後**停下來**，在對話給組員 A「怎麼啟動 + 試玩清單（做什麼 → 應該看到什麼）」，等回饋後才做下一個。若組員 A 在新 session 授權「一路做完」（像計畫 012 那樣），就改成只回報、不等待，並把授權寫進本計畫表頭。
- M3 的 GPT 生圖可以和 M2／M4 平行進行：生圖丟背景執行，同時寫程式。
- 全部完成：README 截圖更新（Leaderboard、Settings、抱殼、新 HUD）→ Plan.md 更新 → 開 PR（標註 ★ 共用介面與組員 B 相關）→ 組員 A 審查並 Squash merge。
- **時間不夠的砍法**：M4 → M6 的成功湖畔（只留頂樓；舊湖畔配置要平移，見 §6-6）→ M3 的跳舞 → M3 的抱殼（改用胸前畫殼的退回方案）。M1a／M1b 不能砍（proposal 已承諾）。
- 建議順序：M1a → M1b → M2 → M6（頂樓）→ M3 → M4 → M6（湖畔）。GPT 生圖丟背景執行，可以和寫程式同時進行。

## 5. 驗收方式
- [ ] `mingw32-make` 編譯 0 warning；第三關單元測試照樣通過（Makefile 沒有 test target，指令是：`g++ -std=c++17 -Isrc tests/SupplySpawnerTests.cpp src/games/supply_game/SupplySpawner.cpp src/games/supply_game/SupplyCarryItem.cpp src/utils/Vec2.cpp -o build/supply_tests.exe $(pkg-config --cflags --libs allegro-5 allegro_primitives-5 allegro_font-5 allegro_image-5 allegro_ttf-5) && ./build/supply_tests.exe`，在 Git Bash 執行）。
- [ ] 主選單 → Settings：左右鍵調音樂拉桿，BGM 音量即時改變；調音效拉桿會播試聽音效；關掉遊戲重開，音量維持上次的設定。
- [ ] 遊戲中按 ESC：暫停選單的音量是同樣的拉桿，調整後回主選單的 Settings 也同步；關閉暫停選單後重開遊戲，設定仍保留。**三款小遊戲（含第三關）的暫停選單都要測。**
- [ ] 拉桿：按住左右鍵會連續變動；滑鼠點軌道或拖曳把手可以直接設定音量。
- [ ] 打完一局搶蝸牛殼（有勝方）→ 結算顯示「New Record!」→ 主選單 Leaderboard 的搶蝸牛殼分頁有這筆紀錄（角色名、用時、日期）；左右鍵切換三個分頁；平手不記錄；截圖模式不寫存檔。
- [ ] 結算標題是「Snail Scramble - Bob Wins!」這種角色名格式；自由模式兩人同角色時是「Bob (P1) Wins!」；故事模式游標預設在 Next Stage。
- [ ] 搶蝸牛殼結算：勝方抱著殼走出畫面，頭上沒有殼。
- [ ] 對打結算：勝方走到定位後循環跳舞。
- [ ] 搶蝸牛殼：角色頭上**沒有** P1／P2 標記。
- [ ] 搶蝸牛殼被暈：角色左右搖晃、頭上有星星繞圈，**頭上沒有小方塊**；HUD 狀態圖示沒有外框，但還有秒數。
- [ ] 狗走過的路上有腳印並淡出；玩家靠近狗，狗叫聲明顯變大，遠離就幾乎聽不到。
- [ ] 神秘人放瞬移：起點出現平貼地面的紫色問號，會脈動；可見性和以前一樣（兩邊都看得到）；不會被樹或圍欄蓋住。
- [ ] 拿到蝸牛殼：四個方向走路都是雙手抱殼，頭上沒有殼；持殼時放大招，殼不會消失；劇情裡的持殼姿勢也是抱著；抱殼時角色大小和走路時一樣。
- [ ] 缺檔退回：暫時把某個角色的一張 `carry_*` 改名 → 該角色整組改用胸前畫殼，畫面上沒有洋紅方塊。
- [ ] 對打 HUD：血條、能量條、計時器、名牌、回合點都是像素風圖片（沒有平塗色塊和程式畫的圓圈）；技能小方塊（`CooldownIcon`）取代藍色 H 圓圈，P1／P2 的按鍵字母都正確；延遲紅條會追上；技能小方塊有 CD 轉圈和秒數、冷卻好時閃一下；夕陽和夜景兩張地圖上都看得清楚。
- [ ] 像素風框（第 1 輪 🟢16、第 2 輪 🟡7）：改 `UiDraw::panel()` 本身的實作，讓它畫 `frame_panel.png` 九宮格（缺檔時退回現在的圓角框），所以**所有**呼叫處一起換。
  - 圖片來源（第 3 輪 🟡3）：`UiDraw` 全是 static 函式，拿不到 `ResourceManager`。新增 `UiDraw::setPanelFrame(ALLEGRO_BITMAP*)`，由 `Game` 在 `ResourceManager` 準備好後設定；圖片由 `ResourceManager` 持有，`panel()` 裡不自己 `al_load_bitmap`。未設定時退回圓角框。
  - 最小尺寸：面板寬或高小於九宮格四角加起來時，四角改成等比縮小，不能重疊（例如 `ControlsGuide` 的小面板）。
  - 顏色參數：`fill` 仍然畫在框內當底色（保留各畫面原本的底色與透明度），`border` 忽略；簽名不變，呼叫端不用改。
  - `DialogBox` 在 `panel()` 之後自己畫的內側圓角細線（`DialogBox.cpp:66`）一併拿掉。
  - 實作時 grep 列出全部呼叫處，逐一截圖確認：搶蝸牛殼 HUD、暫停選單、Settings、Leaderboard、結算統計框、About、CharacterSelect、ModeSelect、PlaceholderScene、**劇情對話框與說話者名牌（`DialogBox`）**、**三款小遊戲的開場按鍵說明（`ControlsGuide`，含第三關）**。
- [ ] 第三關和對打的 BGM 聽起來和其他場景差不多大聲。
- [ ] 對打兩張地圖：沒有紅白警示條、灰色方磚塊、純色吊籃、棋盤格邊緣；平台和裝飾物件與背景同一種像素風；平台配置照 §3.10 的表；`--debug-draw` 的碰撞框和圖片頂面對齊。
- [ ] 鏡頭縮小：對打角色頭上**沒有** P1／P2 標籤；被打出畫面時，邊緣箭頭指向角色（左右兩端都要測）；角色在畫面上約 80 px 高；背景仍然填滿畫面；HUD 位置和大小不變；大招拉近仍然對準發動者，前搖時聚光燈在腳下、角色和戰場上的位置重疊不跳位；選地圖預覽的平台沒有超出卡片；大招插圖正常；飛行道具飛出世界邊界才消失；被打出世界邊界才出局。
- [ ] 地圖可玩性：用 `--input` 腳本實際從出生點跳上每個平台（截圖證明）；兩位玩家的出生點與地形左右對稱；吊籃和小船移動時，站在上面的角色會跟著移動、不抖動、不穿透；從主地面邊緣被打飛會出局；HUD 不會蓋住最高的平台。

## 6. 風險與待決問題
1. **GPT 額度**：64 張抱殼 + 16 張跳舞是最大的量。若額度用完 → 先完成程式退回方案（胸前畫殼、程式跳舞），之後有額度再換圖。
2. **抱殼圖一致性**：之前試玩被退過「比例不對、道具看不懂」的圖。驗收時要和原作者 `walk_*` 圖並排比較，不合格就走退回方案，不要硬塞。
3. **共用介面（★）**：
   - `src/core/SaveManager`（新）、`Game`（加 `save()`）
   - `src/core/InputManager`（加 `mouseHeld()`）
   - `src/ui/VolumeSlider`（新）、`PauseMenu`（`update()` 加 `dt` 參數）、`CooldownIcon`（`draw()` 加 `dimmed`、`flashProgress` 兩個有預設值的參數；加 static `setSlotFrame()`）、`UiDraw`（`panel()` 改用九宮格，簽名不變；加 static `setPanelFrame()`、public `nineSlice()`）
   - `src/entities/CharacterInfo`（加 `hasAllFrames(kind)`：一次檢查 16 張影格是否都存在，抱殼／跳舞的缺檔判斷共用；M3 程式審查 🟡1 補列）
   - 對打模組內部（不是共用介面）：`Platform` 加垂直移動欄位、`PlatformCharacter` 加剩餘冷卻秒數 getter、`FightingConfig` 加 `WORLD_VIEW_SCALE`／`WORLD_W`／`WORLD_H`
   - `GameSession.h` 不改
   - 已用 grep 確認（2026-12-21）：第三關（`src/games/supply_game/`）沒有直接呼叫 `CooldownIcon` 和 `UiDraw::panel`。但它繼承 `MiniGame`，所以暫停選單（`PauseMenu`）會跟著變，要測。
4. **組員 B**：Settings／Leaderboard 原本是 B 的分工，這次由 A 完成；第三關 BGM 音量調整；第三關的暫停選單和開場按鍵說明外觀會跟著變；劇情對話框（`DialogBox`）外觀也會變（隊友正在改劇情台詞，要告知）。PR 描述與 Plan.md 決策紀錄都要寫，並轉告隊友。
5. **非整數縮放的像素破碎**（第 2 輪 🟢15）：專案沒有開線性過濾。約 0.85 的縮放在最近鄰取樣下，部分像素行列會被吃掉或重複。實作後要截圖放大確認角色臉部和平台描邊沒有明顯破碎；若破碎明顯，再和組員 A 討論是否只對世界層開 `ALLEGRO_MIN_LINEAR`。
6. **地圖配置改變會影響手感**：新平台位置沒有經過試玩。M6 完成後一定要停下來給組員 A 試玩兩張圖。若覺得不好玩，可以只保留新美術、退回原本的配置。注意：鏡頭縮小後世界是 1506×847，舊配置是以 1280×720 設計的，不能直接用。要整體平移 (+113, +127)（新世界的置中偏移），實心平台的高度改成延伸到 `WORLD_H`，出生點也一起平移（第 3 輪 🟡6）。
7. **Demo 日期**：12/22 或 12/24。若是 12/22，建議只做 M1a + M1b + M2 + M6（頂樓），其他排到 12/24 前。
8. 待組員 A 決定：
   - ~~Demo 日期~~ → 組員 A 已決定：**12/24**，全部里程碑都做。
   - ~~遊戲中角色頭上的「P1／P2」~~ → 組員 A 已決定：**對打和搶蝸牛殼都拿掉**（§3.10、§3.5-7）。
   - 對打以外的關卡，勝方要不要也跳舞？本計畫預設只做對打。

---

## 審查紀錄
<!-- 每一輪審查貼在這裡，格式見 docs/templates/review_template.md。撰寫 AI 修改後在每條意見下方回覆處理方式。 -->

### 第 1 輪審查

| 欄位 | 內容 |
|---|---|
| 審查者 | Claude 獨立子代理（Opus 5.5） |
| 日期 | 2026-12-21 |
| 判定 | 需修改 |

（審查時的版本還沒有 §3.10 對打地圖，也沒有 §3.6-5 整套 HUD 素材；這兩段是之後依組員 A 追加需求寫的，交給第 2 輪一起審。）

| # | 等級 | 意見摘要 | 處理方式 |
|---|---|---|---|
| 1 | 🔴 | 神秘人問號：現在的程式兩邊都看得到，`secret` 只用在 `EffectSprite`；「畫在地面層」會讓 M4 修好的「被圍欄、樹蓋住」問題回來 | §3.5-4 改成「只換外觀，可見性和繪製順序都不變」；驗收改寫 |
| 2 | 🔴 | 「所有抱殼」漏了 `ResultScene::drawWinner()` 搶蝸牛殼結算的頭上殼，也漏了持殼時放大招（`ult_*` 圖）殼會消失 | 新增 §3.4-4（結算抱殼）；§3.5-5 加「持殼時放大招 → 胸前補畫殼」；驗收補兩條 |
| 3 | 🔴 | `ResourceManager::bitmap()` 缺檔會回傳洋紅替代圖，不是 null，所以「缺檔退回」做不到 | §3.5-5 改成載入時用 `al_filename_exists()` 檢查，以角色為單位（16 張全在才用）；其他素材同一套做法；驗收加缺檔測試 |
| 4 | 🟡 | 對打技能格沒有圖示來源，也沒有剩餘秒數 | §3.6-3 寫明 8 張技能圖示（加進 §3.8）和缺檔退回；`PlatformCharacter` 加 `*CooldownRemaining()` |
| 5 | 🟡 | 沒照 `CLAUDE.md`「每個里程碑停下試玩」；建議 M1 拆成 M1a／M1b | §4 加「試玩停點」，並寫明組員 A 授權一路做完時的改法；M1 拆成 M1a（設定與結算）／M1b（排行榜） |
| 6 | 🟡 | `CooldownIcon` 沒有狀態，`readyFlash` 做不到「那一刻」；變暗也要新參數 | §3.6-3 改成 `dimmed`、`flashProgress` 兩個有預設值的參數，「剛轉好」由 `FightingHud` 判斷 |
| 7 | 🟡 | 暫停選單的音量誰存檔？沒有「放開按鍵」事件 | §3.1 改成「離開時存」：`SettingsScene` 離開時、`MiniGame` 關閉暫停選單時 |
| 8 | 🟡 | 拉桿的滑鼠和按住連續變動沒有規格 | §3.2 寫明 0.35 秒後每 0.06 秒一格；滑鼠點軌道或拖曳直接設值 |
| 9 | 🟡 | 自由模式兩人同角色時，「Bob Wins!」分不出是誰 | §3.4-1 改成「Bob (P1) Wins!」 |
| 10 | 🟡 | 對打排行榜和 `fighting.md` §7（累積勝場）矛盾 | 採用計畫的「獲勝用時」；M1b 同步更新 `fighting.md` §7，並寫決策紀錄 |
| 11 | 🟡 | 第三關繼承 `MiniGame`，暫停選單也會變 | §2、§6 補上；驗收加「三款小遊戲的暫停選單都要測」 |
| 12 | 🟢 | 血條框檔名不一致；回合點沒寫來源 | §3.8 移除 `frame_bar.png`，統一用 §3.6-5 的檔名；回合點直接用 `snail_shell.png` |
| 13 | 🟢 | `carry_*`／`dance_*` 畫布尺寸要和 `walk_*`／`fight_idle_0` 一致 | §3.8 加「畫布尺寸」規則 |
| 14 | 🟢 | 腳印要在 `drawGround()` 之後另外畫；狗消失後腳印照樣淡出 | §3.5-2 補上 |
| 15 | 🟢 | 第三關單元測試沒有 make target | §5 寫出實際的編譯和執行指令 |
| 16 | 🟢 | 「沒有殘留圓角框」範圍不明 | §5 改成直接改 `UiDraw::panel()` 的實作，所有呼叫處一起換，並列出全部畫面逐一截圖 |
| 17 | 🟢 | 跳舞時機、劇情持殼用哪張圖 | §3.4-3 寫明走到 `WALK_TO_X` 後才跳；§3.5-6 指定 `carry_right_0` 加上 `flip` 規則 |

### 第 2 輪審查

| 欄位 | 內容 |
|---|---|
| 審查者 | Claude 獨立子代理（Opus 5.5，與第 1 輪不同） |
| 日期 | 2026-12-21 |
| 判定 | 需修改 |

- 第 1 輪 17 條都有對應修改，審查者到程式碼查證過。
- §3.10 平台座標驗算全部通過：左右鏡像對稱、相鄰平台可達、出生點鏡像、最高平台不被 HUD 蓋住。依現有跳躍數值，一段跳約 180.6 px，同高度水平約 231 px。
- 審查期間組員 A 決定劇情台詞改由組員 B 負責，§3.9 已改為「不做」（劇情持殼姿勢仍由 A 改）。

| # | 等級 | 意見摘要 | 處理方式 |
|---|---|---|---|
| 1 | 🔴 | `FightingMap::draw()` 背景和平台寫在一起。直接包世界縮放會讓背景填不滿；選地圖預覽也會超出卡片 | §3.10 拆成 `drawBackground()`（螢幕）／`drawPlatforms()`（世界），寫明 `drawGame()` 三段順序；預覽平台用 `0.4 × WORLD_VIEW_SCALE` |
| 2 | 🟡 | 大招前搖層整層都是世界座標，不只 focus 要換算 | §3.10 寫明 transform 組法；驗收加「聚光燈在腳下、不跳位」 |
| 3 | 🟡 | 藍色「H」圓圈是技能冷卻，不是格擋；`guard_badge` 沒有資料來源 | 刪除 `guard_badge.png`，改由技能 `CooldownIcon` 取代；HUD 素材數量改為 7 |
| 4 | 🟡 | 「剛轉好」方向寫反（ratio 0 = 可用） | 改成「上一幀 > 0、這一幀 ≤ 0」；重攻擊格加能量條件 |
| 5 | 🟡 | 平台和圖片的對應、裝飾物件沒有資料結構；柳枝、冷氣架、天線台沒有素材 | `Platform` 加 `image`／`imageTopOffset`；`FightingMap` 加 `Decoration` 清單；補上 `lake_willow`、`roof_ac_rack`、`roof_antenna_deck`，數量改為約 17 |
| 6 | 🟡 | 「調回 0.9 即可」不成立 | 改成「只支援這個倍率，改倍率要重排配置」；`WORLD_W／H` 用整數 1506／847，倍率由 `SCREEN_W / WORLD_W` 算出 |
| 7 | 🟡 | `UiDraw::panel()` 也影響 `DialogBox`、`ControlsGuide`；顏色參數怎麼處理沒寫 | 驗收補上劇情對話框和三款小遊戲的按鍵說明；`fill` 當底色、`border` 忽略；拿掉 `DialogBox` 內側細線；§2／§6 補上對組員 B 的影響 |
| 8 | 🟢 | `--debug-draw` 不畫平台框 | M6 加畫平台 `box`（藍色） |
| 9 | 🟢 | 「只能搭吊籃過去」不成立 | 改成三種走法 |
| 10 | 🟢 | 吊籃 `startX`、小船速度與相位、`reset()`／`update()`、`rideMovingPlatform()` 呼叫順序 | 吊籃 `startX = 663`；小船 `speedY = 25`、同相位；寫明要改的函式和呼叫順序 |
| 11 | 🟢 | 湖畔最高平台寫錯 | 改成柳枝 y 487 ≈ 螢幕 414 |
| 12 | 🟢 | `fighting.md` §5、§7 要同步 | M6 同步更新，並寫決策紀錄 |
| 13 | 🟢 | 技能格字母不要寫死 | 用 `InputManager::keyLabel()` |
| 14 | 🟢 | 延遲紅條沿用常數；漸層怎麼做 | 沿用 `HP_GHOST_DELAY`／`HP_GHOST_SPEED`；用 tint 變色 |
| 15 | 🟢 | 非整數縮放像素破碎；晾衣架懸空 | §6 加風險 5；§3.10 寫明晾衣架要畫出支撐 |

### 第 3 輪審查

| 欄位 | 內容 |
|---|---|
| 審查者 | Claude 獨立子代理（Opus 5.5，與第 1、2 輪不同） |
| 日期 | 2026-12-21 |
| 判定 | 需修改（已達 3 輪上限 → 依 `CLAUDE.md` 交給組員 A 決定） |

- 第 1 輪 17 條、第 2 輪 15 條都確認已改到。引用的行號、常數、grep 次數都查證正確。
- §3.10 座標再次驗算通過。

| # | 等級 | 意見摘要 | 處理方式 |
|---|---|---|---|
| 1 | 🔴 | 世界縮小後，對打頭上 P1／P2 標籤和出畫面箭頭用世界座標，但 HUD 在螢幕 transform 下畫，會錯位；計畫寫「HUD 不改」 | 組員 A 同時決定「對打頭上不用 P1P2」→ 刪除 `drawHeadLabel()`；`drawOffscreenArrow()` 乘上 `WORLD_VIEW_SCALE`，出界判斷改用 `WORLD_W/H`；驗收補上 |
| 2 | 🟡 | 拖曳需要 `mouseHeld()`；按住連續變動需要 `dt` | `InputManager` 加 `mouseHeld()`、`PauseMenu::update()` 加 `dt`；兩項都列進 ★ 共用介面 |
| 3 | 🟡 | `UiDraw`／`CooldownIcon` 拿不到圖片；`frame_slot` 沒人用 | 加 static `UiDraw::setPanelFrame()`、`CooldownIcon::setSlotFrame()`，由 `Game` 設定；寫明 `CrownHud` 會跟著變；加最小尺寸規則 |
| 4 | 🟡 | 搶蝸牛殼結算勝方往左走，應該用 `carry_left` | §3.4-4 改成 `carry_left_*` |
| 5 | 🟡 | 驗收殘留「格擋提示」 | 改成「技能小方塊取代藍色 H、按鍵字母正確」 |
| 6 | 🟡 | 退回舊配置或砍掉湖畔時，舊座標不能直接用 | §4、§6-6 寫明平移 (+113, +127)、實心平台延伸到 `WORLD_H` |
| 7 | 🟢 | `SCREEN_W / WORLD_W` 是整數除法 | 改成 `1280.0 / WORLD_W` |
| 8 | 🟢 | 結算標題用 `displayName()` 會有中文，字型不支援 | 只取英文名 |
| 9 | 🟢 | 吊籃 `startX` 應為 673 | 已改 |
| 10 | 🟢 | 「剛轉好」偵測要寫在 `FightingHud::update()` | 已寫明 |
| 11 | 🟢 | 存檔要涵蓋所有關閉暫停選單的路徑 | 集中在 `MiniGame::closePause()` |
| 12 | 🟢 | 標題殘留「劇情台詞」、HUD 素材數量、M3 範圍、`headDecorationHeight()` 所在類別、M5 已移除 | 都已修正 |
| 13 | 🟢 | `fighting.md` §6 HUD 要同步 | M4 一起更新 |
| 14 | 🟢 | 跳舞和走路的畫布高度可能不同 | 跳舞的縮放倍率用 `walk_right_0` 的高度算，並截圖比對 |
| 15 | 🟢 | Demo 日期未定 | 移到 §6-8 待決 |

---

## 程式審查紀錄

### M1（M1a + M1b 合併）程式審查第 1 輪

| 欄位 | 內容 |
|---|---|
| 審查者 | Claude 獨立子代理（Opus 5.5） |
| 日期 | 2026-12-21 |
| 範圍 | `36b2748` |
| 判定 | **通過**（0 🔴） |

- 實測：0 warning、第三關單元測試通過；截圖模式不寫檔（md5 不變）；排行榜排序、壞行跳過、同角色「Bob (P1) Wins!」、故事模式預設 Next Stage、所有暫停選單關閉路徑都存檔；BGM 三首平均約 −14 dB。
- 組員 A 追加：Leaderboard／Settings 全英文；結算右側數據欄英文並用角色名、不寫 P1／P2（`8398593`）。

| # | 等級 | 意見摘要 | 處理方式 |
|---|---|---|---|
| 1 | 🟡 | 設定檔數字壞掉會變 0%（靜音） | `parseNumber()` 用 `strtod` 檢查，壞掉就保留預設值 |
| 2 | 🟡 | 排行榜數字壞掉會變 0 秒永遠第 1 | 同上；用時 ≤ 0、分數 < 0 的行跳過 |
| 3 | 🟡 | Plan.md 沒記排行榜規則改變、分工敘述過時 | 計畫結束時一起更新 Plan.md |
| 4 | 🟢 | 日期欄太靠右、分頁字太擠 | `COL_DATE` 左移 50、分頁加寬到 290 |
| 5 | 🟢 | 取英文名寫了兩次 | 保留（避免改 `CharacterInfo` 共用介面），兩處都有註解 |
| 6 | 🟢 | 截圖改結果後仍閃 New Record | `applyDebugOption` 把 `recordRank` 設回 -1 |
| 7 | 🟢 | PauseMenu 用不到的 label 和 `<cmath>` | 已刪 |
| 8 | 🟢 | 暫停中直接關窗不存音量 | 計畫範圍外，不處理 |

### M2 程式審查第 1 輪

| 欄位 | 內容 |
|---|---|
| 審查者 | Claude 獨立子代理（Opus 5.5） |
| 日期 | 2026-12-21 |
| 範圍 | `7e3c7a0` |
| 判定 | **通過**（0 🔴） |

- 實測：乾淨編譯 0 warning；暈眩搖晃與漩渦、狀態圖示無外框、狗腳印交錯淡出、神秘人地上問號（兩邊可見、畫在最上層）、持殼暈眩都截圖確認。
- 神秘人問號直接用了 GPT 素材（比計畫「M2 先用程式畫」更進一步）。

| # | 等級 | 意見摘要 | 處理方式 |
|---|---|---|---|
| 1 | 🟡 | `parseNumber()` 接受 `nan`／`inf`，排序變成未定義行為 | 加 `std::isfinite()` |
| 2 | 🟢 | 持殼暈眩時殼不跟著搖晃 | M3 改成抱殼後自然消失 |
| 3 | 🟢 | 卡住重生的瞬移可能被當成走路留腳印 | `appearAt()` 設 `justAppeared`，那一幀不留腳印 |
| 4 | 🟢 | `updateFootprints` 沒用到 `dt` | 拿掉參數 |
| 5 | 🟢 | `<deque>` 位置 | 移到專案標頭之後 |
| 6 | 🟢 | 註解還寫 P1／P2 標記 | 已改；`FLOAT_TEXT_LIFT` 數值不動 |
| 7 | 🟢 | PauseMenu 多餘空行、default label | 已改並加註解 |
| 8 | 🟢 | CrownConfig 區塊註解 | 已改 |

### M3 程式審查第 1 輪

| 欄位 | 內容 |
|---|---|
| 審查者 | Claude 獨立子代理（Opus 5.5） |
| 日期 | 2026-12-21 |
| 範圍 | `git diff 3cef215..dcbe9ba -- src/ assets/CREDITS.md` |
| 判定 | **通過**（0 🔴） |

- 實測：0 warning；對打結算跳舞大小一致、搶殼結算抱殼走路、向上走殼邊、持殼暈眩、持殼放大招、劇情左右抱殼都截圖確認；把素材複製出來拿掉 `carry_left_2`、`dance_3`、`frame_panel`、`frame_slot`、`slider_knob` 測缺檔，全部退回且沒有洋紅方塊；`~Game` 先清掉靜態框指標才釋放素材。

| # | 等級 | 意見摘要 | 處理方式 |
|---|---|---|---|
| 1 | 🟡 | `CharacterInfo::hasAllFrames()`、`UiDraw::nineSlice()` 兩個共用介面沒列進 §6-3 | 已補進 §6-3，PR 描述 ★ 清單一併列出；`framePath` 註解補上 `"carry"` |
| 2 | 🟡 | §3.8 寫 `dance_*` 畫布要和 `fight_idle_0` 一樣大，實際各角色不同 | **實際做法**：`dance_*` 腳底對齊，縮放倍率以該角色 `walk_right_0` 的高度為準（`ResultScene::setupCharacters()`），所以畫布大小不影響畫面大小 |
| 3 | 🟢 | 背對鏡頭的殼邊改成程式畫（身後畫 1.7 倍的殼），不是畫在圖裡 | 記錄偏離：64 張圖若再重生背面版本太耗 GPT 額度，程式畫的效果截圖確認可接受 |
| 4 | 🟢 | 補畫的殼不跟著暈眩旋轉 | 只在缺圖／放大招／向上走時看得到，不處理 |
| 5 | 🟢 | 腰部比例 0.42 寫了三份 | 不處理（共用場景不 include 搶殼設定）；PR 後有空再整理 |
| 6 | 🟢 | `headTopY()` 註解過時 | 已改 |
| 7 | 🟢 | `nineSlice` 沒擋空指標 | 已加 `if (!bmp) return;` |
| 8 | 🟢 | 拉桿把手可點範圍比圖小 | 不處理（點拉桿本身也能拖） |
| 9 | 🟢 | 使用中的亮黃框是圓角，疊在像素框上 | M4 截圖看過，對打不用「使用中」狀態；搶殼可接受 |
| 10 | 🟢 | `CooldownIcon` 的 `dimmed`／`flashProgress` 提前在 M3 做 | 註記：屬於 §3.6-3，M4 直接使用 |
| 11 | 🟢 | 劇情退回方案的殼不跟著變暗 | 沿用舊行為，不處理 |
| 12 | 🟢 | `SHELL_BACK_SCALE` 型別是 float | 不處理 |

### M4 實作紀錄（對打 HUD）
- 版面：所有像素風素材一律 2 倍（不用小數倍率）；P1 在左上，P2 整個面板以畫面中線鏡像（`mirrorX()`、`ALLEGRO_FLIP_HORIZONTAL`）。能量條外框和名牌用九宮格拉到需要的寬度。
- 頭像：**偏離 §3.6-1**——`portraits/*.png` 是白色圓角卡片，放進深色圓框很突兀，改用和搶蝸牛殼 HUD 相同的做法（`walk_down_0` 上半部，背景透明）。
- 技能圖示自帶金框，和 `frame_slot` 疊起來截圖看過可接受，不另外裁切。
- 名牌：組員 A 試看後要求「字只寫 P1／P2、顏色要明顯」→ 名牌縮短成 84 px，P1 金黃、P2 水藍（紅底上不用玩家色，P1 紅色會糊掉）。計時數字依回饋往下 6 px，對齊框內部正中。
- `CooldownIcon`：剩不到 0.001 秒時會閃一下「0」→ 至少顯示 1。
- 截圖除錯新增 `--set p1wins=1`／`p2wins=1`（只改 HUD 顯示的勝場）。
- 驗證（截圖）：夕陽湖畔、夜景頂樓兩張圖都清楚；延遲紅條從中間那側消失；血量 ≤ 25% 變紅；勝場殼點亮；技能冷卻秒數、轉好時閃白＋彈跳；能量不足時重攻擊格變暗；拿掉 `energy_full.png` 與一張技能圖示 → 整組退回程式畫長條、技能格改用刀光圖，沒有洋紅方塊。

### M6 實作紀錄（對打地圖：鏡頭 0.85、頂樓 v2、湖畔 v2）
- **鏡頭與座標**：`FightingConfig` 加 `WORLD_W = 1506`、`WORLD_H = 847`、`WORLD_VIEW_SCALE = 1280.0 / WORLD_W`、`MAP_ART_SCALE = 2`（地圖圖 1 美術像素 = 2 世界像素）、`BOAT_SPEED = 25`；拿掉用不到的 `EDGE_WARNING_W`。
  - **世界座標**（跟著縮放）：`FightingMap` 全部座標與 `standardSafeArea()`、`PlatformCharacter` 的出生朝向（`spawn.x < WORLD_W / 2`）、`Projectile` 出界（`WORLD_W ± 60`）、平台／裝飾／繩子／吊索、角色、飛行道具、特效、大招前搖層、`--debug-draw` 框。
  - **螢幕座標**（不縮放）：背景圖、HUD（含 `drawBanner`）、大招插圖（`*CutIn`）、選地圖的卡片版面、`drawWindupBackdrop()`／`fillScreen`。
  - **要換算的兩處**：`FightingHud::drawOffscreenArrow()`——「出畫面」用 `WORLD_W/H` 判斷，角色位置乘 `WORLD_VIEW_SCALE` 才畫（箭頭維持螢幕大小）；`drawWindupLayer()`——先套世界縮放，再以 `focus × WORLD_VIEW_SCALE`（螢幕座標）為定點放大 2.2 倍。
  - `drawGame()` 順序：震動 → 背景 → 世界縮放（先縮放再套震動，震動位移仍是螢幕像素）畫平台／裝飾／角色／飛行道具／特效／debug → 還原畫 HUD。選地圖預覽：背景縮 0.4、平台縮 `0.4 × WORLD_VIEW_SCALE`，並用 `al_set_clipping_rectangle` 裁在卡片內（平台圖比世界底邊多畫 30 px，防震動露底）。
- **`FightingMap`**：`draw()` 拆成 `drawBackground()`／`drawPlatforms()`；`Platform` 加垂直移動欄位（`speedY/minY/maxY/startY/deltaY`）、`image`、`imageTopOffset`、`flipX`、`cables`、`bitmap`；新增 `Decoration`、`Rope`、`loadArt()`（建好地圖後一次解析圖片；缺檔留 `nullptr`，平台退回舊圖塊、裝飾不畫）。紅白警示條已移除。
- **`PlatformCharacter::rideMovingPlatform()`**：站在平台上時 `pos.x += deltaX`、`pos.y += deltaY`，維持在 `moveAndCollide()` 之前（註解寫明原因）。
- **素材**：17 張，由 GPT 生成圖後處理（`reference/013-art/proc_maps.py`，不進 git）：去洋紅（邊緣 2 px 內顏色換成最近的實心像素顏色、遮罩縮 1 px，沒有粉紅毛邊）→ 預乘 alpha 面積平均縮成 1 美術像素 = 2 世界像素 → alpha 二值化。背景圖 `lakeside_bg.png`、`rooftop_bg.png` **沒有動**。
- **偏離計畫與理由**：
  1. **涼亭屋頂平台寬 280 → 200**：涼亭屋脊平的部分只佔全寬的 56%，兩側飛簷是翹起的曲線，站上去會浮空。把整座涼亭縮到高 200（屋頂頂面 527 → 地面 727）後，屋脊剛好 200 寬，平台寬就取 200，並置中在 x = 753。從木棧板（右緣 553）水平空隙 100、高低差 80，一段跳到得了。
  2. **水塔刪掉中段 120 列**：GPT 畫的水塔比較高（寬高比 0.69，計畫要的是塔頂寬 160、高約 130）。後處理時刪掉塔身中段的 2 個箍圈（可重複的橫列），塔高變 136（從塔頂邊緣到支架底），支架底剛好踩在樓頂線。
  3. **碰撞線放在「斜視帶」中間，不是最上緣**：樓頂防水層、草皮這種從斜上方看的帶子，腳踩在帶子上看起來比較自然；`imageTopOffset` 的位置：樓頂 18（女兒牆角落在線上方）、湖畔地面 8、其餘平台是面向側面的頂緣 0～2，吊籃 40（地板橫條頂面，欄杆畫在角色後面）、天線台 168（地板頂面）、水塔 22、柳枝 6。
  4. **吊籃初始 x = 673**（計畫表寫 573 是範圍起點，`startX = 673` 才是中間）。
  5. **晾衣繩**：計畫說「畫出從兩邊水塔拉過來的晾衣繩」，用 `Rope`（`drawRope()` 下垂拋物線＋深色外框）畫在平台後面；吊索也用同一個函式。晾衣架本體圖保留原本垂下去的繩結。
  6. **小船上下浮動沒有退回固定**：實測沒有抖動或穿透（見下）。
  7. **缺 `reference/013-art/proc_maps.py` 在主 repo**：Write 工具擋寫主 repo 路徑（worktree 隔離），腳本放在 worktree 的 `reference/013-art/proc_maps.py`（`reference/` 被 .gitignore 擋掉不進 git）。要保存請複製到主 repo 的同名位置。
  8. 沒有改 Plan.md 的決策紀錄（避免和其他里程碑的分支衝突），合併前由主 session 補：「對打配置改為左右對稱、鏡頭約 0.85」。
- **驗證（`--screenshot`，截圖在 scratchpad `m6/`）**：
  - 兩張地圖正常、背景沒變；`--debug-draw` 的藍色碰撞線都貼在平台頂面（樓頂帶、水塔頂緣、吊籃地板、晾衣架橫桿、冷氣機頂、天線台地板、草皮、木棧板、涼亭屋脊、柳枝、船舷）。
  - 腳本跳躍（`--input`）：湖畔出生點 → 木棧板；木棧板 → 柳枝；木棧板 → 涼亭屋頂；頂樓出生點 → 左水塔頂 → 跨空隙到晾衣架；樓頂邊緣 → 外側冷氣機架；水塔頂 → 高處天線台，全部到得了。
  - 移動平台：暫時在 `updateWorld` 印出每幀「腳底 y − 平台 y」，P1 站在小船上 487 幀（船在 697～737 之間上下來回），差值全程 0、沒有掉下去；站在吊籃上 493 幀，腳底 y 差 0、相對平台的 x 偏移幾乎不變（約 0.1 px）。偵錯程式已移除。
  - 邊緣箭頭：角色在世界上方外面時，箭頭位置 = 世界座標 × 0.85（x = 830→705、1400→1190），左右下角落也正確；大招前搖：以發動者身體中心放大，聚光燈在腳下、角色和場上位置重疊；選地圖預覽平台沒有超出卡片；`--mode story` 對打固定頂樓；缺檔退回：移走 `roof_left`、`roof_water_tank`、`gondola`、`lake_ground` 後畫面改用舊圖塊、沒有洋紅方塊（測完已放回）。
  - `mingw32-make`：0 warning（`-Wall -Wextra`）。
- **已知問題**：
  - 非整數縮放（0.85 × 2 = 1.7 螢幕像素/美術像素）下，個別像素列會被吃掉或重複，放大看平台描邊有輕微粗細不均，一般縮放比例看不出來（風險 5）。
  - 角色出生在水塔支架中間（水塔和樓頂出生點同一 x 範圍），角色畫在水塔前面，視覺上有點擠，但不影響玩法。
  - 沒有試玩手感：地圖可玩性、平台間距要等組員 A 試玩確認（風險 6）。
