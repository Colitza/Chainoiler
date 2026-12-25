// Indicatiile de navigatie, primite prin Bluetooth ca imagini mici desenate de telefon
// (asa merg orice alfabet si orice pictograma de viraj).
//
// Pachet: [id][steaguri: 1 = primul, 2 = ultimul][date]
// Datele unei imagini: latime u16, inaltime u16 (big-endian), apoi RLE:
//   un octet = 2 biti nivel (0..3) << 6 | (lungime - 1)
// id 0 = telefonul e prezent, id 255 = navigatia s-a oprit.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>

enum CardId : uint8_t { CARD_PING = 0, CARD_ICON = 1, CARD_DISTANCE = 2, CARD_STREET = 3, CARD_ETA = 4, CARD_CLEAR = 255 };
constexpr int CARD_COUNT = 4;
struct CardSize { uint16_t w, h; };
constexpr CardSize CARD_MAX[CARD_COUNT] = {{160, 160}, {360, 76}, {440, 100}, {400, 34}};
constexpr size_t CARD_CAPACITY = 440 * 100;

struct Card {
  uint16_t w = 0, h = 0;              // 0 = lipseste
  uint8_t px[CARD_CAPACITY] = {};     // nivel 0..3 pentru fiecare pixel
};
struct NavCards { Card card[CARD_COUNT]; };

class CardReceiver {
 public:
  enum Result : uint8_t { NOTHING, ALIVE, UPDATED, CLEARED };
  // `cards` se schimba doar cand o imagine a sosit intreaga si corecta.
  Result packet(const uint8_t* d, size_t n, NavCards& cards) {
    if (n < 2) return NOTHING;
    uint8_t id = d[0], flags = d[1];
    if (id == CARD_PING) return ALIVE;
    if (id == CARD_CLEAR) {
      for (Card& c : cards.card) c.w = c.h = 0;
      id_ = 0;
      return CLEARED;
    }
    if (id > CARD_COUNT) return NOTHING;
    d += 2; n -= 2;
    if (flags & 1) {
      id_ = 0;
      if (n < 4) return NOTHING;
      w_ = d[0] << 8 | d[1]; h_ = d[2] << 8 | d[3];
      if (w_ > CARD_MAX[id - 1].w || h_ > CARD_MAX[id - 1].h) return NOTHING;
      id_ = id; pos_ = 0; d += 4; n -= 4;
    } else if (id != id_) {
      return NOTHING;
    }
    size_t total = (size_t)w_ * h_;
    for (; n; n--, d++) {
      size_t run = (*d & 63) + 1;
      if (pos_ + run > total) { id_ = 0; return NOTHING; }
      memset(tmp_ + pos_, *d >> 6, run);
      pos_ += run;
    }
    if (!(flags & 2)) return ALIVE;
    id_ = 0;
    if (pos_ != total) return NOTHING;
    Card& c = cards.card[id - 1];
    c.w = w_; c.h = h_;
    memcpy(c.px, tmp_, total);
    return UPDATED;
  }

 private:
  uint8_t tmp_[CARD_CAPACITY] = {};
  size_t pos_ = 0;
  uint16_t w_ = 0, h_ = 0;
  uint8_t id_ = 0;
};
