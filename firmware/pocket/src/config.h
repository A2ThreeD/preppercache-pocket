// PrepperCache Pocket
// Copyright (c) 2026 Aaron Morris / A2ThreeD (Pocket adaptations).
// Based on Crisis Codex / ESP32 CYD Survival Wiki, Copyright (c) 2026 Everyday3D / BoxerDawg 3D.
// SPDX-License-Identifier: MIT
// See ../../../LICENSE and ../../../THIRD_PARTY_NOTICES.md.
// Survival Wiki - board configuration
// Supports:
//  - Hosyond / LCDWiki 3.5" ESP32-32E (E32R35T), ST7796U + XPT2046 resistive touch (320x480)
//  - Sunton 2.8" ESP32-2432S028R CYD, ILI9341 + XPT2046 resistive touch (240x320)
#pragma once
#include <stdint.h>

#include "project_info.h"

// ---- Hardware Profile ----
#if defined(BOARD_HOSYOND_S3_28) || defined(BOARD_HOSYOND_S3_35)
  #define BOARD_HOSYOND_S3 1
#endif

#if defined(BOARD_HOSYOND_S3_35)
  #define BOARD_NAME      "Hosyond ESP32-S3 3.5"
  #define SCR_W           320
  #define SCR_H           480
  #define PIN_BACKLIGHT   41
  #define PIN_SD_CS       -1
  #define PIN_SD_CLK       5
  #define PIN_SD_CMD       4
  #define PIN_SD_D0        6
  #define PIN_SD_D1        7
  #define PIN_SD_D2        2
  #define PIN_SD_D3        3
  #define PIN_LCD_CS      10
  #define PIN_LCD_CLK     12
  #define PIN_LCD_D0      11
  #define PIN_LCD_D1      13
  #define PIN_LCD_D2      14
  #define PIN_LCD_D3       9
  #define PIN_LED_R       -1
  #define PIN_LED_G       -1
  #define PIN_LED_B       -1
  #define PIN_RGB         40
  #define PIN_TOUCH_SDA   38
  #define PIN_TOUCH_SCL   39
  #define PIN_TOUCH_RST   48
  #define PIN_BATTERY_ADC  8   // 100k/100k divider
  #define PIN_AUDIO_EN     1
  #define PIN_LDR         -1
  // Modular GPS wiring: receiver TX -> IO46 on the expanded IO connector.
  // UART2 is receive-only in the application; leave GPIO43 unconnected.
  #ifdef POCKET_NEXT
    #define PIN_GPS_RX    46
    #define PIN_GPS_TX    43
  #else
    #define PIN_GPS_RX    -1
    #define PIN_GPS_TX    -1
  #endif
  #define HEADER_H        44
  #define FOOTER_H        52
  #define ROW_H           48
  #define TILE_GAP         8
#elif defined(BOARD_HOSYOND_S3_28)
  #define BOARD_NAME     "Hosyond ESP32-S3 2.8"
  #define SCR_W          240
  #define SCR_H          320
  #define PIN_BACKLIGHT   45
  #define PIN_SD_CS       -1
  #define PIN_SD_CLK      38
  #define PIN_SD_CMD      40
  #define PIN_SD_D0       39
  #define PIN_SD_D1       41
  #define PIN_SD_D2       48
  #define PIN_SD_D3       47
  #define PIN_LED_R       -1
  #define PIN_LED_G       -1
  #define PIN_LED_B       -1
  #define PIN_RGB         42
  #define PIN_TOUCH_SDA   16
  #define PIN_TOUCH_SCL   15
  #define PIN_TOUCH_RST   18
  #define PIN_TOUCH_INT   17  // FT6336G active-low interrupt, RTC-capable
  #define PIN_BATTERY_ADC  9   // BAT_ADC via equal 200k resistors (half battery voltage)
  #define PIN_AUDIO_EN     1
  #define PIN_LDR         -1
  // The modular firmware uses native USB CDC for its console and remaps
  // UART2 to the dedicated P2 UART connector (100R series resistors).
  // GPS TX -> P2 RXD0 (GPIO44), GPS RX -> P2 TXD0 (GPIO43).
  #ifdef POCKET_NEXT
    #define PIN_GPS_RX    44
    #define PIN_GPS_TX    43
    #define PIN_GPS_POWER  2   // Optional active-high receiver power switch on expansion IO2
  #else
    #define PIN_GPS_RX    -1
    #define PIN_GPS_TX    -1
  #endif
  #define HEADER_H        36
  #define FOOTER_H        38
  #define ROW_H           38
  #define TILE_GAP         6
