// Copyright (c) 2023 Petter Nilsson. MIT License. https://github.com/pettni/ezconfig

#include <iostream>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "ezconfig/json.hpp"

using namespace ezconfig;

class TBase
{
public:
  virtual ~TBase()         = default;
  virtual std::string id() = 0;
};

struct Unregistered {};
static_assert(!json::SmartPointerEligible<Unregistered>);

class TDerived1 : public TBase
{
public:
  TDerived1(std::string x) : m_x(x) {}

  virtual std::string id() { return m_x; }

private:
  std::string m_x;
};

class TDerived2 : public TBase
{
public:
  TDerived2(int x) : m_x(x) {}

  virtual std::string id() { return std::to_string(m_x); }

private:
  int m_x;
};

struct TDerived3 : public TBase
{
  int x{};
  int y{};
  virtual std::string id() { return std::to_string(x + y); }
};

// conversion from json directly to Derived3
void from_json(const nlohmann::json & j, TDerived3 & p)
{
  j.at("x").get_to(p.x);
  j.at("y").get_to(p.y);
}

void register_types(json::Factory<TBase> & f)
{
  json::add_to<TDerived1, std::string>(f, "d1");
  json::add_to<TDerived2, int>(f, "d2");
  json::add_to<TDerived3>(f, "d3");
  f.add("hello", [](const nlohmann::json &) { return std::unique_ptr<TBase>{}; });
}

TEST_CASE("JsonCustomCreator")
{
  REQUIRE_FALSE(json::create<TBase>({{"hello", nullptr}}));
}

namespace json_registration {

struct Value : TDerived2
{
  using TDerived2::TDerived2;
};

int registrations = 0;

void register_types(json::Factory<Value> & f)
{
  ++registrations;
  json::add_to<Value, int>(f, "value");
}

struct RetryValue : TDerived2
{
  using TDerived2::TDerived2;
};

int attempts = 0;

void register_types(json::Factory<RetryValue> & f)
{
  ++attempts;
  json::add_to<RetryValue, int>(f, "value");
  if (attempts == 1) { json::add_to<RetryValue, int>(f, "value"); }
}

}  // namespace json_registration

TEST_CASE("JsonLazyRegistration")
{
  using namespace json_registration;
  const nlohmann::json input = {{"value", 42}};
  REQUIRE(registrations == 0);
  REQUIRE(input.get<std::unique_ptr<Value>>()->id() == "42");
  REQUIRE(registrations == 1);
  REQUIRE(json::create<Value>(input)->id() == "42");
  REQUIRE(input.get<std::shared_ptr<Value>>()->id() == "42");
  REQUIRE(registrations == 1);
}

TEST_CASE("JsonRegistrationRetry")
{
  using namespace json_registration;
  const nlohmann::json input = {{"value", 42}};
  REQUIRE_THROWS_WITH(json::create<RetryValue>(input), "Tag 'value' already present");
  REQUIRE(attempts == 1);
  REQUIRE(json::create<RetryValue>(input)->id() == "42");
  REQUIRE(attempts == 2);
}

TEST_CASE("JsonLocalFactories")
{
  json::Factory<TBase> strings;
  json::Factory<TBase> integers;
  json::add_to<TDerived1, std::string>(strings, "local");
  json::add_to<TDerived2, int>(integers, "local");
  const nlohmann::json text = {{"local", "hello"}};
  const nlohmann::json number = {{"local", 42}};
  REQUIRE(json::create_from(strings, text)->id() == "hello");
  REQUIRE(json::create_from(integers, number)->id() == "42");

  const auto array = nlohmann::json::array({42});
  REQUIRE_THROWS_AS(json::create_from(integers, array), std::runtime_error);
}

