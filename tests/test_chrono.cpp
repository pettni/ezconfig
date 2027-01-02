// Copyright (c) 2023 Petter Nilsson. MIT License. https://github.com/pettni/ezconfig

#include <chrono>
#include <cstdint>
#include <ratio>

#include <catch2/catch_test_macros.hpp>

#include "ezconfig/json_types/stl.hpp"
#include "ezconfig/yaml_types/stl.hpp"

using nlohmann::json;
using namespace std::chrono_literals;
using Tick = std::chrono::duration<std::int64_t, std::ratio<1, 60>>;

TEST_CASE("JSON durations round-trip through text with the expected suffix")
{
  const auto check = []<typename Duration>(Duration value, const char * expected) {
    const json encoded = value;
    REQUIRE(encoded == expected);
    REQUIRE(json::parse(encoded.dump()).get<Duration>() == value);
  };

  check(5h, "5h");
  check(-3min, "-3m");
  check(0s, "0s");
  check(40ms, "40ms");
  check(9us, "9us");
  check(std::chrono::nanoseconds::max(), "9223372036854775807ns");
  check(std::chrono::nanoseconds::min(), "-9223372036854775808ns");
  check(Tick{-3}, "-50000000ns");
}

TEST_CASE("JSON durations truncate fractional ticks toward zero")
{
  REQUIRE(json("+1500ms").get<std::chrono::seconds>() == 1s);
  REQUIRE(json("-1500ms").get<std::chrono::seconds>() == -1s);
  REQUIRE(json("-49999999ns").get<Tick>() == Tick{-2});
}

TEST_CASE("JSON durations require a signed 64-bit count and an adjacent unit")
{
  REQUIRE_THROWS_AS(json(5).get<std::chrono::seconds>(), json::type_error);
  for (const auto * text :
       {"", "+-5s", "5", "1.5s", "5 s", "5s ", "5d", "9223372036854775808ns", "-9223372036854775809ns"}) {
    CAPTURE(text);
    REQUIRE_THROWS_AS(json(text).get<std::chrono::nanoseconds>(), json::type_error);
  }
}

TEST_CASE("JSON durations reject overflow and inexact encoding")
{
  REQUIRE_THROWS_AS(json("9223372037s").get<std::chrono::nanoseconds>(), json::type_error);
  REQUIRE_THROWS_AS(json("-9223372037s").get<std::chrono::nanoseconds>(), json::type_error);
  REQUIRE_THROWS_AS(json(Tick{1}), json::type_error);
  REQUIRE_THROWS_AS(json(Tick{-1}), json::type_error);

  // The intermediate product overflows even though the final result would fit.
  REQUIRE_THROWS_AS(json(Tick{300'000'000'000}), json::type_error);
  REQUIRE_THROWS_AS(json("9223372036854775807ns").get<Tick>(), json::type_error);
}

TEST_CASE("YAML duration errors preserve their source marks")
{
  const auto node = YAML::Load("\n  9223372037s");
  try {
    node.as<std::chrono::nanoseconds>();
    FAIL("Expected duration conversion overflow");
  } catch (const YAML::ParserException & e) {
    REQUIRE(e.mark.line == node.Mark().line);
    REQUIRE(e.mark.column == node.Mark().column);
    REQUIRE(e.msg == "Duration conversion overflow");
  }

  try {
    YAML::Node(Tick{1});
    FAIL("Expected inexact duration encoding to fail");
  } catch (const YAML::RepresentationException & e) {
    REQUIRE(e.mark.is_null());
    REQUIRE(e.msg == "Duration cannot be represented exactly in nanoseconds");
  }
}
