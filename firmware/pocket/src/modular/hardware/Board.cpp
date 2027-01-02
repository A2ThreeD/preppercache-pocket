// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#include "Board.h"
#include "../ui/MapOrientation.h"
#ifdef BOARD_HOSYOND_S3_28
#include "ili9341v_init.h"
#endif
#include <SD_MMC.h>
#include <esp32-hal-rgb-led.h>
#include <esp_sleep.h>
#include <driver/gpio.h>
#include <driver/rtc_io.h>

namespace pocket {
bool Board::begin() {
#ifdef PIN_TOUCH_INT
  // Deep sleep restarts the CPU. Restore outputs before releasing pad holds.
  pinMode(PIN_BACKLIGHT, OUTPUT);
  digitalWrite(PIN_BACKLIGHT, LOW);
  pinMode(PIN_AUDIO_EN, OUTPUT);
  digitalWrite(PIN_AUDIO_EN, HIGH);
  gpio_deep_sleep_hold_dis();
  gpio_hold_dis(gpio_num_t(PIN_BACKLIGHT));
  gpio_hold_dis(gpio_num_t(PIN_AUDIO_EN));
  rtc_gpio_hold_dis(gpio_num_t(PIN_TOUCH_RST));
  rtc_gpio_deinit(gpio_num_t(PIN_TOUCH_RST));
  rtc_gpio_deinit(gpio_num_t(PIN_TOUCH_INT));
#endif
  pinMode(PIN_AUDIO_EN, OUTPUT);
  digitalWrite(PIN_AUDIO_EN, HIGH);
  neopixelWrite(PIN_RGB, 0, 0, 0);
  pinMode(PIN_BATTERY_ADC, INPUT);
  analogSetPinAttenuation(PIN_BATTERY_ADC, ADC_11db);
#ifdef BOARD_HOSYOND_S3_35
  if (!panel.beginPanel()) return false;
#else
  initIli9341v(panel,[](uint32_t ms){ delay(ms); });
  if (!frame.createSprite(SCR_W, SCR_H)) return false;
#endif
  panel.setRotation(0);
  panel.invertDisplay(true);
  ledcSetup(0, 5000, 8);
  ledcAttachPin(PIN_BACKLIGHT, 0);
  brightness(0);
  sensor.begin();
#ifdef PIN_TOUCH_INT
  pinMode(PIN_TOUCH_INT, INPUT_PULLUP);
  // Preserve the wake input and peripheral enable/reset levels in light sleep.
  gpio_sleep_sel_dis(gpio_num_t(PIN_TOUCH_INT));
  gpio_sleep_sel_dis(gpio_num_t(PIN_TOUCH_RST));
  gpio_sleep_sel_dis(gpio_num_t(PIN_AUDIO_EN));
  // FT6336G: extended active-low interrupt pulse and automatic monitor mode.
  // Both are documented in the supplied FT6336G register spreadsheet.
  auto touchRegister=[](uint8_t reg,uint8_t value) {
    Wire.beginTransmission(0x38);
    Wire.write(reg); Wire.write(value);
    return Wire.endTransmission()==0;
  };
  touchWakeReady=touchRegister(0xA4,1) && touchRegister(0x86,1);
  if (!touchWakeReady) Serial.println("Touch wake configuration failed; screen blanking only");
#endif
  return true;
}

TFT_eSprite& Board::canvas() {
#ifdef BOARD_HOSYOND_S3_35
  return panel;
#else
  return frame;
#endif
}

TFT_eSprite* Board::mapCanvas(bool landscape) {
  if(!landscape) return &canvas();
  if(!landscapeFrame.created()) {
    landscapeFrame.setColorDepth(16);
    if(!landscapeFrame.createSprite(SCR_H,SCR_W)) return nullptr;
  }
  return &landscapeFrame;
}
void Board::releaseMapCanvas() {
  if(landscapeFrame.created()) landscapeFrame.deleteSprite();
}
void Board::presentMap(bool landscape,int top) {
  if(!landscape) {present(top,SCR_H);return;}
  if(!landscapeFrame.created()) return;
  MapOrientation(SCR_W,SCR_H,true).rotateToPortrait(
    static_cast<const uint16_t*>(landscapeFrame.getPointer()),
    static_cast<uint16_t*>(canvas().getPointer()));
  present();
}

void Board::present(int top,int bottom) {
#ifdef BOARD_HOSYOND_S3_35
  panel.flush();
#else
  if (top==0 && bottom==SCR_H) frame.pushSprite(0,0);
  else frame.pushSprite(0,top,0,top,SCR_W,bottom-top);
#endif
}

void Board::brightness(uint8_t level) { ledcWrite(0, level); }

bool Board::wokeFromDeepSleep() const {
  return esp_sleep_get_wakeup_cause()==ESP_SLEEP_WAKEUP_EXT0;
}

void Board::blank() {
  brightness(0);
#ifdef PIN_TOUCH_INT
  // Stop PWM and drive the backlight pin low even while the CPU is asleep.
  ledcDetachPin(PIN_BACKLIGHT);
  pinMode(PIN_BACKLIGHT, OUTPUT);
  digitalWrite(PIN_BACKLIGHT, LOW);
  gpio_sleep_sel_dis(gpio_num_t(PIN_BACKLIGHT));
  panel.writecommand(ILI9341_DISPOFF);
  panel.writecommand(ILI9341_SLPIN);
  panelSleepAt=millis();
#endif
}

void Board::unblank(uint8_t level) {
#ifdef PIN_TOUCH_INT
  wakeIli9341v(panel,[](uint32_t ms){ delay(ms); },millis()-panelSleepAt,colorsInverted);
  ledcAttachPin(PIN_BACKLIGHT, 0);
#endif
  brightness(level);
}

Board::SleepResult Board::lightSleep(uint32_t timerMs) {
#ifdef PIN_TOUCH_INT
  if (!touchWakeReady) return SleepResult::Failed;
  const auto irq=gpio_num_t(PIN_TOUCH_INT);
  if (digitalRead(PIN_TOUCH_INT)==LOW) return SleepResult::Touch;
  if (gpio_wakeup_enable(irq,GPIO_INTR_LOW_LEVEL)!=ESP_OK) return SleepResult::Failed;
  esp_err_t err=esp_sleep_enable_gpio_wakeup();
  if (err==ESP_OK && timerMs) err=esp_sleep_enable_timer_wakeup(uint64_t(timerMs)*1000);
  if (err==ESP_OK) err=esp_light_sleep_start();
  auto cause=esp_sleep_get_wakeup_cause();
  gpio_wakeup_disable(irq);
  esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_GPIO);
  if (timerMs) esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_TIMER);
  if (err==ESP_ERR_SLEEP_REJECT && digitalRead(PIN_TOUCH_INT)==LOW) return SleepResult::Touch;
  if (err==ESP_OK && cause==ESP_SLEEP_WAKEUP_GPIO) return SleepResult::Touch;
  if (err==ESP_OK && cause==ESP_SLEEP_WAKEUP_TIMER) return SleepResult::Timer;
  Serial.printf("Light sleep failed: %d, wake cause %d\n",int(err),int(cause));
