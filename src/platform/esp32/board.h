#pragma once
#include <Arduino.h>
#include <SPI.h>
#include <LovyanGFX.hpp>
#include <XPT2046_Touchscreen.h>
#include "touch_contact.h"

namespace wander::board {
// Classic CYD hardware mapping from the current WANDERER/VISI0NS lineage.
// This is the ESP32-2432S028R ILI9341 board, without a PSRAM requirement.
class Display final:public lgfx::LGFX_Device {
 public:
  Display(){
    auto bus=bus_.config();
    bus.spi_host=SPI2_HOST;bus.spi_mode=0;bus.freq_write=WANDER_LCD_HZ;bus.freq_read=8000000;
    bus.spi_3wire=false;bus.use_lock=true;bus.dma_channel=SPI_DMA_CH_AUTO;
    bus.pin_sclk=14;bus.pin_mosi=13;bus.pin_miso=12;bus.pin_dc=2;
    bus_.config(bus);panel_.setBus(&bus_);
    auto panel=panel_.config();panel.pin_cs=15;panel.pin_rst=-1;panel.pin_busy=-1;
    panel.invert=true;panel.bus_shared=false;panel_.config(panel);setPanel(&panel_);
  }
 private:lgfx::Bus_SPI bus_;lgfx::Panel_ILI9341_2 panel_;
};
class Touch {
 public:
  Touch():spi_(VSPI),touch_(33){}
  bool begin(){spi_.begin(25,39,32,33);ready_=touch_.begin(spi_);touch_.setRotation(0);return ready_;}
  TouchSample sample(){
    TouchSample s;s.valid=ready_;if(!ready_)return s;
    s.down=touch_.touched();
    if(s.down){const TS_Point p=touch_.getPoint();
      if(p.x<0||p.y<0||p.x>4095||p.y>4095||p.z<0){s.valid=false;return s;}
      s.x=scale(p.y,320);s.y=scale(4100-p.x,240);
    }return contact_.locate(s);
  }
 private:
  static int scale(int raw,int extent){return constrain(raw-200,0,3700)*(extent-1)/3700;}
  SPIClass spi_;XPT2046_Touchscreen touch_;TouchContact contact_;bool ready_=false;
};
} // namespace wander::board
