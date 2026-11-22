# HANDOFF.md — 開發 session 交接

最後更新：2026-11-22（台北時間）。組員 A 是 Linda。用繁體中文溝通與寫程式註解。

## 接手位置與規則

- 搶蝸牛殼工作目錄是 `C:\Users\User\Documents\NTHU GRADE 3\I2P2\final_project_crown`，分支 `plan/001-002-core-and-crown`。相鄰的 `final_project` 是 `main` 工作目錄，Crown 的程式修改在工作分支進行。
- 先在工作分支讀 `AGENTS.md`、`docs/rules/project_rule.md`、`Plan.md` 和 `docs/workflow.md`。依當前工作，再讀 001、002、004、005 計畫、proposal §2、§4–§6、`docs/design/crown.md`、`docs/design/fighting.md` 和 `assets/README.md`。開始開發前確認 Git 狀態並同步最新 `main`。
- 只用 Allegro 5 和 C++17，採易於 Demo 解釋的 OOP。新功能依「討論 → 計畫 → 獨立 AI 審查 → 組員核准 → 實作」進行。隊友的 PR 由 Linda 審查並合併。
- 舊作在 `../final_project/reference/crown-cocos/`，唯讀參考規則與場景資料，以 C++ 重寫。素材用 main 的 `assets/`，由 Linda 維護 CREDITS。

## Git 與實作狀態

| 項目 | 目前狀態 |
|---|---|
| `main` | `688f260`，M1 由 [PR #1](https://github.com/ismesid/i2p2-final-project/pull/1) 合併，上一輪已 pull |
| 搶蝸牛殼分支 | 已 push 至 `2c06db5`，包含 `ae23ede` 的 M2 程式及目前的 005、對打設計與 proposal |
| GitHub | 上一次查詢只有 `main` 與搶蝸牛殼分支，開啟的 PR 為 0；要判斷最新狀態請重新查詢 |
| M1 | 共用流程、固定無邊框全螢幕、英文按鈕與遊戲名稱、OGG BGM。About 用 Linda，隊友署名待補。Snail Scramble 勝者開場戴殼從中央走出畫面 |
| M2 | 已自測屋頂、滑牆、兩側樓梯、卡牆復原和左右獨立鏡頭。一般版、除錯版皆 0 個編譯警告。現行屋頂顯示過大，Linda 試玩後指定改做 005 |
| 005 | 第 3 輪獨立審查通過且 Linda 已核准。proposal §2、§5 已同步。地圖增補尚待實作 |
| 003 | 對打規則討論中。已定案內容在 proposal §4、§6，實作計畫尚未完成 |

## 搶蝸牛殼接續順序

若 Linda 要繼續搶蝸牛殼，先做 [005 校園地圖（M2 增補）](docs/plans/005-crown-campus-map.md)。依計畫同步 `docs/design/crown.md`、002 有效規格和驗收指令，再實作下列內容：

- 還原舊版單張 4096×2297 草地世界，按同機場景位置放置左上小屋與草垛、右上湖橋、左下 1536×800 宿舍屋頂、右下禮堂。
- 校園各處共用同一世界，驗收地標碰撞與遮擋、橋兩端、屋頂南側入口、兩座樓梯、外緣和卡牆復原。
- P1／P2 腳底出生為 `(1728,1192)`、`(2368,1192)`。1× 鏡頭各寬 640 px，對準角色中心。中央固定殼為 `(2048,1148.5)`，開場左右內緣各見同一顆殼的一半。實作與驗收以 005 的公式和指令為準。
- 一般版與 `DEBUG=1` 編譯、確認 0 個警告並用截圖驗收。提交 `feat: M2 …`，附 `Co-Authored-By: Codex <codex@openai.com>`。交給 Linda 啟動方式、做法 → 應看到的試玩清單，以及已知問題。等本輪試玩回饋再做 M3。

之後按 [002](docs/plans/002-crown-port.md) 做 M3 → M4 → M5 → M6，每完成一個就等 Linda 試玩。M3 才接殼撿取、搶奪和 30 秒勝負。M4 記得處理第 3 輪審查兩項黃標。Mystery 的標記照常倒數 5 秒，列為【新設計】，寫明衝刺中或回程中再按大招無效。木牆補上碰撞框 y 範圍與推出順序，或採腳底框已離開木牆且能自由移動的驗收。M6 後先做獨立程式審查並修正，再 push 與開 PR 到 main，由 Linda 審查合併。

## 對打接續討論

- 賽制為三戰兩勝，100 HP、99 秒，HP 歸零、出界或時間到 HP 較少會輸。擊退隨剩餘 HP 降低而增加。兩張地圖是成功湖畔與宿舍頂樓。場內以角色招式對戰，補給箱在搶蝸牛殼。
- G 重攻擊以輕攻擊命中或受擊累積能量解鎖，使用後冷卻 6 秒。能量門檻、累積量、格擋時是否加能量和扣除方式待確認。H 隨角色設定各自冷卻，效果強的招式等更久，冷卻結束即可使用。
- 四人站地按住 S／↓ 可格擋正面。可用左右鍵原地轉向，承受 20% 傷害並抵銷擊退。Student 立書、Roachy 交叉前腳、Bob 橫握筆、Mystery 雙臂交叉。Roachy 的拉人和 Bob 由正面射來的筆箭可擋。
- **Student**：F 用書角短打，G 橫揮原文書打飛對手，H 朝前丟書。
- **Roachy**：G 把對手拉近再甩出去，H 拍翅短暫飛起，可在空中回場。F、飛行高度時間及 H 冷卻待定。
- **Bob**：遠距離角色。F 射筆，G 短暫拉弓後射重筆箭，H 短距離後撤閃步。0.20 秒前搖、後撤 90 px／6 秒是首版建議，待試玩。以現行 proposal 為準，Plan.md 的早期繞背方案是決策歷史。
- **Mystery**：proposal 現有 H 高速衝刺。F、G 仍待與 Linda 討論。
- proposal 仍為草稿。待 Linda 確認設計後，用 003 寫對打實作計畫、獨立審查並取得核准。組員 B 的織圍巾等內容由組員 B 負責。

## 編譯與截圖

Windows + MSYS2 UCRT64，工具路徑 `C:\msys64\ucrt64\bin`。在 Crown worktree 根目錄執行：

```powershell
mingw32-make run
mingw32-make DEBUG=1
.\build\debug\game.exe --screenshot crown 5 build/debug/crown_map.png --debug-draw --set view=map
```

M2 的 `map.png`、`spawn.png`、`stairs.png` 等截圖在 `build/debug/m2/`。本次交接也從 `build/debug/` 實際跑過 `.\game.exe --screenshot menu 30 build/debug/handoff_menu.png`，已查看截圖並確認選單背景、標題和按鈕素材正常。截圖檔放在忽略的 `build/`。
