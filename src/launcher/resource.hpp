#pragma once

// The BF3 VR launcher's resources (docs/LAUNCHER.md). Plain #defines: the resource compiler reads this too.
// As BF4-VR's launcher: control IDs 1200-1799 belong to a page (12xx Together, 13xx Settings, 14xx Host, 15xx its Advanced, 16xx Setup, 17xx the Host page's Game rules), the rest always shown; a caption's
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
#define IDC_L_BACK 1710      // (Game rules': its list and editor are the Settings page's)
#define IDC_A_HEADING 1540
#define IDC_A_SIDE_HEADING 1541
#define IDC_A_FOLDER_LABEL 1551
#define IDC_A_PORTS_LABEL 1552
#define IDC_A_GAME_LABEL 1553
#define IDC_A_VU_LABEL 1554
#define IDC_A_ADMIN_LABEL 1555
#define IDC_A_HINT 1570
#define IDC_A_FOLDER 1513
#define IDC_A_BROWSE 1514
#define IDC_A_GAMEPORT 1515
#define IDC_A_VUPORT 1516
#define IDC_A_ADMINPORT 1517
#define IDC_A_SETPORTS 1518
#define IDC_A_USUAL 1519
#define IDC_A_BACK 1520

// Setup (src/launcher/ready.h): four rows, each its label, what it says and its button, in ready::Item's order.
#define IDC_R_SAYS 1610      // to 1613
#define IDC_R_FIX 1620       // to 1623
#define IDC_R_UPDATE 1632
#define IDC_R_HEADING 1640
#define IDC_R_SIDE_HEADING 1641
#define IDC_R_LABEL 1650     // to 1653
#define IDC_R_VERSION 1655
#define IDC_R_HINT 1670
