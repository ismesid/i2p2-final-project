# CLAUDE.md — Claude 輔助偏好

@AGENTS.md

> 上面匯入的 `AGENTS.md` 是兩位組員共用的規定（隊友使用 GPT Codex，也讀同一份）。本檔只記錄**我（組員 A）希望 Claude 如何協助我**。

## 每個 session 開始
1. 讀 `HANDOFF.md`（上一個 session 最後的對話脈絡）。
2. 讀 `Plan.md`（專案計畫與進度）。
3. 需要查規則時讀 `docs/rules/project_rule.md`（原始 PDF 的中文字型無法抽文字，若要看原檔需用 PyMuPDF 轉圖片）。

## 文件維護規則
- **`Plan.md`** 與 **`docs/proposal/proposal.md`**：用途與更新時機依 `AGENTS.md`「proposal.md 與 Plan.md 的差別」。討論一有結論就主動更新，不用等我提醒；改到 proposal 的功能時兩份一起改。12/7 繳交後要改 proposal，先提醒我寫信問助教。
- **`HANDOFF.md`**：平常**不更新**。由 Claude 判斷 session 太長、需要切換時，整理**最近約 20 則對話的重點**（正在做什麼、做到哪、卡在哪、下一步），讓下一個 session 無縫接軌，並提醒我開新 session。
- **`CLAUDE.md`**（本檔）：只放我對 Claude 的偏好。
- **`AGENTS.md`**：共同規定；修改前要提醒我，因為會影響隊友的 AI。

## Claude 在工作流程中的做法
- 寫完計畫後，**開一個獨立子代理審查**：只給它計畫檔路徑和 `docs/templates/review_template.md`，不給討論脈絡，要求它依範本輸出判定與分級意見；結果貼到計畫檔的「審查紀錄」。
- 改到共用模組或組員 B 的模組時，提醒我把計畫交給隊友的 Codex 做交叉審查，不要只用子代理。
- 修改後再開**新的**子代理重新審查；3 輪未過就停下來問我。
- AI 審查通過後，請我核准，我說核准才開始寫 code。

## 協助偏好
- 用繁體中文。
- 以「教 + 協作」為主：解釋設計理由，讓我 Demo 時講得出每段程式碼。
- 給建議時直接給推薦方案，不要列一堆選項。
- 需要我決定的事情，集中列在回覆最後。
