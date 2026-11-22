# I2P2 Final Project Proposal — 清大宿舍抽籤季

<!-- 內部備註（不會顯示在 PDF）：本檔是對助教承諾的功能。12/7 繳交後要改需先寫信問助教；半成品合格後不可再改。詳細數值與待定事項放 docs/design/*.md。 -->

- **遊戲名稱**：《清大宿舍抽籤季》（*King of the House*）
- **組員**：113034038 林芷瀅、112022145 黃昱僖
- **類型**：雙人同機（共用一個鍵盤）小遊戲合集，C++17 + Allegro 5
- **故事**：傳說擁有「魔幻蝸牛殼」的人保證抽中宿舍，兩名學生為它展開三場比賽。
- **素材**：角色與地圖沿用林芷瀅舊作（Cocos Creator）中吳是悅繪製的素材，已取得繪者同意並經助教確認；程式全部以 C++ 重寫。

## 1. 遊戲架構

![遊戲架構](images/architecture.png)

<img src="images/screenshot_menu.png" width="49%"> <img src="images/screenshot_lobby.png" width="49%">

*遊戲截圖：主選單、自由模式大廳*

## 2. 角色（4 位，三款遊戲共用）

<img src="images/screenshot_charselect.png" width="70%">

| 角色 | 搶蝸牛殼大招 | 對打技能 |
|---|---|---|
| Student 學生 | 放木牆擋路，撞到者暈眩 | 朝前丟原文書 |
| Roachy 蟑螂 | 範圍吸人並暈眩 | 拍翅短暫起飛 |
| Bob | 隱形並可瞬移 2 次 | 後撤閃步 |
| Mystery 神秘人 | 衝刺後可再按一次返回原點 | 高速衝刺攻擊 |

## 3. 小遊戲一：搶蝸牛殼（俯視角）

<img src="images/screenshot_crown.png" width="70%">

*遊戲截圖：左右分割畫面，各自跟隨 P1、P2*

- **玩法**：在校園地圖（小屋、湖與橋、宿舍屋頂、禮堂）搶一顆蝸牛殼，碰到持有者就能搶走。
- **獲勝**：先累積持有 **30 秒**者獲勝。
- **技能**：加速、角色大招。
- **道具**：碰到流浪狗會掉道具箱，6 種隨機效果（加速、減速、暈眩、對手視野縮小、持有 +5 秒、瞬移）。
- **NPC**：清大校長「高維園」會追著玩家跑，碰到會暈眩。

## 4. 小遊戲二：蝸牛殼保衛戰（橫向對打）

<img src="images/fighting_concept.png" width="70%">

*概念圖*

- **玩法**：平台上近戰／遠程對打，可跳躍、下穿平台。
- **獲勝**：三戰兩勝。每回合 HP 100、限時 99 秒；HP 歸零、被打出場外、或時間到 HP 較少就輸。HP 越低被打得越遠。
- **招式**：輕攻擊、重攻擊（集滿能量才能用）、角色技能、格擋。
- **地圖**：成功湖畔、宿舍頂樓。

## 5. 小遊戲三：寒冬織圍巾（對戰／合作）

<img src="images/knitting_concept.png" width="70%">

*概念圖*

- **玩法**：照 10×10 的圖案（校徽、熊貓、狐狸）逐針織圍巾，每場 60 秒。
- **對戰**：兩人各織一份，織錯色要拆回重織。先正確織完者勝；時間到比正確針數。
- **合作**：兩人各拿一根棒針，輪流按提示完成每一針，每排交換工作；記錄通關時間。

## 6. 系統功能
- **主選單**：Start / About / Settings / Leaderboard / Exit
- **故事模式**：三關依序 + 劇情對話（立繪、逐字顯示）+ 結局
- **自由模式**：大廳任選小遊戲，結算後可 Restart
- **其他**：ESC 暫停、音量設定、本地排行榜、各場景 BGM 與音效、全螢幕

## 7. 操作
| 動作 | P1 | P2 |
|---|---|---|
| 移動／跳躍 | W A S D | ↑ ← ↓ → |
| 輕攻擊／加速 | F | , |
| 重攻擊／大招 | G | . |
| 技能（對打） | H | / |
| 格擋（對打） | 按住 S | 按住 ↓ |
| 暫停 | ESC | ESC |

## 8. 使用的物件（OOP）

| 類別 | 繼承自 | 用途 |
|---|---|---|
| `Game` | — | Allegro 初始化、主迴圈 |
| `SceneManager` | — | 切換場景、淡入淡出 |
| `Scene` | 抽象類別 | 所有畫面的共同介面（update / draw / 處理輸入） |
| `MainMenuScene`、`LobbyScene`、`StoryScene`… | `Scene` | 主選單、大廳、劇情、角色選擇、結算等畫面 |
| `MiniGame` | `Scene` | 三款小遊戲的共同流程（開始、計時、結束） |
| `CrownGame`、`FightingGame`、`KnittingGame` | `MiniGame` | 三款小遊戲 |
| `GameObject` | 抽象類別 | 場上物件的位置、碰撞框、繪製 |
| `Character` | `GameObject` | 玩家角色（動畫、狀態、技能） |
| `TopDownCharacter`、`PlatformCharacter` | `Character` | 俯視移動（搶殼）／重力跳躍（對打） |
| `NPC`、`Item`、`Projectile` | `GameObject` | 高維園與流浪狗、道具箱、飛行道具（書、筆） |
| `Skill` | 抽象類別 | 各角色技能子類別（多型） |
| `ItemEffect` | 抽象類別 | 6 種道具效果子類別（多型） |
| `InputManager`、`ResourceManager`、`AudioManager`、`SaveManager` | — | 雙人按鍵、素材載入、音樂音效、設定與排行榜存檔 |
