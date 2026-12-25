// TRIO HYDRO A26 gateway - see trio_gateway.h.
// Part of jotuera/immergas-modbus-bms-nasa-opentherm-hub - PolyForm Noncommercial 1.0.0 (c) 2026 JoTu.
#include "trio_gateway.h"

#include <algorithm>
#include <cstring>
#include <string>

#include "esphome/core/log.h"

namespace esphome {
namespace trio_gateway {

static const char *const TAG = "tg";
// the A26 retries on its own; a transaction without a reply is closed after this long
static const uint32_t PANEL_TXN_TIMEOUT_MS = 1000;
// a gateway read starts only this early in the silence after an A26 transaction (the A26 asks every ~325 ms)
static const uint32_t POLL_WINDOW_MS = 150;

uint16_t TrioGateway::crc16_(const uint8_t *p, size_t n) {
  uint16_t c = 0xFFFF;
  for (size_t i = 0; i < n; i++) {
    c ^= p[i];
    for (int b = 0; b < 8; b++)
      c = (c & 1) ? (c >> 1) ^ 0xA001 : c >> 1;
  }
  return c;
}

bool TrioGateway::crc_ok_(const uint8_t *p, size_t n) {
  if (n < 4)
    return false;
  uint16_t c = crc16_(p, n - 2);
  return p[n - 2] == (c & 0xFF) && p[n - 1] == (c >> 8);
}

// A request of the master: FC 1-6 = 8 bytes, FC 15 / 16 = 9 + byte count. Other functions: unknown (0).
size_t TrioGateway::request_len_(const std::vector<uint8_t> &buf) {
  if (buf.size() < 2)
    return 0;
  uint8_t fn = buf[1];
  if (fn >= 1 && fn <= 6)
    return 8;
  if (fn == 15 || fn == 16)
    return buf.size() < 7 ? 0 : 9 + (size_t) buf[6];
  return 0;
}

// A reply of the slave: exception = 5, FC 1-4 = 5 + byte count, FC 5 / 6 / 15 / 16 = 8. Other functions: unknown.
size_t TrioGateway::reply_len_(const std::vector<uint8_t> &buf) {
  if (buf.size() < 2)
    return 0;
  uint8_t fn = buf[1];
  if (fn & 0x80)
    return 5;
  if (fn >= 1 && fn <= 4)
    return buf.size() < 3 ? 0 : 5 + (size_t) buf[2];
  if (fn == 5 || fn == 6 || fn == 15 || fn == 16)
    return 8;
  return 0;
}

size_t TrioGateway::take_frame_(std::vector<uint8_t> &buf, uint32_t last_ms, uint32_t now, bool is_request) const {
  if (buf.empty())
    return 0;
  size_t n = is_request ? request_len_(buf) : reply_len_(buf);
  bool known = n >= 4 && n <= 256;
  if (known && buf.size() >= n)
    return n;
  // unknown function, a short or a broken frame: silence ends it, the bytes go on unchanged. A frame of known length
  // that is still short gets more time: the UART hands the bytes over in small batches.
  uint32_t gap = known ? std::max<uint32_t>(this->frame_gap_ms_, 20) : this->frame_gap_ms_;
  if (now - last_ms >= gap)
    return std::min<size_t>(buf.size(), 256);
  return 0;
}

void TrioGateway::read_side_(uart::UARTComponent *u, std::vector<uint8_t> &buf, uint32_t &last_ms) {
  size_t avail = u->available();
  if (avail == 0)
    return;
  uint8_t tmp[128];
  while (avail > 0) {
    size_t k = std::min(avail, sizeof(tmp));
    if (!u->read_array(tmp, k))
      break;
    buf.insert(buf.end(), tmp, tmp + k);
    avail = u->available();
  }
  last_ms = millis();
  if (buf.size() > 1024) {
    ESP_LOGW(TAG, "receive buffer overflow, %u bytes dropped", (unsigned) buf.size());
    buf.clear();
  }
}

void TrioGateway::send_(uart::UARTComponent *to, std::vector<uint8_t> &to_buf, uint32_t &to_last, const uint8_t *data,
                        size_t len) {
  to->write_array(data, len);
  to->flush();
  // A transceiver that hears itself returns the frame within a few characters of the end of sending. It is
  // dropped only if it is exactly what was sent; a real reply cannot start that early (3.5 characters of silence).
  uint32_t wait_us = this->char_us_ * 3 + 300;
  uint32_t t0 = micros();
  while (micros() - t0 < wait_us && to->available() < len)
    delayMicroseconds(50);
  std::vector<uint8_t> tmp;
  size_t avail = to->available();
  if (avail > 0) {
    tmp.resize(avail);
    if (!to->read_array(tmp.data(), avail))
      tmp.clear();
  }
  if (tmp.empty())
    return;
  size_t cut = 0;
  if (tmp.size() >= len && memcmp(tmp.data(), data, len) == 0) {
    cut = len;
  } else if (tmp.size() < len && tmp.size() >= 2 && memcmp(tmp.data(), data, tmp.size()) == 0) {
    cut = tmp.size();  // the start of the echo; the rest, if any, ends as a short frame after the silence
  }
  this->echo_bytes_ += cut;
  if (cut < tmp.size()) {
    to_buf.insert(to_buf.end(), tmp.begin() + cut, tmp.end());
    to_last = millis();
  }
}

void TrioGateway::log_frame_(const char *dir, const uint8_t *f, size_t len) const {
  std::string s;
  char t[4];
  for (size_t i = 0; i < len; i++) {
    snprintf(t, sizeof(t), "%02X ", f[i]);
    s += t;
  }
  ESP_LOGD(TAG, "%s %s", dir, s.c_str());
}

void TrioGateway::note_(uint8_t a, uint16_t reg, uint16_t v, bool write) {
  uint32_t k = key_(a, reg);
  uint32_t now = millis();
  auto it = this->regs_.find(k);
  if (write)
    ESP_LOGI(TAG, "WRITE slave %u reg %u = %u (0x%04X)", a, reg, v, v);
  if (it == this->regs_.end()) {
    this->regs_[k] = RegValue{v, now};
    if (!write && this->log_new_)
      ESP_LOGI(TAG, "NEW   slave %u reg %u = %u (0x%04X)", a, reg, v, v);
    return;
  }
  if (it->second.value != v && !write)
    ESP_LOGI(TAG, "CHG   slave %u reg %u: %u -> %u (0x%04X)", a, reg, it->second.value, v, v);
  it->second.value = v;
  it->second.ms = now;
}

void TrioGateway::note_coil_(uint8_t a, uint16_t coil, bool v, bool write) {
  uint32_t k = key_(a, coil);
  auto it = this->coils_.find(k);
  bool is_new = it == this->coils_.end();
  if (write)
    ESP_LOGI(TAG, "WRITE slave %u coil %u = %u", a, coil, v ? 1 : 0);
  else if (!is_new && it->second != (v ? 1 : 0))
    ESP_LOGI(TAG, "CHG   slave %u coil %u: %u -> %u", a, coil, v ? 0 : 1, v ? 1 : 0);
  else if (is_new && this->log_new_)
    ESP_LOGI(TAG, "NEW   slave %u coil %u = %u", a, coil, v ? 1 : 0);
  this->coils_[k] = v ? 1 : 0;
}

void TrioGateway::decode_request_(const uint8_t *f, size_t len, uint32_t now) {
  this->q_open_ = false;
  if (len < 8 || !crc_ok_(f, len))
    return;
  uint8_t a = f[0], fc = f[1];
  uint16_t reg = (f[2] << 8) | f[3], cnt = (f[4] << 8) | f[5];
  if (fc >= 1 && fc <= 4 && len == 8) {
    this->q_open_ = true;
    this->q_addr_ = a;
    this->q_fc_ = fc;
    this->q_reg_ = reg;
    this->q_cnt_ = cnt;
    uint64_t k = ((uint64_t) a << 40) | ((uint64_t) fc << 32) | ((uint32_t) reg << 16) | cnt;
    if (this->polls_.insert(k).second)
      ESP_LOGI(TAG, "POLL  slave %u fc %u reg %u x%u", a, fc, reg, cnt);
  } else if (fc == 5 && len == 8) {
    this->note_coil_(a, reg, f[4] == 0xFF, true);
  } else if (fc == 6 && len == 8) {
    this->note_(a, reg, cnt, true);
  } else if (fc == 15 && len == 9 + (size_t) f[6]) {
    for (uint16_t i = 0; i < cnt && (i >> 3) < f[6]; i++)
      this->note_coil_(a, reg + i, (f[7 + (i >> 3)] >> (i & 7)) & 1, true);
  } else if (fc == 16 && len == 9 + (size_t) f[6]) {
    for (uint16_t i = 0; i < cnt && 2u * i + 1 < f[6]; i++)
      this->note_(a, reg + i, (f[7 + 2 * i] << 8) | f[8 + 2 * i], true);
  }
}

void TrioGateway::decode_reply_(const uint8_t *f, size_t len, uint32_t now) {
  bool open = this->q_open_;
  this->q_open_ = false;
  if (len < 5 || !crc_ok_(f, len) || !open || f[0] != this->q_addr_)
    return;
  uint8_t fc = f[1];
  if (fc == (this->q_fc_ | 0x80)) {
    ESP_LOGW(TAG, "EXC   slave %u fc %u reg %u x%u: code %u", f[0], fc & 0x7F, this->q_reg_, this->q_cnt_, f[2]);
    return;
  }
  if (fc != this->q_fc_ || len != 5 + (size_t) f[2])
    return;
  if ((fc == 3 || fc == 4) && f[2] == 2 * this->q_cnt_) {
    for (uint16_t i = 0; i < this->q_cnt_; i++)
      this->note_(f[0], this->q_reg_ + i, (f[3 + 2 * i] << 8) | f[4 + 2 * i], false);
  } else if ((fc == 1 || fc == 2) && f[2] == (this->q_cnt_ + 7) / 8) {
    for (uint16_t i = 0; i < this->q_cnt_; i++)
      this->note_coil_(f[0], this->q_reg_ + i, (f[3 + (i >> 3)] >> (i & 7)) & 1, false);
  }
}

bool TrioGateway::start_poll_(uint32_t now) {
  size_t n = this->blocks_.size();
  for (size_t j = 0; j < n; j++) {
    size_t i = (this->next_block_ + j) % n;
    PollBlock &b = this->blocks_[i];
    if (b.disabled || (b.done_once && now - b.last_ms < b.interval_ms))
      continue;
    // the only request the gateway can build: FC03, read holding registers
    uint8_t req[8] = {this->address_, 0x03, (uint8_t) (b.reg >> 8), (uint8_t) (b.reg & 0xFF),
                      (uint8_t) (b.count >> 8), (uint8_t) (b.count & 0xFF), 0, 0};
    uint16_t c = crc16_(req, 6);
    req[6] = c & 0xFF;
    req[7] = c >> 8;
    if (this->log_frames_)
      this->log_frame_("GW  >", req, 8);
    this->q_open_ = true;
    this->q_addr_ = this->address_;
    this->q_fc_ = 0x03;
    this->q_reg_ = b.reg;
    this->q_cnt_ = b.count;
    this->own_block_ = i;
    b.last_ms = now;
    b.done_once = true;
    this->next_block_ = (i + 1) % n;
    this->state_ = OWN_TXN;
    this->send_(this->unit_, this->ubuf_, this->u_last_, req, 8);
    this->txn_ms_ = millis();
    return true;
  }
  return false;
}

void TrioGateway::end_own_(uint32_t now, bool ok) {
  if (ok)
    this->own_ok_++;
  else
    this->own_failed_++;
  this->own_block_ = -1;
  this->q_open_ = false;
  this->state_ = IDLE;
}

void TrioGateway::setup() { this->high_freq_.start(); }

void TrioGateway::loop() {
  this->read_side_(this->panel_, this->pbuf_, this->p_last_);
  this->read_side_(this->unit_, this->ubuf_, this->u_last_);
  uint32_t now = millis();

  // 1. A26 -> controller (held back while a gateway read is on the bus)
  if (this->state_ == OWN_TXN) {
    if (!this->pbuf_.empty() && this->held_since_ == 0)
      this->held_since_ = this->p_last_ ? this->p_last_ : 1;
  } else if (size_t n = this->take_frame_(this->pbuf_, this->p_last_, now, true)) {
    std::vector<uint8_t> frame(this->pbuf_.begin(), this->pbuf_.begin() + n);
    this->pbuf_.erase(this->pbuf_.begin(), this->pbuf_.begin() + n);
    this->panel_frames_++;
    this->last_panel_ms_ = now;
    if (!crc_ok_(frame.data(), n))
      this->crc_errors_++;
    if (this->held_since_ != 0) {
      uint32_t d = now - this->held_since_;
      this->delayed_++;
      this->max_delay_ms_ = std::max(this->max_delay_ms_, d);
      this->held_since_ = 0;
    }
    if (this->log_frames_)
      this->log_frame_("A26 >", frame.data(), n);
    this->send_(this->unit_, this->ubuf_, this->u_last_, frame.data(), n);
    this->txn_ms_ = millis();
    this->decode_request_(frame.data(), n, now);
    if (frame[0] == 0) {  // broadcast: no reply
      this->state_ = IDLE;
      this->idle_since_ = this->txn_ms_;
      this->polled_this_gap_ = true;
    } else {
      this->state_ = PANEL_TXN;
    }
  }

  // 2. controller -> A26 (replies to the gateway's own reads stay here)
  if (size_t n = this->take_frame_(this->ubuf_, this->u_last_, now, false)) {
    std::vector<uint8_t> frame(this->ubuf_.begin(), this->ubuf_.begin() + n);
    this->ubuf_.erase(this->ubuf_.begin(), this->ubuf_.begin() + n);
    this->unit_frames_++;
    bool good = crc_ok_(frame.data(), n);
    if (!good)
      this->crc_errors_++;
    if (this->state_ == OWN_TXN) {
      if (this->log_frames_)
        this->log_frame_("GW  <", frame.data(), n);
      bool ok = good && n >= 5 && frame[0] == this->address_ && frame[1] == 0x03;
      if (good && n == 5 && frame[1] == 0x83 && this->own_block_ >= 0) {
        PollBlock &b = this->blocks_[this->own_block_];
        b.disabled = true;
        ESP_LOGW(TAG, "gateway read reg %u x%u refused (exception %u): not asked again", b.reg, b.count, frame[2]);
      }
      if (ok) {
        float ms = now - this->txn_ms_;
        this->response_ms_ = std::isnan(this->response_ms_) ? ms : this->response_ms_ * 0.9f + ms * 0.1f;
        this->response_max_ms_ = std::max(this->response_max_ms_, ms);
        this->last_reply_ms_ = now;
      }
      this->decode_reply_(frame.data(), n, now);
      this->end_own_(now, ok);
    } else {
      if (this->log_frames_)
        this->log_frame_("UNIT<", frame.data(), n);
      this->send_(this->panel_, this->pbuf_, this->p_last_, frame.data(), n);
      if (this->state_ == PANEL_TXN) {
        float ms = now - this->txn_ms_;
        this->response_ms_ = std::isnan(this->response_ms_) ? ms : this->response_ms_ * 0.9f + ms * 0.1f;
        this->response_max_ms_ = std::max(this->response_max_ms_, ms);
        this->last_reply_ms_ = now;
        this->decode_reply_(frame.data(), n, now);
        this->state_ = IDLE;
        this->idle_since_ = millis();
        this->polled_this_gap_ = false;
      } else {
        ESP_LOGD(TAG, "controller frame outside a transaction (%u bytes) passed on", (unsigned) n);
      }
    }
  }

  now = millis();
  // 3. timeouts
  if (this->state_ == PANEL_TXN && now - this->txn_ms_ > PANEL_TXN_TIMEOUT_MS) {
    ESP_LOGD(TAG, "no reply from the controller to the A26");
    this->q_open_ = false;
    this->state_ = IDLE;
    this->idle_since_ = now;
    this->polled_this_gap_ = true;  // no gateway read after a failed transaction
  }
  if (this->state_ == OWN_TXN && now - this->txn_ms_ > this->reply_timeout_ms_) {
    ESP_LOGW(TAG, "gateway read: no reply in %u ms", (unsigned) this->reply_timeout_ms_);
    // a late reply must not reach the A26
    this->ubuf_.clear();
    size_t avail = this->unit_->available();
    uint8_t tmp[64];
    while (avail > 0) {
      size_t k = std::min(avail, sizeof(tmp));
      if (!this->unit_->read_array(tmp, k))
        break;
      avail = this->unit_->available();
    }
    this->end_own_(now, false);
  }

  // 4. one gateway read early in the silence after an A26 transaction
  if (this->state_ == IDLE && this->poll_enabled_ && !this->polled_this_gap_ && !this->blocks_.empty() &&
      this->pbuf_.empty() && this->ubuf_.empty() && now - this->idle_since_ >= this->poll_idle_ms_ &&
      now - this->p_last_ >= this->poll_idle_ms_) {
    this->polled_this_gap_ = true;
    if (now - this->idle_since_ < POLL_WINDOW_MS)
      this->start_poll_(now);
  }
}

uint16_t TrioGateway::raw(uint16_t reg) const {
  auto it = this->regs_.find(key_(this->address_, reg));
  return it == this->regs_.end() ? 0 : it->second.value;
}

uint32_t TrioGateway::age_ms(uint16_t reg) const {
  auto it = this->regs_.find(key_(this->address_, reg));
  return it == this->regs_.end() ? UINT32_MAX : millis() - it->second.ms;
}

float TrioGateway::value(uint16_t reg, float scale, bool is_signed, uint32_t max_age_ms) const {
  auto it = this->regs_.find(key_(this->address_, reg));
  if (it == this->regs_.end())
    return NAN;
  if (max_age_ms != 0 && millis() - it->second.ms > max_age_ms)
    return NAN;
  uint16_t v = it->second.value;
  if (is_signed)
    return v == 0x8000 ? NAN : (int16_t) v * scale;
  return v == 0xFFFF ? NAN : v * scale;
}

void TrioGateway::dump_table() const {
  ESP_LOGI(TAG, "DUMP  %u registers, %u coils, %u A26 polls", (unsigned) this->regs_.size(),
           (unsigned) this->coils_.size(), (unsigned) this->polls_.size());
  for (auto &p : this->polls_)
    ESP_LOGI(TAG, "DUMP  poll slave %u fc %u reg %u x%u", (unsigned) (p >> 40), (unsigned) ((p >> 32) & 0xFF),
             (unsigned) ((p >> 16) & 0xFFFF), (unsigned) (p & 0xFFFF));
  uint32_t now = millis();
  for (auto &r : this->regs_)
    ESP_LOGI(TAG, "DUMP  slave %u reg %u = %u (0x%04X), %u s ago", (unsigned) (r.first >> 16),
             (unsigned) (r.first & 0xFFFF), r.second.value, r.second.value, (unsigned) ((now - r.second.ms) / 1000));
  for (auto &c : this->coils_)
    ESP_LOGI(TAG, "DUMP  slave %u coil %u = %u", (unsigned) (c.first >> 16), (unsigned) (c.first & 0xFFFF), c.second);
}

void TrioGateway::clear_table() {
  this->regs_.clear();
  this->coils_.clear();
  this->polls_.clear();
  for (auto &b : this->blocks_) {
    b.disabled = false;
    b.done_once = false;
  }
  this->panel_frames_ = this->unit_frames_ = this->crc_errors_ = this->echo_bytes_ = 0;
  this->own_ok_ = this->own_failed_ = this->delayed_ = this->max_delay_ms_ = 0;
  this->response_ms_ = NAN;
  this->response_max_ms_ = 0;
  ESP_LOGI(TAG, "register table and counters cleared");
}

void TrioGateway::dump_config() {
  ESP_LOGCONFIG(TAG, "TRIO HYDRO A26 gateway:");
  ESP_LOGCONFIG(TAG, "  controller address: %u, frame gap: %u ms, character: %u us", this->address_,
                (unsigned) this->frame_gap_ms_, (unsigned) this->char_us_);
  ESP_LOGCONFIG(TAG, "  gateway reads (FC03 only): %u blocks, %u ms after an A26 transaction, reply timeout %u ms",
                (unsigned) this->blocks_.size(), (unsigned) this->poll_idle_ms_, (unsigned) this->reply_timeout_ms_);
  for (auto &b : this->blocks_)
    ESP_LOGCONFIG(TAG, "    reg %u x%u every %u s", b.reg, b.count, (unsigned) (b.interval_ms / 1000));
}

}  // namespace trio_gateway
}  // namespace esphome
