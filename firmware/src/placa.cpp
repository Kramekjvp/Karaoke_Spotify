#include "placa.hpp"

namespace {
constexpr int I2C_PORTA = 0;
constexpr uint32_t I2C_FREQ = 400000;

// O reset do display não está em um pino do ESP32, e sim no expansor TCA9554.
constexpr int EXPANSOR = 0x20;
constexpr uint8_t REG_SAIDA = 0x01;
constexpr uint8_t REG_DIRECAO = 0x03;  // bit em 0 = saída
constexpr uint8_t BIT_LCD_RST = 1 << 1;
}  // namespace

Placa::Placa() {
    {
        auto cfg = _bus.config();
        cfg.spi_host = SPI2_HOST;
        cfg.spi_mode = 0;
        cfg.freq_write = 40000000;
        cfg.spi_3wire = false;
        cfg.dma_channel = SPI_DMA_CH_AUTO;
        cfg.pin_sclk = pinos::LCD_SCLK;
        cfg.pin_mosi = pinos::LCD_MOSI;
        cfg.pin_miso = pinos::LCD_MISO;
        cfg.pin_dc = pinos::LCD_DC;
        _bus.config(cfg);
        _painel.setBus(&_bus);
    }
    {
        auto cfg = _painel.config();
        cfg.pin_cs = -1;  // fixo na placa
        cfg.pin_rst = -1;  // feito pelo expansor
        cfg.pin_busy = -1;
        cfg.panel_width = 320;
        cfg.panel_height = 480;
        cfg.readable = false;
        cfg.invert = true;  // painel IPS
        cfg.rgb_order = false;
        cfg.bus_shared = false;
        _painel.config(cfg);
    }
    {
        auto cfg = _luz.config();
        cfg.pin_bl = pinos::LCD_BL;
        cfg.freq = 5000;
        cfg.pwm_channel = 7;
        _luz.config(cfg);
        _painel.setLight(&_luz);
    }
    setPanel(&_painel);
}

bool Placa::reiniciarDisplay() {
    if (!lgfx::i2c::init(I2C_PORTA, pinos::I2C_SDA, pinos::I2C_SCL)) return false;
    // Altera só o bit do reset; os outros pinos do expansor ficam como estão.
    const auto reset = [](bool nivel) {
        return lgfx::i2c::writeRegister8(I2C_PORTA, EXPANSOR, REG_SAIDA,
                                         nivel ? BIT_LCD_RST : 0, (uint8_t)~BIT_LCD_RST,
                                         I2C_FREQ)
            .has_value();
    };
    bool ok = reset(true);
    ok &= lgfx::i2c::writeRegister8(I2C_PORTA, EXPANSOR, REG_DIRECAO, 0,
                                    (uint8_t)~BIT_LCD_RST, I2C_FREQ)
              .has_value();
    lgfx::delay(10);
    ok &= reset(false);
    lgfx::delay(10);
    ok &= reset(true);
    lgfx::delay(200);
    return ok;
}

bool Placa::iniciar() {
    const bool resetOk = reiniciarDisplay();
    const bool painelOk = init();
    setRotation(1);  // horizontal, 480x320
    setBrightness(160);
    return resetOk && painelOk;
}
