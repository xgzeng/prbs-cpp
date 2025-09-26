#pragma once
#include <cstdint>

template <typename PRBS> class PrbsGenerater {
  using value_type = typename PRBS::value_type;

  // check PRBS::polynomial degree
  static_assert(PRBS::degree > 0 && PRBS::degree < (sizeof(value_type) * 8),
                "PRBS degree invalid");
  static_assert((PRBS::polynomial >> PRBS::degree) == 0x01,
                "PRBS polynomial x^degree term must be 1");
  static_assert((PRBS::polynomial & 0x01) == 0x01,
                "PRBS polynomial x^0 term must be 1");

public:
  PrbsGenerater(value_type seed) : lfsr_(seed) {
    if (lfsr_ == 0) {
      lfsr_ = 1; // LFSR cannot be all zero
    }
  }

  /// @return bit 0 is the next bit
  uint8_t NextBit() {
    value_type lsb = lfsr_ & 0x01;
    lfsr_ >>= 1;
#if 0
    // default slow implementation
    if (lsb) {
      lfsr_ ^= (PRBS::polynomial >> 1);
    }
#else // fast implementation without branch, +25% performance
    value_type bits = 0 - ((int32_t)lsb); // extend lsb to 32bits 1 or 0
    lfsr_ ^= bits & (PRBS::polynomial >> 1);
#endif
    return (uint8_t)lsb;
  }

  uint8_t NextByte() {
    uint8_t result = 0;
    for (int i = 0; i < 8; ++i) {
      result <<= 1;
      result |= NextBit();
    }
    return result;
  }

  value_type state() const { return lfsr_; }

private:
  value_type lfsr_;
};

// Some common prbs definitions

// PRBS5  x^5 + x^3 + 1
struct Prbs5 {
  using value_type = uint8_t;
  static constexpr int degree = 5;
  // (Binary Form w/o x0 Term)
  static constexpr value_type polynomial = 0b101001;
};

// PRBS7  x^7 + x^6 + 1
struct Prbs7 {
  using value_type = uint8_t;
  static constexpr int degree = 7;
  static constexpr value_type polynomial = 0b11000001;
};

// PRBS15 = x15 + x14 + 1
struct Prbs15 {
  using value_type = uint16_t;
  static constexpr int degree = 15;
  static constexpr value_type polynomial = 0b1100000000000001;
};

// PRBS31 = x^31 + x^28 + 1
struct Prbs31 {
  using value_type = uint32_t;
  static constexpr int degree = 31;
  static constexpr value_type polynomial = 0x90000001;
};

using Prbs5Generater = PrbsGenerater<Prbs5>;
using Prbs7Generater = PrbsGenerater<Prbs7>;
using Prbs15Generater = PrbsGenerater<Prbs15>;
using Prbs31Generater = PrbsGenerater<Prbs31>;