#pragma once
// TRIO HYDRO A26 gateway - the hub in series on T+ / T- between the A26 panel (Modbus master) and the indoor unit's
// controller (slave 21). Every frame is passed on unchanged; optionally the gateway adds its own READ requests (FC03
// only) in the silence after an A26 transaction. Nothing else ever leaves the device: the code has no write path.
// Part of jotuera/immergas-modbus-bms-nasa-opentherm-hub - PolyForm Noncommercial 1.0.0 (c) 2026 JoTu.

#include <cmath>
#include <cstdint>
#include <map>
#include <set>
#include <vector>

#include "esphome/core/component.h"
#include "esphome/core/hal.h"
#include "esphome/core/helpers.h"
#include "esphome/components/uart/uart.h"

namespace esphome {
namespace trio_gateway {

struct PollBlock {
  uint16_t reg;
  uint16_t count;
  uint32_t interval_ms;
  uint32_t last_ms{0};
  bool done_once{false};
  bool disabled{false};  // the controller answered with an exception: not asked again until a restart
};

struct RegValue {
  uint16_t value;
  uint32_t ms;  // millis() of the frame that carried it
};

class TrioGateway : public Component {
 public:
  void set_panel_uart(uart::UARTComponent *u) { this->panel_ = u; }
  void set_unit_uart(uart::UARTComponent *u) { this->unit_ = u; }
  void set_char_us(uint32_t us) { this->char_us_ = us; }
  void set_address(uint8_t a) { this->address_ = a; }
  void set_frame_gap_ms(uint32_t ms) { this->frame_gap_ms_ = ms; }
  void set_reply_timeout_ms(uint32_t ms) { this->reply_timeout_ms_ = ms; }
  void set_poll_idle_ms(uint32_t ms) { this->poll_idle_ms_ = ms; }
  void add_poll_block(uint16_t reg, uint16_t count, uint32_t interval_ms) {
    PollBlock b{};
    b.reg = reg;
    b.count = count;
    b.interval_ms = interval_ms;
    this->blocks_.push_back(b);
  }

  // switches of the package
  void set_poll_enabled(bool e) { this->poll_enabled_ = e; }
  void set_log_frames(bool e) { this->log_frames_ = e; }
  void set_log_new(bool e) { this->log_new_ = e; }

  void setup() override;
  void loop() override;
  void dump_config() override;
  float get_setup_priority() const override { return setup_priority::DATA; }

  // register table of the configured slave: replies to the A26 and to the gateway, writes of the A26
  bool has(uint16_t reg) const { return this->regs_.count(key_(this->address_, reg)) > 0; }
  uint16_t raw(uint16_t reg) const;
  // scaled value, NAN when never seen, older than max_age_ms (0 = any age) or 65535 / 0x8000 (not available)
  float value(uint16_t reg, float scale = 1.0f, bool is_signed = false, uint32_t max_age_ms = 0) const;
  uint32_t age_ms(uint16_t reg) const;
  void dump_table() const;
  void clear_table();

  // diagnostics
  uint32_t panel_frames() const { return this->panel_frames_; }
  uint32_t unit_frames() const { return this->unit_frames_; }
  uint32_t crc_errors() const { return this->crc_errors_; }
  uint32_t echo_bytes() const { return this->echo_bytes_; }
  uint32_t own_ok() const { return this->own_ok_; }
  uint32_t own_failed() const { return this->own_failed_; }
  uint32_t delayed() const { return this->delayed_; }
  uint32_t max_delay_ms() const { return this->max_delay_ms_; }
  float response_ms() const { return this->response_ms_; }
  float response_max_ms() const { return this->response_max_ms_; }
  uint32_t registers() const { return this->regs_.size(); }
  bool unit_answering() const { return this->last_reply_ms_ != 0 && millis() - this->last_reply_ms_ < 15000; }
  bool panel_active() const { return this->last_panel_ms_ != 0 && millis() - this->last_panel_ms_ < 15000; }

 protected:
  enum State : uint8_t { IDLE, PANEL_TXN, OWN_TXN };

  static uint32_t key_(uint8_t a, uint16_t reg) { return ((uint32_t) a << 16) | reg; }
  static uint16_t crc16_(const uint8_t *p, size_t n);
  static bool crc_ok_(const uint8_t *p, size_t n);
  // length of the frame at the start of buf by its function code: > 0 = complete, 0 = incomplete or unknown length
  static size_t request_len_(const std::vector<uint8_t> &buf);
  static size_t reply_len_(const std::vector<uint8_t> &buf);
  // a whole frame at the start of buf: by its length, else everything after frame_gap of silence
  size_t take_frame_(std::vector<uint8_t> &buf, uint32_t last_ms, uint32_t now, bool is_request) const;

  void read_side_(uart::UARTComponent *u, std::vector<uint8_t> &buf, uint32_t &last_ms);
  // send a frame and drop its echo if the transceiver returns one
  void send_(uart::UARTComponent *to, std::vector<uint8_t> &to_buf, uint32_t &to_last, const uint8_t *data,
             size_t len);
  void log_frame_(const char *dir, const uint8_t *f, size_t len) const;
  void note_(uint8_t a, uint16_t reg, uint16_t v, bool write);
  void note_coil_(uint8_t a, uint16_t coil, bool v, bool write);
  void decode_request_(const uint8_t *f, size_t len, uint32_t now);
  void decode_reply_(const uint8_t *f, size_t len, uint32_t now);
  bool start_poll_(uint32_t now);
  void end_own_(uint32_t now, bool ok);

  uart::UARTComponent *panel_{nullptr};
  uart::UARTComponent *unit_{nullptr};
  HighFrequencyLoopRequester high_freq_;

  uint8_t address_{21};
  uint32_t char_us_{573};  // one character at 19200 8E1 (11 bits)
  uint32_t frame_gap_ms_{4};
  uint32_t reply_timeout_ms_{100};
  uint32_t poll_idle_ms_{40};
  bool poll_enabled_{false};
  bool log_frames_{false};
  bool log_new_{true};

  State state_{IDLE};
  std::vector<uint8_t> pbuf_, ubuf_;
  uint32_t p_last_{0}, u_last_{0};
  uint32_t txn_ms_{0};          // end of sending the request of the open transaction
  uint32_t idle_since_{0};      // end of the last A26 transaction
  bool polled_this_gap_{true};  // one gateway read per A26 transaction at most
  uint32_t held_since_{0};      // first byte of an A26 frame held back during a gateway read (0 = none)

  // the open read request (A26 or gateway), for decoding its reply
  bool q_open_{false};
  uint8_t q_addr_{0}, q_fc_{0};
  uint16_t q_reg_{0}, q_cnt_{0};
  int own_block_{-1};

  std::vector<PollBlock> blocks_;
  size_t next_block_{0};
  std::map<uint32_t, RegValue> regs_;
  std::map<uint32_t, uint8_t> coils_;
  std::set<uint64_t> polls_;

  uint32_t panel_frames_{0}, unit_frames_{0}, crc_errors_{0}, echo_bytes_{0};
  uint32_t own_ok_{0}, own_failed_{0}, delayed_{0}, max_delay_ms_{0};
  float response_ms_{NAN}, response_max_ms_{0};
  uint32_t last_reply_ms_{0}, last_panel_ms_{0};
};

}  // namespace trio_gateway
}  // namespace esphome