TEST_CASE("JsonCreateIntermediate")
{
  auto d1 = json::create<TBase>(nlohmann::json::parse(R"(
  {
    "d1": "hello"
  }
)"));
  REQUIRE(d1->id() == "hello");

  auto d2 = json::create<TBase>(nlohmann::json::parse(R"(
  {
    "d2": 123
  }
)"));
  REQUIRE(d2->id() == "123");
}

TEST_CASE("JsonCreateDirect")
{
  auto d3 = json::create<TBase>(nlohmann::json::parse(R"(
  {
    "d3": {
        "x": 1,
        "y": 2
    }
  }
)"));
  REQUIRE(d3->id() == "3");
}

TEST_CASE("JsonTooLong")
{
  const nlohmann::json input = {{"d1", "hello"}, {"d2", 123}};
  REQUIRE_THROWS_WITH(json::create<TBase>(input), Catch::Matchers::ContainsSubstring("object with 2 keys"));
}

TEST_CASE("JsonNotObject")
{
  const auto input = nlohmann::json::array({"hello"});
  REQUIRE_THROWS_WITH(json::create<TBase>(input), Catch::Matchers::ContainsSubstring("got array"));
}

TEST_CASE("JsonEmptyObject")
{
  const auto input = nlohmann::json::object();
  REQUIRE_THROWS_WITH(json::create<TBase>(input), Catch::Matchers::ContainsSubstring("object with 0 keys"));
}

TEST_CASE("JsonMissingTag")
{
  const nlohmann::json input = {{"", 42}};
  REQUIRE_THROWS_WITH(json::create<TBase>(input), Catch::Matchers::ContainsSubstring("Missing tag"));
}

TEST_CASE("JsonUnknownTag")
{
  const nlohmann::json input = {{"unknown", "hello"}};
  using Catch::Matchers::ContainsSubstring;
  REQUIRE_THROWS_WITH(
    json::create<TBase>(input), ContainsSubstring("Could not find tag 'unknown'") && ContainsSubstring("'d1'"));
}

TEST_CASE("JsonEmptyFactory")
{
  const json::Factory<TBase> factory;
  const nlohmann::json input = {{"d1", "hello"}};
  using Catch::Matchers::ContainsSubstring;
  REQUIRE_THROWS_WITH(
    json::create_from(factory, input),
    ContainsSubstring("No tags registered") && ContainsSubstring("'d1'") && ContainsSubstring("link the registration"));
}

TEST_CASE("JsonConversionError")
{
  const nlohmann::json input = {{"d3", {{"x", 1}}}};
  try {
    json::create<TBase>(input);
    FAIL("Expected a missing key error");
  } catch (const std::runtime_error & e) {
    REQUIRE_THAT(e.what(), Catch::Matchers::ContainsSubstring("'d3'") && Catch::Matchers::ContainsSubstring("'y'"));
    REQUIRE_THROWS_AS(std::rethrow_if_nested(e), nlohmann::json::out_of_range);
  }
}

TEST_CASE("JsonConstructorError")
{
  struct Throwing : TDerived2
  {
    explicit Throwing(int x) : TDerived2(x) { nlohmann::json::object().at("missing"); }
  };

  json::Factory<TBase> factory;
  json::add_to<Throwing, int>(factory, "throw");
  REQUIRE_THROWS_AS(json::create_from(factory, {{"throw", 1}}), nlohmann::json::out_of_range);
}

TEST_CASE("JsonAsUnique")
{
  std::string yaml_str{
    R"(
{"d1": "hello"}
)"};
  auto d1 = nlohmann::json::parse(yaml_str).get<std::unique_ptr<TBase>>();
  REQUIRE(d1->id() == "hello");
}

TEST_CASE("JsonAsShared")
{
  std::string yaml_str{
    R"(
{"d1": "hello"}
)"};
  auto d1 = nlohmann::json::parse(yaml_str).get<std::shared_ptr<TBase>>();
  REQUIRE(d1->id() == "hello");
}

TEST_CASE("JsonAsVector")
{
  std::string yaml_str{
    R"(
[
  {"d1": "hello"},
  {"d1": "holla"},
  {"d2": 4321234},
  {"d3": {"x": 12, "y": 15}}
]
)"};
  const auto vec = nlohmann::json::parse(yaml_str).get<std::vector<std::shared_ptr<TBase>>>();
  REQUIRE(vec.size() == 4);
  REQUIRE(vec[0]->id() == "hello");
  REQUIRE(vec[1]->id() == "holla");
  REQUIRE(vec[2]->id() == "4321234");
  REQUIRE(vec[3]->id() == "27");
}
