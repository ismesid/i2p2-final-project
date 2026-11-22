# AGENTS.md — 共同規定（給所有 AI 助手：Claude Code、GPT Codex…）

> 本專案由兩位組員共同開發，各自使用不同 AI 助手。**所有 AI 都必須遵守本檔。**
> 開始工作前請依序閱讀：本檔 → `docs/rules/project_rule.md`（課程規則全文）→ `Plan.md`（專案計畫與分工）。

## 專案
- 清大 I2P2（HT Chen 班，2026）期末專題：**雙人同機小遊戲合集**，使用 **Allegro 5 + C++**。
- 兩人一組。Demo：2026/12/22 或 12/24 晚上。

## 硬性規則（違反可能整組 0 分）
1. **只能用 Allegro 5 與 C++**；原始碼只能是 `.cpp / .cc / .h / .hpp`。
   - 不要引入其他遊戲引擎、腳本語言、或第三方函式庫（網路、JSON、Firebase、Photon…）。若真的需要，先停下來告訴組員，由組員寫信問助教。
2. **必須使用 OOP**：類別、封裝、繼承、多型要清楚可見。
3. **嚴禁抄襲**：不可複製網路上/往年/其他班的遊戲或模板程式碼。
   - 課堂模板是塔防遊戲 → **不要參考或沿用塔防模板的架構與程式碼**，成品與模板相似會直接 0 分。
4. 遊戲須為一整份連續且獨立的遊戲（合集形式 OK，但必須是同一個程式）。
5. 題材避免種族、政治等敏感議題。
6. 素材（圖片/音樂/字型）需記錄來源於 `assets/CREDITS.md`。
7. **Demo 時組員要證明是自己寫的** → 見下方協助原則。

## AI 協助原則
- 這是學生作業。產出的程式碼必須**簡單、易讀、組員能完整解釋**。避免艱深的 template metaprogramming、巨集魔法、過度抽象。
- 寫程式時順便說明「為什麼這樣設計」，讓組員能在 Demo 時回答助教。
- 遵守 `Plan.md` 的架構與分工；不要擅自改動另一位組員負責的模組，需要改共用介面時先提出。
- 新功能若會偏離 proposal（`docs/proposal/proposal.md`），先提醒組員：Demo 時會比對 proposal，做太少或做差太多都會扣分。
- 以繁體中文溝通。

## 工作流程（必須遵守，完整說明見 `docs/workflow.md`）
**計畫審查通過且組員核准之前，不准寫功能程式碼。**
1. 組員與 AI 討論需求。
2. AI 依 `docs/templates/plan_template.md` 寫計畫到 `docs/plans/NNN-名稱.md`。
3. **獨立 AI** 依 `docs/templates/review_template.md` 審查（不能是寫計畫的同一個對話；改到共用模組或對方模組時，必須由另一位組員的 AI 交叉審查）。
4. 依意見修改 → 重新審查，直到 `通過`（最多 3 輪，超過由組員決定）。
5. **組員本人核准**後才開始寫 code；實作不可超出計畫範圍。
6. 寫完由獨立 AI 做程式審查，再合併。
- 輕量流程：調數值、改文件、換素材、單檔 <30 行且不改介面的小修，可直接做。

