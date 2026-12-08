# 蝸牛殼保衛戰（對打）詳細設計

> 負責：組員 A。對外承諾以**已繳交的** `docs/proposal/proposal.md` §4 為準；本檔放數值與實作細節，數值可在測試後微調（走輕量流程 `tune/`）。
> 計畫 003（對打核心＝F1＋F2）與計畫 006（角色差異＝F3）以本檔為依據。§9 的手感設計參考資料見 §10。

## 1. 回合與勝負
| 項目 | 數值 |
|---|---|
| 賽制 | 三戰兩勝 |
| 每回合 HP | 100 |
| 回合時間 | 99 秒（F1 試玩後再決定是否縮短） |
| 回合開始 | 「Round N → Fight!」倒數 2 秒，期間不能操作 |
| 回合結束 | 顯示勝者 1.5 秒後進下一回合；兩勝後進 `ResultScene` |
| 能量 | 每回合開始歸零 |

輸掉回合的條件（先發生者為準）：
1. HP 歸零（KO）
2. **場外**：角色中心超出地圖的出局邊界（左右或下方）
3. 時間到時 HP 較少（HP 相同 → 加賽 30 秒，再相同算平手各不加分）

- 最多打 5 回合；5 回合後仍無人 2 勝 → 整場平手（`Outcome::Draw`）。
- 故事模式：第一關搶到蝸牛殼的人是「守護者」（開場站右側），另一人是「挑戰者」。勝負只影響劇情台詞，不影響後續關卡。（守護者站位於 F3 實作）

## 2. 移動
| 項目 | 數值 |
|---|---|
| 走路速度 | 300 px/s |
| 跳躍初速 | 850 px/s（一段跳約 180 px；F1 試玩後由 750 調高） |
| 重力（上升） | 2000 px/s² |
| 重力（下落） | 上升的 1.5 倍（3000 px/s²），讓跳躍不飄 |
| 最大下落速度 | 1200 px/s |
| 空中可再跳 | 1 次（二段跳） |
| 可變跳躍高度 | 上升中放開跳躍鍵 → 上升速度 ×0.5 |
| 土狼時間 | 離開平台邊緣後 0.1 s 內仍可地面跳 |
| 跳躍緩衝 | 落地前 0.1 s 內按跳，落地即跳 |
| 下穿平台 | 站在可下穿平台上同時按 下 + 跳（優先於格擋） |
| 推擠 | 兩人身體不能重疊，重疊時各退一半；**站在平台上的人不會被推出平台邊緣**（只能靠攻擊擊退打下去） |

## 3. 招式

> 依 proposal：重攻擊需**能量集滿**才能用；H 技能各有冷卻。

各角色招式（proposal §4）：

| 角色 | 輕攻擊（F） | 重攻擊（G） | 技能（H） |
|---|---|---|---|
| Student | 用書角往前短打 | 橫揮原文書把對手打飛 | 朝前丟出原文書（飛行道具） |
| Roachy | 前腳快速連拍 | 把對手拉近再甩出去 | 拍翅短暫起飛，可在空中飛回平台 |
| Bob（射手） | 像射箭一樣朝前射出筆 | 短暫拉弓（0.20 s）後射出重筆箭，擊退強 | 往後閃步，拉開距離 |
| Mystery | 快速出拳 | 蓄力重拳把對手打飛 | 高速衝刺攻擊 |

> 計畫 003（F1＋F2）四角色先共用「近戰輕攻擊／近戰重攻擊」；Bob 射筆、Roachy 拉人與四個技能在計畫 006（F3）實作。

計畫 006 的角色專屬數值：

| 角色 | 輕攻擊 | 重攻擊 |
|---|---|---|
| Student | 共用輕攻擊 | 判定寬 70、擊退 450 |
| Roachy | 傷害 4、前搖 0.06 s | 拉人：判定寬 220，未被格擋時拉到身前再甩出，傷害 12、擊退 420 |
| Bob | 射筆：速度 900、傷害 4、擊退 100，場上最多 1 支 | 拉弓 0.20 s 射重筆箭：速度 1100、傷害 12、擊退 480 |
| Mystery | 共用輕攻擊 | 蓄力重拳：前搖 0.28 s、傷害 14、擊退 500 |

- 飛行道具命中加能量 +10（近戰輕攻擊 +20）；被格擋時攻擊方不被推開、飛行道具消失。

