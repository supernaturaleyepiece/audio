#include "es8311_custom.h"
#include "esphome/core/log.h"
#include "es8311_const.h"

namespace esphome {
namespace es8311_custom {

static const char *const TAG = "es8311_custom";

#define CHECK(x) if (!(x)) return false
#define FAIL(x) if (!(x)) { this->mark_failed(); return; }

void ES8311Custom::setup() {
  ESP_LOGI(TAG, "Initializing ES8311 codec");

  // Reset
  FAIL(this->write_byte(ES8311_REG00_RESET, 0x1F));
  FAIL(this->write_byte(ES8311_REG00_RESET, 0x00));

  FAIL(this->configure_clock_());
  FAIL(this->configure_format_());
  FAIL(this->configure_mic_());

  // Initial volume
  this->set_volume(0.75);

  // Power up analog + DAC
  FAIL(this->write_byte(ES8311_REG0D_SYSTEM, 0x01));
  FAIL(this->write_byte(ES8311_REG0E_SYSTEM, 0x02));
  FAIL(this->write_byte(ES8311_REG12_SYSTEM, 0x00));
  FAIL(this->write_byte(ES8311_REG13_SYSTEM, 0x10));

  // ADC EQ bypass + DC cancel
  FAIL(this->write_byte(ES8311_REG1C_ADC, 0x6A));

  // DAC EQ bypass
  FAIL(this->write_byte(ES8311_REG37_DAC, 0x08));

  // Power on
  FAIL(this->write_byte(ES8311_REG00_RESET, 0x80));

  ESP_LOGI(TAG, "ES8311 initialized");
}

void ES8311Custom::dump_config() {
  ESP_LOGCONFIG(TAG, "ES8311 Custom Codec:");
  ESP_LOGCONFIG(TAG, "  Sample Rate: %u Hz", this->sample_rate_);
  ESP_LOGCONFIG(TAG, "  Bits: %u", this->bits_);
  ESP_LOGCONFIG(TAG, "  Mic Gain: %u", this->mic_gain_);
  ESP_LOGCONFIG(TAG, "  Use MCLK: %s", YESNO(this->use_mclk_));
}

bool ES8311Custom::set_volume(float volume) {
  volume = clamp(volume, 0.0f, 1.0f);
  uint8_t reg = remap<uint8_t, float>(volume, 0.0f, 1.0f, 0, 255);
  return this->write_byte(ES8311_REG32_DAC, reg);
}

float ES8311Custom::volume() {
  uint8_t reg;
  this->read_byte(ES8311_REG32_DAC, &reg);
  return remap<float, uint8_t>(reg, 0, 255, 0.0f, 1.0f);
}

bool ES8311Custom::configure_clock_() {
  uint8_t reg01 = 0x3F;

  if (!this->use_mclk_) {
    reg01 |= BIT(7);
  }

  CHECK(this->write_byte(ES8311_REG01_CLK_MANAGER, reg01));

  uint32_t mclk = this->sample_rate_ * 256;
  const ES8311Coefficient *coef = nullptr;

  for (auto &c : ES8311_COEFFICIENTS) {
    if (c.mclk == mclk && c.rate == this->sample_rate_) {
      coef = &c;
      break;
    }
  }

  if (!coef) {
    ESP_LOGE(TAG, "No coefficient for %u Hz", this->sample_rate_);
    return false;
  }

  uint8_t reg02;
  CHECK(this->read_byte(ES8311_REG02_CLK_MANAGER, &reg02));
  reg02 &= 0x07;
  reg02 |= (coef->pre_div - 1) << 5;
  reg02 |= coef->pre_mult << 3;
  CHECK(this->write_byte(ES8311_REG02_CLK_MANAGER, reg02));

  CHECK(this->write_byte(ES8311_REG03_CLK_MANAGER, (coef->fs_mode << 6) | coef->adc_osr));
  CHECK(this->write_byte(ES8311_REG04_CLK_MANAGER, coef->dac_osr));
  CHECK(this->write_byte(ES8311_REG05_CLK_MANAGER, ((coef->adc_div - 1) << 4) | (coef->dac_div - 1)));
  CHECK(this->write_byte(ES8311_REG06_CLK_MANAGER, coef->bclk_div));
  CHECK(this->write_byte(ES8311_REG07_CLK_MANAGER, coef->lrck_h));
  CHECK(this->write_byte(ES8311_REG08_CLK_MANAGER, coef->lrck_l));

  return true;
}

bool ES8311Custom::configure_format_() {
  uint8_t reg00;
  CHECK(this->read_byte(ES8311_REG00_RESET, &reg00));
  reg00 &= 0xBF;
  CHECK(this->write_byte(ES8311_REG00_RESET, reg00));

  uint8_t res = (this->bits_ == 16) ? (3 << 2) : (0 << 2);

  CHECK(this->write_byte(ES8311_REG09_SDPIN, res));
  CHECK(this->write_byte(ES8311_REG0A_SDPOUT, res));

  return true;
}

bool ES8311Custom::configure_mic_() {
  uint8_t reg14 = 0x1A;
  reg14 |= BIT(6);

  CHECK(this->write_byte(ES8311_REG14_SYSTEM, reg14));
  CHECK(this->write_byte(ES8311_REG16_ADC, this->mic_gain_));
  CHECK(this->write_byte(ES8311_REG17_ADC, 0xC8));

  return true;
}

bool ES8311Custom::set_mute_state_(bool mute) {
  uint8_t reg31;
  CHECK(this->read_byte(ES8311_REG31_DAC, &reg31));

  if (mute) {
    reg31 |= BIT(6) | BIT(5);
  } else {
    reg31 &= ~(BIT(6) | BIT(5));
  }

  this->is_muted_ = mute;
  return this->write_byte(ES8311_REG31_DAC, reg31);
}

}  // namespace es8311_custom
}  // namespace esphome
