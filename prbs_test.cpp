#include "prbs.hpp"

#include <catch2/catch_test_macros.hpp>
#include <cstdlib>

// https://en.wikipedia.org/wiki/Pseudorandom_binary_sequence
// https://blog.kurttomlinson.com/posts/prbs-pseudo-random-binary-sequence
const int SEED = 1;

template <typename T> constexpr T pow2(T exp) { return T(0x01) << exp; }

TEST_CASE("PRBS7 Result") {
  Prbs7Generater gen(SEED);
  uint8_t bytes[] = {
      0b10000011, 0b00001010, 0b00111100, 0b10001011, 0b00111010, 0b10011111,
      0b01000011, 0b10001001, 0b00110110, 0b10110111, 0b10110001, 0b10100101,
      0b11011100, 0b11001010, 0b10111111, 0b10000001,
  };

  for (int i = 0; i < sizeof(bytes); ++i) {
    REQUIRE(bytes[i] == gen.NextByte());
  }
}

template <typename PRBS> typename PRBS::value_type PrbsPeriod() {
  typename PRBS::value_type seed = std::rand();
  if (seed == 0) {
    seed = 1; // LFSR cannot be all zero
  }
  // seed cannot large than max value
  seed = seed & ((1u << PRBS::degree) - 1);

  typename PRBS::value_type period = 0;
  PrbsGenerater<PRBS> generator(seed);
  do {
    ++period;
    generator.NextBit();
  } while (generator.state() != seed);
  return period;
}

struct InvalidPrbs31 {
  using value_type = uint32_t;
  static constexpr int degree = 31;
  static constexpr value_type polynomial = 0x90000101;
};

TEST_CASE("Common PRBS Periods") {
  REQUIRE(PrbsPeriod<Prbs5>() == (1u << 5) - 1);
  REQUIRE(PrbsPeriod<Prbs7>() == (1u << 7) - 1);
  REQUIRE(PrbsPeriod<Prbs15>() == (1u << 15) - 1);
  REQUIRE(PrbsPeriod<Prbs31>() == (1u << 31) - 1);

  // for invalid polynomial, the period is not maximum
  REQUIRE(PrbsPeriod<InvalidPrbs31>() != (1u << 31) - 1);
}
