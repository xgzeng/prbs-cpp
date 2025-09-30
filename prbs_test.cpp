#include "prbs.hpp"

#include <catch2/benchmark/catch_benchmark.hpp>
#include <catch2/catch_test_macros.hpp>

// https://en.wikipedia.org/wiki/Pseudorandom_binary_sequence
// https://blog.kurttomlinson.com/posts/prbs-pseudo-random-binary-sequence

TEST_CASE("Runtime poly_from_taps function") {
  // Test compile-time usage - PRBS7 uses uint8_t (degree 7 with tap at 6)
  constexpr auto poly7_ct = detail::poly_from_taps<uint8_t>({7, 6});
  static_assert(poly7_ct == PRBS_7::polynomial,
                "Compile-time poly_from_taps should match PRBS_7");

  // Test runtime usage
  auto poly7_rt = detail::poly_from_taps<uint8_t>({7, 6});
  REQUIRE(poly7_rt == PRBS_7::polynomial);

  // Test with PRBS8 - uses uint16_t (degree 8, taps at 6, 5, 4)
  constexpr auto poly8_ct = detail::poly_from_taps<uint16_t>({8, 6, 5, 4});
  static_assert(poly8_ct == PRBS_8::polynomial,
                "Compile-time poly_from_taps should match PRBS_8");

  auto poly8_rt = detail::poly_from_taps<uint16_t>({8, 6, 5, 4});
  REQUIRE(poly8_rt == PRBS_8::polynomial);

  // Test with PRBS16 - uses uint32_t (degree 16, taps at 15, 13, 4)
  constexpr auto poly16_ct = detail::poly_from_taps<uint32_t>({16, 15, 13, 4});
  static_assert(poly16_ct == PRBS_16::polynomial,
                "Compile-time poly_from_taps should match PRBS_16");

  auto poly16_rt = detail::poly_from_taps<uint32_t>({16, 15, 13, 4});
  REQUIRE(poly16_rt == PRBS_16::polynomial);
}

TEST_CASE("PRBS7 Result") {
  PrbsGenerater<PRBS_7> generator(1);
  uint8_t bytes[] = {
      0b10000011, 0b00001010, 0b00111100, 0b10001011, 0b00111010, 0b10011111,
      0b01000011, 0b10001001, 0b00110110, 0b10110111, 0b10110001, 0b10100101,
      0b11011100, 0b11001010, 0b10111111, 0b10000001,
  };

  for (int i = 0; i < sizeof(bytes); ++i) {
    REQUIRE(bytes[i] == generator.Next());
  }
}

TEST_CASE("Next supports wider integral types") {
  PrbsGenerater<PRBS_7> generator16(1);
  auto double_byte = generator16.Next<uint16_t>();

  PrbsGenerater<PRBS_7> baseline16(1);
  auto first = baseline16.Next();
  auto second = baseline16.Next();

  auto expected16 = static_cast<uint16_t>((static_cast<uint16_t>(first) << 8) |
                                          static_cast<uint16_t>(second));

  REQUIRE(double_byte == expected16);

  PrbsGenerater<PRBS_7> generator32(1);
  auto quad_byte = generator32.Next<uint32_t>();

  PrbsGenerater<PRBS_7> baseline32(1);
  uint32_t expected32 = 0;
  for (int i = 0; i < 4; ++i) {
    expected32 = (expected32 << 8) | static_cast<uint32_t>(baseline32.Next());
  }

  REQUIRE(quad_byte == expected32);

  PrbsGenerater<PRBS_7> generator_bool(1);
  PrbsGenerater<PRBS_7> baseline_bool(1);

  for (int i = 0; i < 16; ++i) {
    auto bool_value = generator_bool.Next<bool>();
    auto bit_value = baseline_bool.NextBit() != 0u;
    REQUIRE(bool_value == bit_value);
  }
}

TEST_CASE("PRBS_31 generation benchmark", "[benchmark]") {
  BENCHMARK_ADVANCED("Generate 1Mbit")(Catch::Benchmark::Chronometer meter) {
    PrbsGenerater<PRBS_31> generator(1);
    meter.measure([&] {
      for (std::size_t i = 0; i < 1'000'000; ++i) {
        generator.NextBit();
      }
    });
  };
}