#elif defined(BOARD_CYD_28)
  #define BOARD_NAME     "ESP32-2432S028 (2.8\" CYD)"
  #define SCR_W          240
  #define SCR_H          320
  #define PIN_BACKLIGHT   21   // LCD backlight PWM on 2.8" CYD
  #define PIN_SD_CS        5   // microSD on VSPI bus
  #define PIN_SD_SCK      18
  #define PIN_SD_MISO     19
  #define PIN_SD_MOSI     23
  #define PIN_LED_R        4   // RGB LED, active low
  #define PIN_LED_G       16
  #define PIN_LED_B       17
  #define PIN_AUDIO_EN    -1   // No external amp enable (GPIO 26 DAC audio out)
  #define PIN_LDR         34   // light sensor (input only)
  #define PIN_GPS_RX      27   // GPS TX goes here (CN1 IO27)
  #define PIN_GPS_TX      22   // spare CN1 pin; leave the GPS RX wire off
  #define HEADER_H        36
  #define FOOTER_H        38
  #define ROW_H           38
  #define TILE_GAP         6
#else
  #define BOARD_NAME     "Hosyond 3.5\" E32R35T"
  #define SCR_W          320
  #define SCR_H          480
  #define PIN_BACKLIGHT   27   // LCD backlight PWM on 3.5" E32R35T
  #define PIN_SD_CS        5   // microSD on VSPI bus
  #define PIN_SD_SCK      18
  #define PIN_SD_MISO     19
  #define PIN_SD_MOSI     23
  #define PIN_LED_R       22   // RGB LED, active low
  #define PIN_LED_G       16
  #define PIN_LED_B       17
  #define PIN_AUDIO_EN     4   // speaker amp enable, LOW = on (kept off)
  #define PIN_LDR         -1   // no light sensor wired on this board
  #define PIN_GPS_RX      -1   // GPS not wired yet: pick a free pin first
  #define PIN_GPS_TX      -1
  #define HEADER_H        44
  #define FOOTER_H        52
  #define ROW_H           48
  #define TILE_GAP         8
#endif

#define CONTENT_Y  HEADER_H
#define CONTENT_H  (SCR_H - HEADER_H - FOOTER_H)
#define MARGIN       8

// ---- Colors (RGB565) ----
// Night mode (2.8" light sensor): every UI color goes through NC(), which maps it to a dim red
// shade of the same brightness so the screen keeps your night vision.
extern bool gNightUI;
static inline uint16_t NC(uint16_t c) {
  if (!gNightUI) return c;
  uint16_t r = (c >> 8) & 0xF8, g = (c >> 3) & 0xFC, b = (c << 3) & 0xF8;
  uint16_t l = (r * 77 + g * 150 + b * 29) >> 8;     // 0..255 luma
  return (l & 0xF8) << 8;
}
#define C_BG        NC(0x10C4)   // #151b21
#define C_PANEL     NC(0x2146)   // #212a33
#define C_HEADER    NC(0x1905)   // #1b232b
#define C_TEXT      NC(0xF7DF)   // #f4f8fa
#define C_MUTED     NC(0xB63A)   // #b7c7d2
#define C_ACCENT    NC(0x3DBF)   // #38b6ff
#define C_WARN_BG   NC(0x3964)   // #382f20
#define C_WARN_BAR  NC(0xFDE4)   // #fbbf24
#define C_LINE      NC(0x428B)   // #40505d
#define C_PRESS     NC(0x322A)   // #344552

// ---- Files on the SD card ----
#define F_CONFIG     "/config.txt"
#define F_CATEGORIES "/wiki/categories.tsv"
#define F_CATALOG    "/wiki/catalog.tsv"
#define D_ARTICLES   "/wiki/articles/"
#define F_LIBRARY    "/library/catalog.tsv"
#define D_LIBRARY    "/library/"
#define F_WEB_INDEX  "/web/index.html"

// ---- Limits (no PSRAM on this board: keep RAM use modest) ----
#define MAX_CATEGORIES   16
#define MAX_ARTICLES    400
#define MAX_BOOKS        40
#ifdef LANG_TH
#define MAX_DOC_BYTES  32768   // Thai takes three bytes a letter
#else
#define MAX_DOC_BYTES  24576   // largest article / book part loaded at once
#endif