#endif
  return SleepResult::Failed;
}

Board::SleepResult Board::deepSleep(bool touchEnabled) {
#ifdef PIN_TOUCH_INT
  if (!touchWakeReady) return SleepResult::Failed;
  if (touchEnabled && digitalRead(PIN_TOUCH_INT)==LOW) return SleepResult::Touch;
  const auto irq=gpio_num_t(PIN_TOUCH_INT);
  const auto reset=gpio_num_t(PIN_TOUCH_RST);
  // No EXT0 wake in the reset-held test mode; restart requires reset or power cycle.
  if (touchEnabled) {
    if (esp_sleep_enable_ext0_wakeup(irq,0)!=ESP_OK) return SleepResult::Failed;
    if (rtc_gpio_pullup_en(irq)!=ESP_OK || rtc_gpio_pulldown_dis(irq)!=ESP_OK) {
      esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_EXT0);
      return SleepResult::Failed;
    }
  } else {
    esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_EXT0);
    pinMode(PIN_TOUCH_INT, INPUT);
  }
  // Hold reset high for touch wake, or low to test the controller in reset.
  // This does not disconnect the controller's supply.
  if (rtc_gpio_init(reset)!=ESP_OK || rtc_gpio_set_direction(reset,RTC_GPIO_MODE_OUTPUT_ONLY)!=ESP_OK ||
      rtc_gpio_set_level(reset,touchEnabled?1:0)!=ESP_OK || rtc_gpio_hold_en(reset)!=ESP_OK) {
    rtc_gpio_hold_dis(reset); rtc_gpio_deinit(reset);
    pinMode(PIN_TOUCH_RST,OUTPUT); digitalWrite(PIN_TOUCH_RST,HIGH);
    esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_EXT0);
    return SleepResult::Failed;
  }
  gpio_hold_en(gpio_num_t(PIN_BACKLIGHT));
  gpio_hold_en(gpio_num_t(PIN_AUDIO_EN));
  gpio_deep_sleep_hold_en();
  // All application SD operations are synchronous and closed at this point.
  SD_MMC.end();
  esp_deep_sleep_start();
#endif
  return SleepResult::Failed;
}

int Board::batteryMv() {
  uint32_t total = 0;
  for (int i = 0; i < 8; ++i) total += analogReadMilliVolts(PIN_BATTERY_ADC);
  return total / 4; // 8 samples, 2:1 divider
}

bool Board::mount() {
  SD_MMC.end();
  if (!SD_MMC.setPins(PIN_SD_CLK, PIN_SD_CMD, PIN_SD_D0, PIN_SD_D1, PIN_SD_D2, PIN_SD_D3))
    return false;
  return SD_MMC.begin("/sdcard", false, false);
}
}