## 資料夾規則
```
final_project/
├─ AGENTS.md  CLAUDE.md  Plan.md  HANDOFF.md  README.md  Makefile  .gitignore
├─ docs/
│  ├─ rules/        課程規則（project_rule.md、原始 PDF）— 不修改
│  ├─ proposal/     proposal.md 與繳交的 PDF
│  ├─ plans/        功能計畫 + 審查紀錄（NNN-name.md）
│  ├─ design/       遊戲設計細節（fighting.md、crown.md、knitting.md…）
│  ├─ templates/    計畫與審查範本
│  └─ workflow.md   AI 工作流程
├─ src/
│  ├─ main.cpp
│  ├─ core/         Game、SceneManager、InputManager、ResourceManager、AudioManager、SaveManager
│  ├─ scenes/       共用場景：MainMenu、Lobby、Story、CharacterSelect、Result、Settings…
│  ├─ entities/     共用遊戲物件：GameObject、Character、Item…
│  ├─ ui/           共用 UI 元件：Button、DialogBox、HUD 元件…
│  ├─ games/
│  │  ├─ fighting/  對打專用（組員 A）
│  │  ├─ crown/     搶蝸牛殼專用（組員 A）
│  │  └─ knitting/  織圍巾專用（組員 B）
│  └─ utils/        小工具（數學、計時器…）
├─ assets/
│  ├─ images/{characters/<角色>/, maps/, ui/, effects/, story/}
│  ├─ audio/{bgm/, sfx/}
│  ├─ fonts/
│  ├─ data/         地圖資料、劇情文字、設定預設值
│  └─ CREDITS.md    素材來源登記（必填）
├─ save/            執行時產生的存檔（不進 git）
├─ build/           編譯產物（不進 git）
└─ reference/       舊作參考（不進 git，只讀不複製）
```
- **放置原則**：只有一款小遊戲用到 → `src/games/<遊戲>/`；兩款以上共用 → `src/core|entities|ui/`。不確定就先放小遊戲資料夾，之後需要共用時再走計畫流程搬移。
- **檔案命名**：
  - C++：一個類別一組檔案，檔名 = 類別名（PascalCase），`.h` 與 `.cpp` 放同一資料夾，例：`src/entities/Character.h`、`Character.cpp`。
  - 素材：全小寫英文 + 底線（snake_case），**不可有空白或中文**（避免 Allegro 路徑問題），例：`assets/images/characters/student/walk_left_0.png`。
  - 文件：小寫英文 + 連字號，例：`docs/plans/002-fighting-core.md`。
- **程式風格**：類別 PascalCase、函式與變數 camelCase、成員變數不加前綴、常數 `UPPER_SNAKE_CASE`；標頭用 `#pragma once`；不使用 `using namespace std;` 於標頭檔。
- 根目錄只放上面列出的檔案，其他一律放進子資料夾。

## 開發環境（兩位組員必須一致）
- Windows + VS Code + **MSYS2 UCRT64**（g++ 16.x、Allegro 5.2.11）。
- 安裝步驟：
  1. `winget install --id MSYS2.MSYS2 -e`
  2. 開 MSYS2 終端機執行 `pacman -Syu`（可能需要執行兩次）
  3. `pacman -S --needed mingw-w64-ucrt-x86_64-toolchain mingw-w64-ucrt-x86_64-allegro mingw-w64-ucrt-x86_64-pkgconf mingw-w64-ucrt-x86_64-make mingw-w64-ucrt-x86_64-gdb`
  4. 把 `C:\msys64\ucrt64\bin` 加到使用者 PATH，重開 VS Code。
- 編譯方式：`mingw32-make`（Makefile 待建立，見 `Plan.md`）。
- C++ 標準：C++17。

## 文件分工
| 檔案 | 用途 | 誰維護 |
|---|---|---|
| `AGENTS.md` | 共同規定（本檔） | 兩人共同 |
| `docs/rules/project_rule.md` | 課程規則全文 | 不改 |
| `docs/proposal/proposal.md` | Proposal（承諾給助教的功能） | 兩人共同 |
| `docs/workflow.md` | AI 工作流程完整說明 | 兩人共同 |
| `docs/plans/` | 各功能的計畫與審查紀錄 | 撰寫者 |
| `Plan.md` | 專案總覽、分工、進度、決策紀錄、計畫清單 | 兩人共同 |
| `assets/CREDITS.md` | 素材來源 | 新增素材者 |
| `CLAUDE.md` | Claude 專屬偏好（匯入本檔） | 組員 A |
| `HANDOFF.md` | Claude 切換 session 時的交接 | 組員 A |
