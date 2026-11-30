#pragma once
#include <LovyanGFX.hpp>

// Pin numbers and display options are defined in the .ino sketch (USER SETTINGS).
// Fallbacks are here only so this header also compiles on its own.
// Номера пинов и параметры экрана задаются в скетче .ino (блок USER SETTINGS).
// Значения по умолчанию здесь — только чтобы этот файл собирался и сам по себе.
#ifndef TFT_SCK
  #define TFT_SCK 17
#endif
#ifndef TFT_MOSI
  #define TFT_MOSI 16
#endif
#ifndef TFT_CS
  #define TFT_CS 42
#endif
#ifndef TFT_DC
  #define TFT_DC 15
#endif
#ifndef TFT_RST
  #define TFT_RST 41
#endif
#ifndef TFT_BL
  #define TFT_BL 18
#endif
#ifndef TFT_INVERT
  #define TFT_INVERT false
#endif
#ifndef TFT_RGB_ORDER
  #define TFT_RGB_ORDER false
#endif
#ifndef TFT_BL_INVERTED
  #define TFT_BL_INVERTED false
#endif

class LGFX : public lgfx::LGFX_Device {
  lgfx::Panel_ST7789 _panel_instance;
  lgfx::Bus_SPI      _bus_instance;
  lgfx::Light_PWM    _light_instance;

public:
  LGFX(void) {
    {
      auto cfg = _bus_instance.config();
      cfg.spi_host   = SPI2_HOST;
      cfg.spi_mode   = 0;
      cfg.freq_write = 40000000;
      cfg.freq_read  = 16000000;
      cfg.pin_sclk   = TFT_SCK;
      cfg.pin_mosi   = TFT_MOSI;
      cfg.pin_miso   = -1;
      cfg.pin_dc     = TFT_DC;
      _bus_instance.config(cfg);
      _panel_instance.setBus(&_bus_instance);
    }
    {
      auto cfg = _panel_instance.config();
      cfg.pin_cs          = TFT_CS;
      cfg.pin_rst         = TFT_RST;
      cfg.panel_width     = 240;
      cfg.panel_height    = 320;
      cfg.offset_x        = 0;
      cfg.offset_y        = 0;
      cfg.offset_rotation = 0;
      cfg.invert          = TFT_INVERT;
      cfg.rgb_order       = TFT_RGB_ORDER;
      cfg.dlen_16bit      = false;
      cfg.bus_shared      = false;
      _panel_instance.config(cfg);
    }
    {
      auto cfg = _light_instance.config();
      cfg.pin_bl   = TFT_BL;         // -1 = без управления подсветкой / -1 = no backlight control
      cfg.invert   = TFT_BL_INVERTED;
      cfg.freq     = 12000;
      cfg.pwm_channel = 7;
      _light_instance.config(cfg);
      _panel_instance.setLight(&_light_instance);
    }
    setPanel(&_panel_instance);
  }
};
