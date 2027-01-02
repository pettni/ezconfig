// Copyright (c) 2023 Petter Nilsson. MIT License. https://github.com/pettni/ezconfig

#include <memory>
#include <optional>
#include <string>

#include <boost/hana/adapt_struct.hpp>
#include <catch2/catch_test_macros.hpp>

#include "ezconfig/json.hpp"
#include "ezconfig/json_types/hana.hpp"
#include "ezconfig/yaml.hpp"
#include "ezconfig/yaml_types/hana.hpp"
#include "ezconfig/yaml_types/stl.hpp"

namespace shapes {

struct Size
{
  int width;
  int height = 1;
};

void to_json(nlohmann::json & j, const Size & size) { j = {size.width, size.height}; }

struct Shape
{
  virtual ~Shape()         = default;
  virtual int area() const = 0;
};

struct Rectangle : Shape
{
  explicit Rectangle(Size s) : size(s) {}
  int area() const override { return size.width * size.height; }

  Size size;
};

struct Radius
{
  explicit Radius(int r) : value(r) {}
  int value;
};

void from_json(const nlohmann::json & j, Radius & radius) { j.get_to(radius.value); }

struct Id
{ int value; };

struct Circle
{
  Id id;
  Radius radius{1};
};

struct Empty
{};

}  // namespace shapes

template<>
struct nlohmann::adl_serializer<shapes::Id>
{
  static shapes::Id from_json(const json & j) { return {j.get<int>()}; }
};

BOOST_HANA_ADAPT_STRUCT(shapes::Size, width, height);
BOOST_HANA_ADAPT_STRUCT(shapes::Radius, value);
BOOST_HANA_ADAPT_STRUCT(shapes::Circle, id, radius);
BOOST_HANA_ADAPT_STRUCT(shapes::Empty);

EZ_JSON_REGISTER(shapes::Shape, "rectangle", shapes::Rectangle, shapes::Size);
EZ_YAML_REGISTER(shapes::Shape, "!rectangle", shapes::Rectangle, shapes::Size);

struct RetryConfig
{ std::optional<int> retries = 3; };

BOOST_HANA_ADAPT_STRUCT(RetryConfig, retries);

TEST_CASE("Hana structs require a JSON object or YAML map even without fields")
{
  REQUIRE_NOTHROW(YAML::Load("{}").as<shapes::Empty>());
  REQUIRE_THROWS_AS(YAML::Load("[]").as<shapes::Empty>(), YAML::BadConversion);
  REQUIRE_THROWS_AS(YAML::Load("42").as<shapes::Empty>(), YAML::BadConversion);
  REQUIRE_THROWS_AS(YAML::Load("null").as<shapes::Empty>(), YAML::BadConversion);
  REQUIRE_THROWS_AS(nlohmann::json::parse("null").get<shapes::Empty>(), nlohmann::json::type_error);
}

TEST_CASE("Hana YAML decoding requires defaulted fields and ignores extra keys")
{
  REQUIRE_THROWS_AS(YAML::Load("width: 3").as<shapes::Size>(), YAML::InvalidNode);
  REQUIRE(YAML::Load("{width: 3, height: 4, color: red}").as<shapes::Size>().height == 4);
}

template<typename Json>
void check_optional_fields()
{
  // Some 3.12 packages support optional decoding while the upstream tag only supports encoding.
  if constexpr (requires(const Json & input) { input.template get<std::optional<int>>(); }) {
    REQUIRE_THROWS_AS(Json::parse("{}").template get<RetryConfig>(), typename Json::out_of_range);
    REQUIRE(Json::parse(R"({"retries": null})").template get<RetryConfig>().retries == std::nullopt);
    REQUIRE(Json::parse(R"({"retries": 5})").template get<RetryConfig>().retries == 5);
  }
}

TEST_CASE("Hana decoders require an explicit null for an empty optional")
{
  REQUIRE_THROWS_AS(YAML::Load("{}").as<RetryConfig>(), YAML::InvalidNode);
  REQUIRE(YAML::Load("retries: null").as<RetryConfig>().retries == std::nullopt);
  REQUIRE(YAML::Load("retries: 5").as<RetryConfig>().retries == 5);

  check_optional_fields<nlohmann::json>();
}

TEST_CASE("JSON and YAML factories share a Hana adaptation")
{
  const auto json = nlohmann::json::parse(R"({"rectangle": {"height": 4, "width": 3, "color": "red"}})");
  const auto yaml = YAML::Load("!rectangle {width: 3, height: 4}");
  REQUIRE(json.get<std::unique_ptr<shapes::Shape>>()->area() == 12);
  REQUIRE(yaml.as<std::unique_ptr<shapes::Shape>>()->area() == 12);
}

