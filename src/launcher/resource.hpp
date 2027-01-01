#pragma once

// The BF3 VR launcher's resources (docs/LAUNCHER.md). Plain #defines: the resource compiler reads this too.
// As BF4-VR's launcher: control IDs 1100-1399 belong to a page (11xx Campaign, 12xx Together, 13xx Settings, 14xx Host, 15xx Weapons, 16xx the Host page's Advanced, 17xx Setup), the rest always shown; a caption's
// style is its tens digit (x4x heading, x5x label, x7x hint, x8x warning).
#define IDD_MAIN 100
#define IDI_APP 101        // art/launcher.ico: the exe's, the window's and the tray's icon (16 to 256 px, the owner's art)
#define IDR_WALLPAPER 102  // art/wallpaper.jpg: behind the pages (theme::draw_wallpaper), the owner's art

#define IDC_TAB_CAMPAIGN 1001
#define IDC_TAB_TOGETHER 1002
#define IDC_TAB_SETTINGS 1003
#define IDC_MINIMIZE 1004
#define IDC_MESSAGE 1005
#define IDC_TAB_HOST 1006
#define IDC_TAB_READY 1008

#define IDC_C_HEADING 1140
#define IDC_C_MOD_LABEL 1150
#define IDC_C_RUNTIME_LABEL 1151
#define IDC_C_GAME_LABEL 1152
#define IDC_C_MOD 1110
#define IDC_C_RUNTIME 1111
#define IDC_C_GAME 1112
#define IDC_C_START 1113
#define IDC_C_LOG 1114

#define IDC_T_SEL_LABEL 1252
#define IDC_T_LIST 1210
#define IDC_T_LINK 1211
#define IDC_T_ADD 1212
#define IDC_T_DIR 1213
#define IDC_T_SEL 1214
#define IDC_T_JOIN 1215
#define IDC_T_REFRESH 1216
#define IDC_T_REMOVE 1217
#define IDC_T_SEARCH 1218
#define IDC_T_VRONLY 1219

#define IDC_S_NAME 1340      // the picked setting's name (heading)
#define IDC_S_KEY 1350       // its [section] key
#define IDC_S_VALUE_LABEL 1351
#define IDC_S_NOTE 1370      // what it does
#define IDC_S_STATE 1371     // where its value comes from
#define IDC_S_LIST 1310
#define IDC_S_SAVE 1311
#define IDC_S_INI 1312
#define IDC_S_FOLDER 1313
#define IDC_S_REPORT 1314
#define IDC_S_VALUE 1315
#define IDC_S_DOWN 1316
#define IDC_S_UP 1317
#define IDC_S_TOGGLE 1318
#define IDC_S_DEFAULT 1319
#define IDC_S_UNDO 1320

#define IDC_W_LIST 1510      // every gun and how it reloads (src/gunstatus.h)
#define IDC_W_COUNT 1511     // how many of them by hand
#define IDC_W_HOW 1512       // a reload by hand, step by step
#define IDC_W_HEADING 1540
#define IDC_W_HOW_LABEL 1550

#define IDC_H_HEADING 1440
#define IDC_H_SIDE_HEADING 1441
#define IDC_H_PLAY_HEADING 1442
#define IDC_H_STATE_LABEL 1450
#define IDC_H_GAME_LABEL 1451
#define IDC_H_SAFE_LABEL 1452
#define IDC_H_DIR_LABEL 1453
#define IDC_H_STATE 1410
#define IDC_H_GAME 1411
#define IDC_H_SAFE 1412
#define IDC_H_DIR 1413
#define IDC_H_START 1415
#define IDC_H_ROUND 1416
#define IDC_H_INVITE 1417
#define IDC_H_STOP 1418
#define IDC_H_FOLDER 1419
#define IDC_H_BOTS 1420
#define IDC_H_MAP 1421
#define IDC_H_MODE 1422
#define IDC_H_TICKETS 1423
#define IDC_H_COUNT 1424
#define IDC_H_ADVANCED 1425
#define IDC_H_PASSON 1426
#define IDC_H_PASS 1427
#define IDC_H_SETPASS 1428
#define IDC_H_RANDOM 1429
#define IDC_H_RULES 1430
#define IDC_L_BACK 1810      // (Game rules': its list and editor are the Settings page's)
#define IDC_A_HEADING 1640
#define IDC_A_SIDE_HEADING 1641
#define IDC_A_FOLDER_LABEL 1651
#define IDC_A_PORTS_LABEL 1652
#define IDC_A_GAME_LABEL 1653
#define IDC_A_VU_LABEL 1654
#define IDC_A_ADMIN_LABEL 1655
#define IDC_A_HINT 1670
#define IDC_A_FOLDER 1613
#define IDC_A_BROWSE 1614
#define IDC_A_GAMEPORT 1615
#define IDC_A_VUPORT 1616
#define IDC_A_ADMINPORT 1617
#define IDC_A_SETPORTS 1618
#define IDC_A_USUAL 1619
#define IDC_A_BACK 1620

// Setup (src/launcher/ready.h): five rows, each its label, what it says and its button, in ready::Item's order.
#define IDC_R_SAYS 1710      // to 1714
#define IDC_R_FIX 1720       // to 1724
#define IDC_R_BOTS 1730
#define IDC_R_FRIEND 1731
#define IDC_R_UPDATE 1732
#define IDC_R_HEADING 1740
#define IDC_R_SIDE_HEADING 1741
#define IDC_R_LABEL 1750     // to 1754
#define IDC_R_VERSION 1755
#define IDC_R_HINT 1770