| 招式 | 按鍵（P1／P2） | 前搖 | 判定持續 | 後搖 | 傷害 | 基礎擊退 | 發動條件與能量 |
|---|---|---|---|---|---|---|---|
| 輕攻擊 | F ／ , | 0.08 s | 0.10 s | 0.15 s | 5 | 150 | 隨時；命中 +20 能量 |
| 重攻擊 | G ／ . | 0.20 s | 0.15 s | 0.35 s | 12 | 500（F2 自測由 400 調高） | 能量 100 且冷卻結束；發動時能量歸零、冷卻 6 s |
| 技能 | H ／ / | 依角色 | — | — | 依角色 | 依角色 | 冷卻結束即可使用（F3） |
| 格擋 | 按住 S ／ ↓ | — | — | — | 受到傷害 ×0.2，不受擊退 | — | 擋下 +5 能量 |

- **能量**：上限 100。輕攻擊命中 +20（5 下集滿）；被擊中（未格擋）+10；格擋擋下 +5。「被打加能量」是落後方的逆轉機制，抵銷「HP 低更容易被打飛」。
- **受擊硬直**：輕 0.2 s、重 0.4 s，期間不能行動。
- 出招速度（前搖／後搖）待 F3 動畫完成後再依畫面效果調整。
- **擊退公式**：`實際擊退 = 基礎擊退 × (1 + (100 − 目前HP) / 100)`
  → HP 滿時 ×1，HP 剩 0 附近時接近 ×2；擊退方向為攻擊者面向 + 往上 30°。（＝平台格鬥常見「基礎擊退＋隨傷害成長」的簡化版）
- 無限連打檢查：輕攻擊全長約 20 格（60 FPS）、受擊硬直約 12 格＋命中推開 → 無法無限連打，不需要連段衰減系統。

**格擋動作與判定**

- Student 把原文書直立在胸前，Roachy 縮身交叉前腳，Bob 把筆橫在身前，Mystery 抬起前臂護身。
- 站在地面按住防禦才會格擋；格擋中不能移動、不能出招，可以用左右鍵原地轉向。
- 四人共用**正面**格擋判定：攻擊來自背後 → 照常受傷與擊退。
- 成功格擋承受 20% 傷害並抵銷擊退；防守方格擋硬直 0.1 s（重攻擊 0.15 s），攻擊方被往後推開 60 px。
- Roachy 重攻擊的拉人與 Bob 從正面射來的筆箭都可以格擋。

## 4. 角色技能（使用後冷卻，計畫 006）
| 角色 | 技能 | 效果 | 冷卻 |
|---|---|---|---|
| Student | 丟原文書 | 發射水平飛行道具，速度 700 px/s，命中 15 傷害、擊退 300；撞牆或飛出畫面消失 | 4 s |
| Roachy | 拍翅起飛 | 以 450 px/s 向上飛 0.6 s，可在空中使用以回到平台；每次滯空限用 1 次 | 5 s |
| Bob | 後撤閃步 | 0.15 s 內向面向的反方向移動 200 px，用於拉開近身距離 | 3 s |
| Mystery | 突進 | 向前衝刺 300 px（0.25 s），路徑上命中 15 傷害、擊退 500 | 6 s |

## 5. 地圖
| 地圖 | 地形 | 出局邊界 |
|---|---|---|
| 成功湖畔 | 地面寬 900 px（畫面置中）；上方 3 個可下穿浮空平台（左、中高、右）；背景為湖 | 地面兩側掉進湖裡（下方邊界）、左右超出畫面 100 px |
| 宿舍頂樓 | 左低右高兩層屋頂，中間一個左右移動的平台（速度 100 px/s，畫成外牆清潔吊籃）；圖塊新畫（搶蝸牛殼的屋頂圖塊是俯視角，不能用於側視） | 掉出屋頂（下方邊界）、左右超出畫面 100 px |

- 計畫 003 只做成功湖畔（故事／自由模式都用它）；宿舍頂樓與「自由模式選地圖」在計畫 006。之後故事模式固定「宿舍頂樓」（接續第一關屋頂劇情）。
- **出局邊界要看得出來**：平台邊緣畫紅色警示斜線；角色被打出畫面外時，在畫面邊緣顯示指向角色的箭頭。

## 6. HUD
- 上方左右：P1／P2 頭像、HP 條（白色殘影漸減）、重攻擊能量條（集滿時閃爍）、回合勝場圓點。
- 上方中央：回合倒數秒數。
- 角色頭上：P1／P2 標籤，P1、P2 用固定顏色區分（色塊階段辨識用）。

## 7. 排行榜
- 各角色累積勝場數（自由模式與故事模式都計入）。

