# 搶蝸牛殼（Crown）詳細設計

> 負責：組員 A。對外承諾見 `docs/proposal/proposal.md` §6；本檔放更細的設計與舊作參考。

## 舊作參考
組員 A 先前用 Cocos Creator（TypeScript）做過俯視角版本「**King of the House**」，本地副本在 `reference/crown-cocos/`（dev 分支，已 gitignore）。
**邏輯參考後用 Allegro + C++ 重寫**（不直接複製程式碼；**助教已確認可以**，2026-11-22）；素材可沿用（**繪者已同意，無其他限制**，2026-11-22；需在 `assets/CREDITS.md` 標註）。

舊版主題與素材：
- 故事：缺經費蓋宿舍的學校，有個「保證抽到宿舍的魔幻蝸牛殼」，持有越久越能脫離非洲人命運 → 搶蝸牛殼成為歐洲王。
- 角色（像素風、4 方向行走圖，94×169）：Student、Roachy（蟑螂角色）、Bob、Mystery。
- 地圖：清大風格屋頂（紅磚牆、女兒牆、樓梯間、建設園區看板），Tiled `.tmx`。
- 角色圖實際存放在舊名稱資料夾（含大招影格）：`image/Conan` = Student、`Angel` = Roachy、`Heiji` = Bob、`Kid` = Mystery；複製進本專案時改名為 `student/`、`roachy/`、`bob/`、`mystery/`。`character1/2` 只是部分副本。`Kazuha` 為真正的舊角色，**不使用**。

舊版玩法重點：
- 持冠累積 30 秒獲勝；碰到持冠者即搶走，被搶者暈眩 3 秒，搶奪冷卻 3.5 秒。
- 每角色有「加速」（共通）+「大招」（各自不同）：Student 放木牆擋人並暈眩 / Roachy 範圍吸人暈眩 / Bob 隱形+短距瞬移 / Mystery 衝刺後返回原點。
- 會移動的「狗」碰到後掉道具；道具 6 種：敵人視野縮小、自己加速、自己減速、自己暈眩、持冠秒數 +5、瞬移到對手身上。
- 遊走 NPC 碰到會暈眩；地圖有高低差（跳下會掉冠）；小地圖、畫面外指示器、鏡頭跟隨。
