#pragma once

#include "esphome/core/component.h"
#include "esphome/components/i2c/i2c.h"
#include "esphome/components/audio_dac/audio_dac.h"

namespace esphome {
namespace es8311_custom {

class ES8311Custom : public audio_dac::AudioDac, public Component, public i2c::I2CDevice {
 public:
  void setup() override;
  void dump_config() override;

  bool set_volume(float volume) override;
  float volume() override;

  bool set_mute_off() override { return this->set_mute_state_(false); }
  bool set_mute_on() override { return this->set_mute_state_(true); }
  bool is_muted() override { return this->is_muted_; }

  void set_sample_rate(uint32_t rate) { this->sample_rate_ = rate; }
  void set_bits_per_sample(uint8_t bits) { this->bits_ = bits; }
  void set_mic_gain(uint8_t gain) { this->mic_gain_ = gain; }
  void set_use_mclk(bool use) { this->use_mclk_ = use; }

 protected:
  bool configure_clock_();
  bool configure_format_();
  bool configure_mic_();
  bool set_mute_state_(bool mute);

  bool is_muted_{false};
  uint32_t sample_rate_{16000};
  uint8_t bits_{16};
  uint8_t mic_gain_{6};
  bool use_mclk_{true};
};

}  // namespace es8311_custom
}  // namespace esphome