## 8. 美術需求（沿用素材 + 自行補畫）
- 4 角色：既有左右行走圖可用；需補畫 **待機、跳躍、輕攻擊、重攻擊、受擊、防禦、技能** 影格（以原圖為參考請 GPT 圖像模型生成 → 縮回原圖尺寸、鎖定原圖色盤、洋紅背景去成透明；原作者已同意；登記 `assets/CREDITS.md` 標註 AI 生成）。同角色影格補成相同畫布寬度、身體中心在正中央；畫面上依角色縮放到約 95 px 高，四人共用受擊框 50×90（細節見計畫 007）。
- 開發期間先用色塊 + 「P1／P2」文字代替（半成品影片可接受）。
- 特效：命中火花、原文書、Roachy 拍翅、Bob 筆箭與後撤殘影、Mystery 衝刺殘影。
- 背景要有趣但不能搶角色的焦點（低彩度）。

## 9. 手感設計（打擊感與操作）
> 依 §10 參考資料整理。研究指出「命中停頓、音效、鏡頭控制」對打擊感影響最大。

| # | 項目 | 數值 | 里程碑 |
|---|---|---|---|
| 1 | 命中停頓（hitstop） | 命中時凍結**兩個角色**：輕 0.05 s、重 0.12 s（計時器與 HUD 照常） | F1 |
| 2 | 受擊閃白 | 被打方閃白 0.1 s | F1 |
| 3 | 土狼時間、跳躍緩衝 | 各 0.1 s（見 §2） | F1 |
| 4 | 可變跳躍高度 | 放開跳躍鍵 → 上升速度 ×0.5 | F1 |
| 5 | 攻擊輸入緩衝 | 不能動時按的攻擊鍵保留 0.1 s，可動時立即出招（只記最後一個） | F1 |
| 6 | 下落重力加大 | 上升重力 ×1.5 | F1 |
| 7 | 畫面震動 | 只在重攻擊命中與 KO：0.15 s、幅度 6 px | F2 |
| 8 | 格擋硬直與推開 | 見 §3 格擋 | F2 |
| 9 | 場外警示 | 見 §5 | F2 |
| 10 | KO 慢動作 | 致命一擊後 0.3 倍速 0.5 s | F2 |
| 11 | 重攻擊前搖 | 0.20 s（原 0.30 s） | F2 |
| 12 | 能量規則 | 見 §3、每回合歸零 | F2 |

不採用（太複雜、Demo 難解釋）：連段硬直遞減、受擊方向修正（DI）、完美格擋（parry）、照搬大型格鬥遊戲的完整擊退公式。音效於 F3 素材齊全後加入。

## 10. 參考資料（2026-12-08 查詢；多為社群 wiki／開發者文章，數字只當調整起點）
- 擊退與受擊：[SmashWiki: Knockback](https://www.ssbwiki.com/KB)、[SmashWiki: Hitstun](https://www.ssbwiki.com/Hitstun)、[SmashWiki: Shieldstun](https://ssbwiki.com/Shieldstun)
- 招式時間：[Capcom SF Seminar: Frame data](https://game.capcom.com/cfn/sfv/column/131432?lang=en)、[Dashfight: Frame Data](https://dashfight.com/news/fighting-games-essentials-frame-data-3156)
- 打擊感：[What Features Influence Impact Feel?（論文）](https://arxiv.org/pdf/2011.09201)、[Game feel primer: hit stop, flash, shake, sound](https://uhiyama-lab.com/en/notes/unity/unity-game-feel-hit-feedback/)、[Mega Cat Juice Guide](https://megacatstudios.com/blogs/game-development/mega-cat-developer-juice-guide-v1-0-08-23-17)
- 跳躍手感：[Flynn: Advanced Jump Mechanics](https://gamemaker.io/fr/blog/flynn-advanced-jump-mechanics)、[Coyote time & jump buffer](https://devforum.roblox.com/t/coyote-time-and-jump-buffer-for-platformer-games/2809273)、[Jump Module doc](https://the-code-cm.gitbook.io/pro-2d-controller-doc/core-module/jump-module)
- 輸入緩衝：[SmashWiki: Buffer](https://www.ssbwiki.com/Buffer)、[Input Buffer (WPI)](https://dgmiwiki.wpi.edu/mechanic/input_buffer)
- 無限連打：[Kotaku: MvC Infinite combo prevention](https://kotaku.com/marvel-vs-capcom-infinite-aims-to-prevent-endless-comb-1796484790)
- 回合與逆轉：[Giant Bomb: Comeback Mechanic](https://giantbomb.com/wiki/Concepts/Comeback_Mechanic)、[SuperCombo: game clocks](https://archive.supercombo.gg/t/marvel-time-and-other-non-standard-game-clocks/157724)
- 同機可讀性：[Making couch games](https://blackshellmedia.com/2016/04/04/understanding-competition-making-couch-games/)、[Fighting game readability](https://moldy-skull-games.itch.io/zeitgeist/devlog/577786/3-fighting-game-readability-and-you)、[ring-out 邊界回饋](https://itch.io/post/560154)
