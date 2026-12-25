// Calculul vitezei si al distantei din impulsurile senzorului Hall.
// C++ pur, fara Arduino, ca sa poata fi testat pe PC.
#pragma once
#include <stdint.h>

constexpr uint8_t MAX_MAGNETS = 8;

struct WheelConfig {
  uint32_t circumferenceMm = 2110;  // ESTIMARE pentru 3.75-19: masoara roata!
  uint8_t magnets = 4;
  uint16_t maxKmh = 160;            // impulsurile mai rapide sunt paraziti
};

// Copie coerenta a starii scrise din intrerupere.
struct PulseSnapshot {
  uint32_t lastUs = 0;
  uint32_t revolutionUs = 0;  // suma ultimelor `intervals` intervale
  uint8_t intervals = 0;
  uint32_t pulses = 0;
};

class PulseCounter {
 public:
  void configure(const WheelConfig& c) {
    magnets_ = c.magnets < 1 ? 1 : (c.magnets > MAX_MAGNETS ? MAX_MAGNETS : c.magnets);
    // 1 mm/us = 3600 km/h
    minUs_ = (uint32_t)((uint64_t)c.circumferenceMm * 3600 / magnets_ / c.maxKmh);
    reset();
  }
  void reset() { have_ = false; n_ = 0; idx_ = 0; sum_ = 0; }

  // Se apeleaza din intrerupere. Intoarce false daca impulsul e respins.
  inline __attribute__((always_inline)) bool onPulse(uint32_t nowUs) {
    if (!have_) {
      have_ = true;
      last_ = nowUs;
      pulses_ = pulses_ + 1;
      return true;
    }
    uint32_t dt = nowUs - last_;  // corect si cand micros() trece prin zero
    if (dt < minUs_) return false;
    // Medie pe o rotatie completa: magnetii nu trebuie sa fie perfect echidistanti.
    if (n_ == magnets_) sum_ -= ring_[idx_]; else n_++;
    ring_[idx_] = dt;
    sum_ += dt;
    if (++idx_ >= magnets_) idx_ = 0;
    last_ = nowUs;
    pulses_ = pulses_ + 1;
    return true;
  }
  // Se apeleaza cu intreruperile oprite.
  PulseSnapshot snapshot() const {
    PulseSnapshot s;
    s.lastUs = last_; s.revolutionUs = sum_; s.intervals = n_; s.pulses = pulses_;
    return s;
  }

 private:
  uint32_t ring_[MAX_MAGNETS] = {};
  uint32_t last_ = 0, sum_ = 0, minUs_ = 0, pulses_ = 0;
  uint8_t n_ = 0, idx_ = 0, magnets_ = 1;
  bool have_ = false;
};

constexpr uint32_t STOP_TIMEOUT_US = 2000000;

inline float speedKmh(const PulseSnapshot& s, const WheelConfig& c, uint32_t nowUs) {
  uint32_t idle = nowUs - s.lastUs;
  if (s.intervals == 0 || idle >= STOP_TIMEOUT_US) return 0;
  float mmPerPulse = (float)c.circumferenceMm / c.magnets;
  float period = (float)s.revolutionUs / s.intervals;
  // La franare, lipsa impulsului inseamna ca viteza e cel mult aceasta.
  if ((float)idle > period) period = (float)idle;
  return mmPerPulse * 3600.0f / period;
}

// Kilometraj: total si partial, in mm, fara pierderi din rotunjire.
class Odometer {
 public:
  void load(uint64_t totalMm, uint64_t tripMm) {
    total_ = saved_ = totalMm; trip_ = tripMm;
  }
  void addPulses(uint32_t pulses, const WheelConfig& c) {
    uint64_t num = (uint64_t)pulses * c.circumferenceMm + rem_;
    uint64_t mm = num / c.magnets;
    rem_ = num % c.magnets;
    total_ += mm; trip_ += mm;
  }
  void resetTrip() { trip_ = 0; dirty_ = true; }
  uint64_t totalMm() const { return total_; }
  uint64_t tripMm() const { return trip_; }
  // Salvam la fiecare 500 m sau la oprire, ca sa nu uzam memoria flash.
  bool shouldSave(bool stopped) const {
    uint64_t d = total_ - saved_;
    return dirty_ || d >= 500000 || (stopped && d >= 10000);
  }
  void markSaved() { saved_ = total_; dirty_ = false; }

 private:
  uint64_t total_ = 0, trip_ = 0, saved_ = 0, rem_ = 0;
  bool dirty_ = false;
};