template <typename PRBS> typename PRBS::value_type PrbsPeriod() {
  using value_type = typename PRBS::value_type;
  value_type seed = std::rand();
  if (seed == 0) {
    seed = 1; // LFSR cannot be all zero
  }
  // seed cannot large than max value
  seed = seed & ((value_type(1) << PRBS::degree) - 1);

  value_type period = 0;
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

TEST_CASE("Bruteforce PRBS Periods check") {
  REQUIRE(PrbsPeriod<InvalidPrbs31>() != (1u << 31) - 1);

  REQUIRE(PrbsPeriod<PRBS_2>() == (1u << 2) - 1);
  REQUIRE(PrbsPeriod<PRBS_3>() == (1u << 3) - 1);
  REQUIRE(PrbsPeriod<PRBS_4>() == (1u << 4) - 1);
  REQUIRE(PrbsPeriod<PRBS_5>() == (1u << 5) - 1);
  REQUIRE(PrbsPeriod<PRBS_6>() == (1u << 6) - 1);
  REQUIRE(PrbsPeriod<PRBS_7>() == (1u << 7) - 1);
  REQUIRE(PrbsPeriod<PRBS_8>() == (1u << 8) - 1);
  REQUIRE(PrbsPeriod<PRBS_9>() == (1u << 9) - 1);
  REQUIRE(PrbsPeriod<PRBS_10>() == (1u << 10) - 1);
  REQUIRE(PrbsPeriod<PRBS_11>() == (1u << 11) - 1);
  REQUIRE(PrbsPeriod<PRBS_12>() == (1u << 12) - 1);
  REQUIRE(PrbsPeriod<PRBS_13>() == (1u << 13) - 1);
  REQUIRE(PrbsPeriod<PRBS_14>() == (1u << 14) - 1);
  REQUIRE(PrbsPeriod<PRBS_15>() == (1u << 15) - 1);
  REQUIRE(PrbsPeriod<PRBS_16>() == (1u << 16) - 1);
  REQUIRE(PrbsPeriod<PRBS_17>() == (1u << 17) - 1);
  REQUIRE(PrbsPeriod<PRBS_18>() == (1u << 18) - 1);
  REQUIRE(PrbsPeriod<PRBS_19>() == (1u << 19) - 1);
  REQUIRE(PrbsPeriod<PRBS_20>() == (1u << 20) - 1);
  REQUIRE(PrbsPeriod<PRBS_21>() == (1u << 21) - 1);
  REQUIRE(PrbsPeriod<PRBS_22>() == (1u << 22) - 1);
  REQUIRE(PrbsPeriod<PRBS_23>() == (1u << 23) - 1);
  REQUIRE(PrbsPeriod<PRBS_24>() == (1u << 24) - 1);
  REQUIRE(PrbsPeriod<PRBS_25>() == (1u << 25) - 1);
  REQUIRE(PrbsPeriod<PRBS_26>() == (1u << 26) - 1);
  REQUIRE(PrbsPeriod<PRBS_27>() == (1u << 27) - 1);
  REQUIRE(PrbsPeriod<PRBS_28>() == (1u << 28) - 1);
  REQUIRE(PrbsPeriod<PRBS_29>() == (1u << 29) - 1);
  REQUIRE(PrbsPeriod<PRBS_30>() == (1u << 30) - 1);
  REQUIRE(PrbsPeriod<PRBS_31>() == (1u << 31) - 1);
  REQUIRE(PrbsPeriod<PRBS_32>() == (1ul << 32) - 1);

#if 0
  // tests that cost long time
  REQUIRE(PrbsPeriod<PRBS_33>() == (1ul << 33) - 1);
  REQUIRE(PrbsPeriod<PRBS_34>() == (1ul << 34) - 1);
#endif

#if 0
    // tests that never finish
   REQUIRE(PrbsPeriod<PRBS_63>() == (1ul << 63) - 1);
#endif
}