TEST_CASE("Hana JSON decoding requires every adapted member")
{
  const nlohmann::json missing = {{"width", 3}};
  const nlohmann::json invalid = {{"width", 3}, {"height", "four"}};
  REQUIRE_THROWS_AS(missing.get<shapes::Size>(), nlohmann::json::out_of_range);
  REQUIRE_THROWS_AS(invalid.get<shapes::Size>(), nlohmann::json::type_error);
}

TEST_CASE("Empty Hana structs still require JSON objects")
{
  REQUIRE_NOTHROW(nlohmann::json::object().get<shapes::Empty>());
  REQUIRE_THROWS_AS(nlohmann::json::array().get<shapes::Empty>(), nlohmann::json::type_error);
  REQUIRE_THROWS_AS(nlohmann::json(1).get<shapes::Empty>(), nlohmann::json::type_error);
}

TEST_CASE("Hana supports value-returning and in-place JSON member converters")
{
  const nlohmann::json input = {{"id", 42}, {"radius", 5}};
  const auto circle          = input.get<shapes::Circle>();
  REQUIRE(circle.id.value == 42);
  REQUIRE(circle.radius.value == 5);
}

TEST_CASE("Hana preserves handwritten JSON encoders")
{
  const nlohmann::json input   = {{"width", 3}, {"height", 4}};
  const nlohmann::json encoded = input.get<shapes::Size>();
  REQUIRE(encoded == nlohmann::json::array({3, 4}));
}

namespace shapes {

struct Point
{
  int x, y;
  bool operator==(const Point &) const = default;
};

struct Segment
{
  Point start, end;
  bool operator==(const Segment &) const = default;
};

struct Drawing
{ std::unique_ptr<Shape> shape; };

struct FirstKey
{ std::string key; };

template<typename Json>
void from_json(const Json & j, FirstKey & value)
{ value.key = j.begin().key(); }

}  // namespace shapes

BOOST_HANA_ADAPT_STRUCT(shapes::Point, x, y);
BOOST_HANA_ADAPT_STRUCT(shapes::Segment, start, end);
BOOST_HANA_ADAPT_STRUCT(shapes::Drawing, shape);
BOOST_HANA_ADAPT_STRUCT(shapes::FirstKey, key);

// Explicit instantiation must not require an encoder for the polymorphic pointer.
template struct YAML::convert<shapes::Drawing>;
template struct nlohmann::adl_serializer<shapes::Drawing>;

TEST_CASE("Nested Hana structs round-trip through JSON and YAML text")
{
  const shapes::Segment segment{{1, 2}, {3, 4}};
  const auto json = nlohmann::json::parse(nlohmann::json(segment).dump());
  REQUIRE(json == nlohmann::json::parse(R"({"start":{"x":1,"y":2},"end":{"x":3,"y":4}})"));
  REQUIRE(json.get<shapes::Segment>() == segment);

  const auto yaml = YAML::Load(YAML::Dump(YAML::Node(segment)));
  REQUIRE(yaml.IsMap());
  REQUIRE(yaml["start"].IsMap());
  REQUIRE(yaml.as<shapes::Segment>() == segment);
}

TEST_CASE("Empty Hana structs encode as empty JSON objects and YAML maps")
{
  REQUIRE(nlohmann::json(shapes::Empty{}) == nlohmann::json::object());
  const auto yaml = YAML::Load(YAML::Dump(YAML::Node(shapes::Empty{})));
  REQUIRE(yaml.IsMap());
  REQUIRE(yaml.size() == 0);
}

TEST_CASE("Hana provides JSON encoding alongside a handwritten decoder")
{
  shapes::Radius radius{0};
  nlohmann::json(5).get_to(radius);
  REQUIRE(nlohmann::json(radius) == nlohmann::json{{"value", 5}});
}

TEST_CASE("Handwritten Hana decoders receive the original JSON object order")
{
  const auto input = nlohmann::ordered_json::parse(R"({"z":1,"a":2})");
  REQUIRE(input.get<shapes::FirstKey>().key == "z");
}

TEST_CASE("Hana structs can still contain decode-only members")
{
  const auto json = nlohmann::json::parse(R"({"shape":{"rectangle":{"width":3,"height":4}}})");
  const auto yaml = YAML::Load("shape: !rectangle {width: 3, height: 4}");
  REQUIRE(json.get<shapes::Drawing>().shape->area() == 12);
  REQUIRE(yaml.as<shapes::Drawing>().shape->area() == 12);
}
