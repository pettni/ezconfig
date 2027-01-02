// Copyright (c) 2023 Petter Nilsson. MIT License. https://github.com/pettni/ezconfig

#include <cstdint>
#include <optional>
#include <string>
#include <variant>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "ezconfig/json_types/variant.hpp"
#include "ezconfig/yaml_types/hana.hpp"
#include "ezconfig/yaml_types/stl.hpp"

namespace hana = boost::hana;
using nlohmann::json;

using Value = std::variant<int, std::string, std::monostate>;

template<>
struct ezconfig::variant_hana_maps<Value>
{
  static constexpr auto value = hana::make_tuple(
    hana::make_pair("!text", hana::type_c<std::string>), hana::make_pair("!number", hana::type_c<int>));
};

using Nested = std::variant<Value, std::vector<Value>>;

template<>
struct ezconfig::variant_hana_maps<Nested>
{
  static constexpr auto value = hana::make_tuple(
    hana::make_pair("!single", hana::type_c<Value>), hana::make_pair("!list", hana::type_c<std::vector<Value>>));
};

TEST_CASE("YAML and JSON variants share tags and round trip through text")
{
  const Nested values = std::vector<Value>{7, "7"};
  const auto yaml     = YAML::Load(YAML::Dump(YAML::Node(values)));
  REQUIRE(yaml.Tag() == "!list");
  REQUIRE(yaml[0].Tag() == "!number");
  REQUIRE(yaml[1].Tag() == "!text");
  REQUIRE(yaml.as<Nested>() == values);

  const auto input = json::parse(json(values).dump());
  REQUIRE(input == json::parse(R"({"list":[{"number":7},{"text":"7"}]})"));
  REQUIRE(input.get<Nested>() == values);
}

TEST_CASE("A YAML variant cannot overwrite a payload tag")
{
  const Nested single = Value{7};
  REQUIRE_THROWS_AS(YAML::Node(single), YAML::RepresentationException);
  REQUIRE(json::parse(json(single).dump()).get<Nested>() == single);
}

using Raw = std::variant<YAML::Node, std::optional<YAML::Node>, int, std::vector<std::uint8_t>>;

template<>
struct ezconfig::variant_hana_maps<Raw>
{
  static constexpr auto value = hana::make_tuple(
    hana::make_pair("!raw", hana::type_c<YAML::Node>),
    hana::make_pair("!maybe", hana::type_c<std::optional<YAML::Node>>),
    hana::make_pair("!bytes", hana::type_c<std::vector<std::uint8_t>>),
    hana::make_pair("tag:example.org,2002:number", hana::type_c<int>));
};

TEST_CASE("Tagging a YAML variant leaves the original node unchanged")
{
  const auto payload = YAML::Load("{key: 4}");
  const auto tag     = payload.Tag();
  const auto input   = YAML::Load(YAML::Dump(YAML::Node(Raw{payload})));
  REQUIRE(input.Tag() == "!raw");
  REQUIRE(payload.Tag() == tag);
  const auto output = YAML::Node(input.as<Raw>());
  REQUIRE(output.Tag() == "!raw");
  REQUIRE(output["key"].as<int>() == 4);
  REQUIRE(YAML::Node(Raw{std::optional<YAML::Node>{payload}}).Tag() == "!maybe");
  REQUIRE(payload.Tag() == tag);
  REQUIRE_THROWS_AS(YAML::Node(Raw{std::optional<YAML::Node>{}}), YAML::RepresentationException);
}

TEST_CASE("YAML variants preserve full tag URIs")
{
  const auto value = YAML::Load("!<tag:example.org,2002:number> 42").as<Raw>();
  REQUIRE(std::get<int>(value) == 42);
  REQUIRE(std::get<int>(YAML::Load(YAML::Dump(YAML::Node(value))).as<Raw>()) == 42);
}

TEST_CASE("Tagged YAML byte sequences keep their numeric values")
{
  const std::vector<std::uint8_t> bytes{49, 255};
  const auto decoded = YAML::Load(YAML::Dump(YAML::Node(Raw{bytes}))).as<Raw>();
  REQUIRE(std::get<std::vector<std::uint8_t>>(decoded) == bytes);
}

TEST_CASE("Variant reads require a single known tag and a matching payload")
{
  for (const auto * text : {"7", "!unknown 7", "!number bad"}) {
    CAPTURE(text);
    REQUIRE_THROWS_AS(YAML::Load(text).as<Value>(), YAML::BadConversion);
  }
  for (const auto * text :
       {"7", "[]", "{}", R"({"number":7,"text":"7"})", R"({"unknown":7})", R"({"!number":7})", R"({"number":"bad"})"}) {
    CAPTURE(text);
    REQUIRE_THROWS_AS(json::parse(text).get<Value>(), json::type_error);
  }
}

TEST_CASE("Variant writes reject unmapped alternatives")
{
  const Value value = std::monostate{};
  REQUIRE_THROWS_AS(YAML::Node(value), YAML::RepresentationException);
  REQUIRE_THROWS_AS(json(value), json::type_error);
}

using Ambiguous = std::variant<int, double, std::string>;

template<>
struct ezconfig::variant_hana_maps<Ambiguous>
{
  static constexpr auto value = hana::make_tuple(
    hana::make_pair("!number", hana::type_c<int>),
    hana::make_pair("!number", hana::type_c<double>),
    hana::make_pair("!text", hana::type_c<std::string>),
    hana::make_pair("!string", hana::type_c<std::string>));
};

TEST_CASE("Duplicate tags make both variant reads and writes ambiguous")
{
  Ambiguous value = 1;
  REQUIRE_FALSE(YAML::convert<Ambiguous>::decode(YAML::Load("!number 7"), value));
  REQUIRE_THROWS_AS(json::parse(R"({"number":7})").get_to(value), json::type_error);
  REQUIRE(value == Ambiguous{1});
  REQUIRE_THROWS_AS(YAML::Node(value), YAML::RepresentationException);
  REQUIRE_THROWS_AS(json(value), json::type_error);
}

TEST_CASE("Variant tag aliases can be read but have no unique spelling for writing")
{
  const Ambiguous value = "hello";
  REQUIRE(YAML::Load("!text hello").as<Ambiguous>() == value);
  REQUIRE(json::parse(R"({"string":"hello"})").get<Ambiguous>() == value);
  REQUIRE_THROWS_AS(YAML::Node(value), YAML::RepresentationException);
  REQUIRE_THROWS_AS(json(value), json::type_error);
}
