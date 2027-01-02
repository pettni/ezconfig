// Copyright (c) 2023 Petter Nilsson. MIT License. https://github.com/pettni/ezconfig

#include <catch2/catch_test_macros.hpp>

#include "ezconfig/json_types/enum.hpp"
#include "ezconfig/yaml_types/enum.hpp"

enum class Mode { slow = -1, fast = 7 };
enum class Numeric { seven = 7 };

template<>
inline constexpr bool ezconfig::json::use_enum_names<Mode> = true;

namespace custom {

enum class Power { off, on };

void to_json(nlohmann::json & j, Power power) { j = power == Power::on; }
void from_json(const nlohmann::json & j, Power & power) { power = j.get<bool>() ? Power::on : Power::off; }

}  // namespace custom

TEST_CASE("YAML round-trips scoped enum names")
{
  const auto node = YAML::Load(YAML::Dump(YAML::Node(Mode::fast)));
  REQUIRE(node.Scalar() == "fast");
  REQUIRE(node.as<Mode>() == Mode::fast);
}

TEST_CASE("YAML rejects unknown enum names, numbers and unnamed values")
{
  REQUIRE_THROWS_AS(YAML::Load("unknown").as<Mode>(), YAML::BadConversion);
  REQUIRE_THROWS_AS(YAML::Load("7").as<Mode>(), YAML::BadConversion);
  REQUIRE_THROWS_AS(YAML::Load("[fast]").as<Mode>(), YAML::BadConversion);
  REQUIRE_THROWS_AS(YAML::Node(static_cast<Mode>(0)), YAML::RepresentationException);
}

TEST_CASE("JSON round-trips opted-in scoped enum names")
{
  const auto text = nlohmann::json(Mode::slow).dump();
  REQUIRE(text == R"("slow")");
  REQUIRE(nlohmann::json::parse(text).get<Mode>() == Mode::slow);
}

TEST_CASE("JSON rejects unknown enum names, numbers and unnamed values")
{
  REQUIRE_THROWS_AS(nlohmann::json("unknown").get<Mode>(), nlohmann::json::type_error);
  REQUIRE_THROWS_AS(nlohmann::json("7").get<Mode>(), nlohmann::json::type_error);
  REQUIRE_THROWS_AS(nlohmann::json(7).get<Mode>(), nlohmann::json::type_error);
  REQUIRE_THROWS_AS(nlohmann::json(static_cast<Mode>(0)), nlohmann::json::type_error);
}

TEST_CASE("Other enums keep their numeric and handwritten JSON conversions")
{
  REQUIRE(nlohmann::json(Numeric::seven) == 7);
  REQUIRE(nlohmann::json(7).get<Numeric>() == Numeric::seven);
  REQUIRE(nlohmann::json(custom::Power::on) == true);
  REQUIRE(nlohmann::json(false).get<custom::Power>() == custom::Power::off);
}
