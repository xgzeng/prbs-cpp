#pragma once
#include <cstdint>
#include <initializer_list>
#include <stdexcept>
#include <type_traits>

template <typename PRBS> class PrbsGenerater {
  using value_type = typename PRBS::value_type;
  static_assert(std::is_unsigned<value_type>::value,
                "PRBS value_type must be unsigned integer");
  // check PRBS::polynomial degree
  static_assert(PRBS::degree > 0 && PRBS::degree < (sizeof(value_type) * 8),
                "PRBS degree invalid");
  static_assert((PRBS::polynomial >> PRBS::degree) == 0x01,
                "PRBS polynomial x^degree term must be 1");
  static_assert((PRBS::polynomial & 0x01) == 0x01,
                "PRBS polynomial x^0 term must be 1");

public:
  PrbsGenerater(value_type seed = 1u) : lfsr_(seed) {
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
    value_type bits = 0 - lsb; // extend lsb to 32bits 1 or 0
    lfsr_ ^= bits & (PRBS::polynomial >> 1);
#endif
    return (uint8_t)lsb;
  }

  template <typename OutputType = uint8_t>
  std::enable_if_t<std::is_integral_v<OutputType> &&
                       std::is_unsigned_v<OutputType> &&
                       !std::is_same_v<OutputType, bool>,
                   OutputType>
  Next() {
    OutputType result = 0;
    constexpr int bit_count = sizeof(OutputType) * 8;
    for (int i = 0; i < bit_count; ++i) {
      result <<= 1;
      result |= static_cast<OutputType>(NextBit());
    }
    return result;
  }

  template <typename OutputType>
  std::enable_if_t<std::is_same<OutputType, bool>::value, bool> Next() {
    return NextBit() != 0u;
  }

  value_type state() const { return lfsr_; }

private:
  value_type lfsr_;
};

namespace detail {

// Compute polynomial from taps at runtime or compile time
// VALUE_TYPE: the type to hold the polynomial value
// taps: initializer list of tap positions, e.g., {7, 6} or {8, 6, 5, 4}
// The first tap should be the highest degree term
template <typename VALUE_TYPE>
constexpr VALUE_TYPE poly_from_taps(std::initializer_list<int> taps) {
  VALUE_TYPE result = 0x01; // x^0 term (constant term)

  for (const auto &tap : taps) {
    result |= (VALUE_TYPE(1) << tap);
  }

  return result;
}

// Select the smallest unsigned value type capable of holding the polynomial
// (note: degree N requires N+1 bits for the x^N term and constant term).
template <int DEGREE> struct DefaultPrbsValueType {
  using type = std::conditional_t<
      (DEGREE <= 7), uint8_t,
      std::conditional_t<
          (DEGREE <= 15), uint16_t,
          std::conditional_t<(DEGREE <= 31), uint32_t,
                             std::conditional_t<(DEGREE <= 63), uint64_t,
                                                __uint128_t>>>>; // for DEGREE
                                                                 // up to 127
};

template <int DEGREE>
using DefaultPrbsValueTypeT = typename DefaultPrbsValueType<DEGREE>::type;

} // namespace detail

// Some well-known PRBS. See:
// https://www.digikey.jp/en/articles/use-readily-available-components-generate-binary-sequences-white-noise

template <int DEGREE, int... TAPS> struct PrbsDefinition {
  using value_type = detail::DefaultPrbsValueTypeT<DEGREE>;
  static constexpr int degree = DEGREE;
  static constexpr value_type polynomial =
      detail::poly_from_taps<value_type>({DEGREE, TAPS...});
};

using PRBS_2 = PrbsDefinition<2, 1>;
using PRBS_3 = PrbsDefinition<3, 2>;
using PRBS_4 = PrbsDefinition<4, 3>;
using PRBS_5 = PrbsDefinition<5, 3>;
using PRBS_6 = PrbsDefinition<6, 5>;
using PRBS_7 = PrbsDefinition<7, 6>;
using PRBS_8 = PrbsDefinition<8, 6, 5, 4>;
using PRBS_9 = PrbsDefinition<9, 5>;
using PRBS_10 = PrbsDefinition<10, 7>;
using PRBS_11 = PrbsDefinition<11, 9>;
using PRBS_12 = PrbsDefinition<12, 6, 4, 1>;
using PRBS_13 = PrbsDefinition<13, 4, 3, 1>;
using PRBS_14 = PrbsDefinition<14, 5, 3, 1>;
using PRBS_15 = PrbsDefinition<15, 14>;
using PRBS_16 = PrbsDefinition<16, 15, 13, 4>;
using PRBS_17 = PrbsDefinition<17, 14>;
using PRBS_18 = PrbsDefinition<18, 11>;
using PRBS_19 = PrbsDefinition<19, 6, 2, 1>;
using PRBS_20 = PrbsDefinition<20, 17>;
using PRBS_21 = PrbsDefinition<21, 19>;
using PRBS_22 = PrbsDefinition<22, 21>;
using PRBS_23 = PrbsDefinition<23, 18>;
using PRBS_24 = PrbsDefinition<24, 23, 22, 17>;
using PRBS_25 = PrbsDefinition<25, 22>;
using PRBS_26 = PrbsDefinition<26, 6, 2, 1>;
using PRBS_27 = PrbsDefinition<27, 5, 2, 1>;
using PRBS_28 = PrbsDefinition<28, 25>;
using PRBS_29 = PrbsDefinition<29, 27>;
using PRBS_30 = PrbsDefinition<30, 6, 4, 1>;
using PRBS_31 = PrbsDefinition<31, 28>;
using PRBS_32 = PrbsDefinition<32, 22, 2, 1>;

// not common long prbs
// correctness is not assured 
// x^33 + x^20 + 1
using PRBS_33 = PrbsDefinition<33, 20>;
// x^33 + x^13 + 1
using PRBS_33_1 = PrbsDefinition<33, 13>;
// x^34 + x^26 + x^2 + x + 1
using PRBS_34 = PrbsDefinition<34, 27, 2, 1>;
// x^63 + x + 1
using PRBS_63 = PrbsDefinition<63, 1>;
// x^64 + x^4 + x^3 + x + 1
using PRBS_64 = PrbsDefinition<64, 4, 3, 1>;