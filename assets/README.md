# 素材總覽（assets/）

> 素材來源與授權見 `CREDITS.md`。新增素材請依 `AGENTS.md` 命名規則（小寫英文 + 底線，無空白／中文），並登記 CREDITS。
> 2026-11-22 自《King of the House》（林芷瀅舊作）匯入「實際有被使用」的素材；舊作中唯一未匯入的「有使用」素材是 `about.0.1.png`（怪盜基德同人頭像，柯南版權角色）；舊作未使用的檔案也沒有匯入。

## images/characters/
| 資料夾 | 內容 | 檔名規則 |
|---|---|---|
| `student/` `roachy/` `bob/` `mystery/` | 4 位可操作角色，俯視角行走圖（94×169） | `walk_<方向>_<影格>.png`、大招時：`ult_<方向>_<影格>.png`；方向 = `up`/`down`/`left`/`right`，影格 0–3（8 FPS 循環） |
| `dorm_supervisor/` | 舍監 NPC | `walk_<方向>_<影格>.png` |
| `dog_1/` `dog_2/` | 兩隻流浪狗 | `run_<影格>.png`（0–4） |

> 對打（橫向）需要的待機／跳躍／攻擊／受擊／防禦影格尚未繪製，之後補在同資料夾，例：`fight_attack_light_0.png`。

## images/ui/
| 檔案 | 用途 |
|---|---|
| `title_king_of_the_house.png` | 封面標題 |
| `mainmenu_background.png` | 主選單背景（蝸牛殼小屋夕陽） |
| `select_mode_title.png` | 「SELECT MODE」標題字 |
| `character_select_background.png` | 角色選擇背景 |
| `panel_settings.png`、`text_box.png` | 面板、對話框底 |
| `button_red*.png`、`button_white*.png`、`button_old*.png` | 三種按鈕（一般／hover／pressed） |
| `arrow_decor.png` | 選擇箭頭 |
| `text_menu*.png`、`text_exit*.png`、`text_victory.png`、`text_defeat.png`、`text_login.png` | 文字圖 |
| `portraits/<角色>.png`、`portraits/<角色>_selected.png` | 角色頭像（選角、HUD） |
| `icons/effect_*.png` | 狀態效果圖示：blind（視野縮小）、dizzy（暈眩）、slow、speed_up、teleport、time_plus |
| `icons/skill_*.png` | 4 角色大招圖示 |

## images/objects/
`snail_shell.png`（蝸牛殼）、`wooden_wall.png`（Student 木牆）、`puddle.png`（水窪）、`item_box.png`（道具箱）、`flag.png`

## images/effects/
腳印（`player_footprint`、`dog_footprint`）、`stunned_particle`、`splash_particle`、`leaf_particles`、`taunt_emotes.png`（嘲諷表情 sprite sheet）

## images/maps/
| 資料夾 | 內容 |
|---|---|
| `rooftop/` | 清大宿舍屋頂：`rooftop_full.png`（整張 2048×1152 已拼好的地圖）、各圖塊（牆、女兒牆、地板、陰影、樓梯）、`tileset_sheet_reference.png`（圖塊總表，參考用） |
| `campus/` | 舊作戶外校園地圖素材（草地背景 4096×2304、湖、橋、大禮堂、樹、石頭、柵欄、`house.png` 小屋…），可給對打「成功湖畔」或大廳使用 |

## audio/
> BGM 一律用 `.ogg`（MSYS2 的 Allegro 不支援 mp3）。舊作 mp3 已用 ffmpeg 轉成 ogg（品質 q4）。
| 檔案 | 用途 |
|---|---|
| `bgm/menu_1.ogg`、`bgm/menu_2.ogg` | 選單／大廳 |
| `bgm/crown_game.ogg` | 搶蝸牛殼遊戲中 |
| `bgm/game_over.ogg` | 結算 |
| `sfx/click.wav`、`click_scifi.wav`、`select.wav` | UI |
| `sfx/footstep.wav`、`skill_boost.wav`、`punch.wav`、`dog_bark.wav`、`taunt.wav` | 遊戲音效 |

## fonts/
`cubic_11.ttf`（俐方體 11 號，中文像素字型）、`manaspace.ttf`（英數像素字型）

`noto_sans_tc_fallback.ttf`（Noto Sans TC Regular 的「瀅」字子集，已校正垂直位置以配合 Cubic 11）。授權為 SIL Open Font License 1.1，完整授權收錄於 [noto_sans_tc_ofl.txt](fonts/noto_sans_tc_ofl.txt)。[Google Fonts 字型來源](https://github.com/google/fonts/tree/main/ofl/notosanstc)
