# 素材來源（CREDITS）

> 每新增一個非自製素材，都要在這裡登記。About 頁面會引用此清單。
> 「待確認」項目請向來源確認後更新。素材總覽見 `README.md`。

| 檔案路徑（相對 `assets/`） | 作者／來源 | 授權 | 備註 |
|---|---|---|---|
| `images/characters/student|roachy|bob|mystery/`、`images/ui/portraits/` | 吳是悅（*King of the House* 原作繪者） | 2026-11-22 經繪者同意用於本專題，無其他限制 | 對打用補畫影格為本組自製，另行標註 |
| `images/characters/dorm_supervisor/`、`dog_1/`、`dog_2/` | 吳是悅（待確認） | 同上 | |
| `images/maps/rooftop/` | 吳是悅；部分圖塊為 AI 生成（待確認哪些） | 同上 | |
| `images/maps/campus/` | *King of the House* 組（待確認繪者／來源，可能為 AI 生成） | 同上 | |
| `images/ui/`（標題、按鈕、面板、文字圖、圖示）、`images/objects/`、`images/effects/` | 吳是悅／*King of the House* 組（待確認） | 同上 | `mainmenu_background.png`、`character_select_background.png` 可能為 AI 生成，待確認 |
| `images/effects/taunt_emotes.png` | Kenney（kenney.nl，Emotes Pack） | CC0 | |
| `audio/sfx/click_scifi.wav`、`punch.wav`、`dog_bark.wav`、`select.wav`、`taunt.wav` | Mixkit（mixkit.co）：依序為 sci-fi click 900、soft quick punch 2151、happy puppy barks 741、modern technology select 3124、cartoon voice laugh 343（與舊作原檔 md5 相同） | Mixkit Free License | `click_scifi.wav`、`punch.wav` 2026-12-08 由 24-bit 轉成 16-bit PCM（Allegro 才能載入），內容不變 |
| `audio/sfx/click.wav`、`footstep.wav`、`skill_boost.wav` | 舊作 `sfx_click`、`sfx_footstep`、`sfx_skill_boost`（來源待確認） | 待確認 | `skill_boost.wav` 2026-12-08 由 24-bit 轉成 16-bit PCM，內容不變 |
| `audio/bgm/*.ogg`（`fighting.ogg` 除外） | 待確認 | 待確認 | 由舊作 mp3 轉檔 |
| `images/characters/*/fight_*.png` | 本組以 GPT 圖像模型生成，參考吳是悅原圖（原作者同意），再後處理（鎖原圖色盤、去背、對齊） | 同吳是悅授權 | 對打動作影格；`fight_ult_*` 為大招起手影格（計畫 011）；011 依組員回饋重畫 guard/ult 與 Mystery light_1、skill_0，並對齊原作者像素格，Mystery 頭部直接沿用吳是悅原圖；Bob `fight_light_0..2` 改為用弓速射、`fight_guard_0` 改為只持弓擋開（試玩回饋重畫）；U2 補重攻擊新格 `fight_heavy_0、2、4`（原圖改名為 1、3、5）與強受擊 `fight_hit_1` |
| `images/maps/fighting/lakeside_bg.png`、`rooftop_bg.png` | 本組以 GPT 圖像模型生成，風格參考封面圖 | 本專題使用 | 對打背景 |
| `images/maps/fighting/tile_*.png` | 本組自製（Python 程式繪製像素圖塊） | 自製 | 對打地面、浮台、屋頂、吊籃 |
| `images/effects/fighting/hit_spark_*.png` | 本組自製（Python 程式繪製像素火花） | 自製 | 對打命中火花 |
| `images/effects/fighting/ultimate_*.png` | 本組以 GPT 圖像模型生成（美術構想與 prompt 由 GPT 6.3 Astra 協助），角色參考吳是悅原圖（原作者同意），品質參考對打背景與封面圖；後處理去背、縮放 | 同吳是悅授權 | 對打大招滿版插畫（計畫 011） |
| `images/effects/fighting/fx_*.png` | 本組以 GPT 圖像模型生成（設計與 prompt 由 GPT 6.3 Astra 協助、Astra 驗收），畫風參考吳是悅原圖（原作者同意）；後處理切格、去背 | 同吳是悅授權 | 角色專屬攻擊刀光、大招範圍預告、Bob 瞄準線（計畫 011） |
| `audio/sfx/fight_ultimate_oh.wav` | [OpenGameArt「OoOoOoOoOoOoOo」](https://opengameart.org/node/147407)，配音員 AuraVoice 錄製；本組降低音調、壓縮放大音量、淡出 | CC0 | 大招發動音效（計畫 011） |
| `audio/bgm/fighting.ogg` | "8-bit Battle Loop"，Wolfgang_（https://opengameart.org/content/8-bit-battle-loop） | CC0 | 對打 BGM，原檔轉存 |
| `audio/sfx/fight_hit_light.wav`、`fight_guard.wav` | "Punch"，qubodup（https://opengameart.org/content/punch） | CC0 | 由 `qubodupPunch01/02` 剪輯；格擋音另做升調與高通濾波 |
| `audio/sfx/fight_hit_heavy.wav`、`fight_ko.wav` | "37 hits/punches"，Independent.nu（https://opengameart.org/content/37-hitspunches） | CC0 | 由 `hit08`、`hit05` 剪輯；KO 音另做降調與回音 |
| `audio/sfx/fight_whoosh.wav`、`fight_jump.wav` | "Swishes Sound Pack"，artisticdude（https://opengameart.org/content/swishes-sound-pack） | CC0 | 由 `swish-7`、`swish-12` 轉檔；跳躍音另做升調 |
| `audio/sfx/fight_round.wav`、`fight_go.wav` | 本組自製（ffmpeg 正弦波合成） | 自製 | 回合開始／Fight 提示音 |
| `audio/bgm/story_daily.ogg`、`story_rival.ogg`、`story_villain.ogg`、`story_ending.ogg` | HoliznaCC0（[Free Music Archive](https://freemusicarchive.org/music/holiznacc0/)）：依序為 "April Showers"、"Walking Away"（[Public Domain Lofi](https://freemusicarchive.org/music/holiznacc0/public-domain-lofi/)；2026-12-21 組員 A 回饋原曲太悲傷而替換）、"Winter Blues"、"Spring At Last"（[Spring at last (LOFI TAPE)](https://freemusicarchive.org/music/holiznacc0/spring-at-last-lofi-tape)） | CC0（作者全部作品以 CC0 發布） | 故事模式劇情 BGM（計畫 012）；mp3 轉 ogg、音量對齊；`story_villain` 另做降調 0.84 倍＋低通 |
| `images/story/bg_*.png`、`cg_*.png` | 本組以 GPT 圖像模型生成（prompt 由 Claude 撰寫並驗收），畫風參考本專題對打背景；`cg_*` 的校長角色參考吳是悅原圖（原作者同意）；裁切成 16:9 後像素化（縮小、減色、最近鄰放大回 1280×720），`bg_room_normal` 由 `bg_room_luxury` 降彩度產生。校園場景以 Wikimedia Commons 的清華大學實景照片作為**地標外觀參考**（AI 依照片重新繪製，未直接使用照片）：北校門石柱 FireFeather、T Gordon Cheng；公告欄 T Gordon Cheng；大草坪 Ralffralff；工程一館、夜間圖書館 Tbatb；成功湖 Ralffralff、Yu tptw；旺宏館 Yu tptw；台積館 Yuriy kosygin（CC BY-SA 3.0）、lienyuan lee（CC BY 3.0）；其餘照片 CC BY-SA 4.0 | 同吳是悅授權 | 故事模式劇情背景與事件插畫（計畫 012） |
| `images/story/portrait_*.png` | 本組以 GPT 圖像模型生成（prompt 由 Claude 撰寫並驗收），以吳是悅原圖為參考（原作者同意）；後處理為「一張底圖＋嘴／眼差異貼片」對齊成 3×3 表情表 | 同吳是悅授權 | 故事模式五位角色立繪（計畫 012） |
| `images/characters/*/carry_*.png`、`dance_*.png` | 本組以 GPT 圖像模型生成（prompt 由 Claude 撰寫並驗收），以吳是悅原作 `walk_*` 圖為基準（原作者同意）；後處理鎖原圖色盤、去背、裁成和 `walk_*` 相同畫布並對齊腳底，蝸牛殼改為藍紫色，Mystery 頭部直接貼回吳是悅原圖 | 同吳是悅授權 | 搶蝸牛殼抱殼走路（4 方向 × 4 格）、對打結算勝方跳舞（4 格）（計畫 013） |
| `images/ui/frame_panel.png`、`frame_slot.png`、`slider_*.png`、`images/ui/fighting/*.png`、`images/effects/mystery_mark.png` | 本組以 GPT 圖像模型生成（prompt 由 Claude 撰寫並驗收），風格參考本專題紅色按鈕與吳是悅原作 UI；後處理切片、去背、挖空框內部、縮成原生像素尺寸 | 同吳是悅授權 | 像素風面板九宮格框、技能格框、音量拉桿、對打 HUD 血條／能量條／計時框／名牌、神秘人地上問號（計畫 013） |
| `images/maps/fighting/roof_left.png`、`roof_right.png`、`gondola.png`、`roof_water_tank.png`、`roof_laundry.png`、`roof_ac_rack.png`、`roof_antenna_deck.png`、`deco_railing.png`、`lake_ground.png`、`lake_pavilion.png`、`lake_dock.png`、`lake_boat.png`、`lake_willow.png`、`deco_reed.png`、`deco_lamp.png`、`deco_rock.png` | 本組以 GPT 圖像模型生成（prompt 由 Claude 撰寫並驗收），風格參考本組對打背景圖 `lakeside_bg.png`／`rooftop_bg.png`；湖畔涼亭另以 Wikimedia Commons 的成功湖涼亭實景照片作**外觀參考**（AI 重新繪製，未直接使用照片，照片出處見計畫 012 的校園場景那一列）；後處理去洋紅背景、切物件、縮成像素格（1 美術像素＝2 世界像素）、水塔與涼亭柱子刪掉可重複的中段、天線鐵塔多複製一節、樓身下緣補成漸暗色、右側樓用左側樓水平鏡像 | 本專題使用 | 對打地圖平台與裝飾（宿舍頂樓兩棟樓、吊籃、水塔、晾衣架、壁掛冷氣機架、天線鐵塔；成功湖畔湖心島、涼亭、木棧板、小船、整棵柳樹、路燈、蘆葦、石頭）（計畫 013 M6）；`tile_*.png` 保留作缺檔時的退回畫法 |
| `audio/sfx/story_blip_*.wav` | 本組自製（ffmpeg 方波合成，5 種音高） | 自製 | 劇情打字音（計畫 012） |
| `fonts/cubic_11.ttf` | 俐方體 11 號（Cubic 11） | SIL Open Font License 1.1 | |
| `fonts/manaspace.ttf` | Manaspace，codeman38 | 免費字型（待確認授權文字） | |
| `images/maps/supply_game/courtyard.png`、`images/objects/supply_game/supplies.png` | 本專題原創程式繪製像素圖 | 自製 | 第三關宿舍庭院與十二種物資圖示 |
| `audio/bgm/supply_courtyard.wav`、`audio/sfx/supply_*.wav` | 本專題原創合成旋律及音效 | 自製 | 第三關循環背景、派遣、召回、交付、種子及刷新 |
| `images/ui/lobby/snail_scramble.png`、`images/ui/lobby/shell_showdown.png`、`images/ui/lobby/dorm_supply_showdown.png` | 本專案三款遊戲實機畫布截圖，2026-12-21 | 沿用本表所列原素材授權 | 自由模式大廳縮圖，1280×720 等比縮至 640×360 |
