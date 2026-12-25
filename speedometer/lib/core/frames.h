// Protocolul telefon -> bord, prin TCP: "MTN1", lungimea (4 octeti, big-endian), JPEG.
// Bordul raspunde cu un octet dupa fiecare imagine; telefonul asteapta raspunsul,
// deci nu se aduna imagini vechi si harta nu ramane in urma.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>

constexpr uint16_t NAV_PORT = 5010;
constexpr size_t NAV_MAX_JPEG = 300 * 1024;

class FrameParser {
 public:
  FrameParser(uint8_t* buf, size_t cap) : buf_(buf), cap_(cap) {}
  void reset() { head_ = 0; len_ = got_ = 0; bad_ = false; }
  bool bad() const { return bad_; }        // flux invalid: inchide conexiunea
  size_t size() const { return len_; }
  // Unde si cat sa citim in continuare.
  uint8_t* target() { return head_ < 8 ? hdr_ + head_ : buf_ + got_; }
  size_t wanted() const { return bad_ ? 0 : (head_ < 8 ? 8 - head_ : len_ - got_); }
  // Intoarce true cand imaginea e completa; apeleaza next() dupa folosire.
  bool received(size_t n) {
    if (head_ < 8) {
      head_ += n;
      if (head_ == 8) {
        len_ = (size_t)hdr_[4] << 24 | (size_t)hdr_[5] << 16 | (size_t)hdr_[6] << 8 | hdr_[7];
        if (memcmp(hdr_, "MTN1", 4) != 0 || len_ == 0 || len_ > cap_) bad_ = true;
      }
      return false;
    }
    got_ += n;
    return got_ == len_;
  }
  void next() { head_ = 0; len_ = got_ = 0; }

 private:
  uint8_t* buf_;
  size_t cap_, head_ = 0, len_ = 0, got_ = 0;
  uint8_t hdr_[8] = {};
  bool bad_ = false;
};
