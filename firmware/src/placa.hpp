#pragma once
#include <LovyanGFX.hpp>

// Waveshare ESP32-S3-Touch-LCD-3.5 (sem o sufixo B).
// Pinos conforme os exemplos e o esquemático oficiais:
// https://github.com/waveshareteam/ESP32-S3-Touch-LCD-3.5
namespace pinos {
constexpr int LCD_SCLK = 5;
constexpr int LCD_MOSI = 1;
constexpr int LCD_MISO = 2;
constexpr int LCD_DC = 3;
constexpr int LCD_BL = 6;
constexpr int I2C_SDA = 8;
constexpr int I2C_SCL = 7;
constexpr int BOTAO_BOOT = 0;  // em nível baixo quando apertado
}  // namespace pinos

class Placa : public lgfx::LGFX_Device {
public:
    Placa();

    // Reinicia o display e o liga na horizontal. Falso se algo não respondeu.
    bool iniciar();

private:
    bool reiniciarDisplay();

    lgfx::Bus_SPI _bus;
    lgfx::Panel_ST7796 _painel;
    lgfx::Light_PWM _luz;
};
