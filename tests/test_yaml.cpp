// Copyright (c) 2023 Petter Nilsson. MIT License. https://github.com/pettni/ezconfig

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "ezconfig/yaml.hpp"

using namespace ezconfig;

class TBase
{
public:
  virtual ~TBase()         = default;
  virtual std::string id() = 0;
};

struct Unregistered {};
static_assert(!yaml::SmartPointerEligible<Unregistered>);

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

template<>
struct YAML::convert<TDerived3>
{
  static bool decode(const YAML::Node & yaml, TDerived3 & obj)
  {
    obj.x = yaml["x"].as<int>();
    obj.y = yaml["y"].as<int>();
    return true;
  }
};

void register_types(yaml::Factory<TBase> & f)
{
  yaml::add_to<TDerived1, std::string>(f, "!d1");
  yaml::add_to<TDerived2, int>(f, "!d2");
  yaml::add_to<TDerived3>(f, "!d3");
}

namespace yaml_registration {

struct Value : TDerived2
{
  using TDerived2::TDerived2;
};

int registrations = 0;

void register_types(yaml::Factory<Value> & f)
{
  ++registrations;
  yaml::add_to<Value, int>(f, "!value");
}

struct RetryValue : TDerived2
{
  using TDerived2::TDerived2;
};

int attempts = 0;

void register_types(yaml::Factory<RetryValue> & f)
{
  ++attempts;
  yaml::add_to<RetryValue, int>(f, "!value");
  if (attempts == 1) { yaml::add_to<RetryValue, int>(f, "!value"); }
}

}  // namespace yaml_registration

TEST_CASE("YamlLazyRegistration")
{
  using namespace yaml_registration;
  const auto node = YAML::Load("!value 42");
  REQUIRE(registrations == 0);
  REQUIRE(yaml::create<Value>(node)->id() == "42");
  REQUIRE(registrations == 1);
  REQUIRE(yaml::create<Value>(node)->id() == "42");
  REQUIRE(node.as<std::unique_ptr<Value>>()->id() == "42");
  REQUIRE(node.as<std::shared_ptr<Value>>()->id() == "42");
  REQUIRE(registrations == 1);
}

TEST_CASE("YamlRegistrationRetry")
{
  using namespace yaml_registration;
  const auto node = YAML::Load("!value 42");
  REQUIRE_THROWS_AS(yaml::create<RetryValue>(node), std::logic_error);
  REQUIRE(attempts == 1);
  REQUIRE(yaml::create<RetryValue>(node)->id() == "42");
  REQUIRE(attempts == 2);
}

TEST_CASE("YamlLocalFactories")
{
  yaml::Factory<TBase> strings;
  yaml::Factory<TBase> integers;
  yaml::add_to<TDerived1, std::string>(strings, "!local");
  yaml::add_to<TDerived2, int>(integers, "!local");
  const auto node = YAML::Load("!local +42");
  REQUIRE(yaml::create_from(strings, node)->id() == "+42");
  REQUIRE(yaml::create_from(integers, node)->id() == "42");
}

TEST_CASE("YamlCreate")
{
  auto d1 = yaml::create<TBase>(YAML::Load(R"(
!d1
hello
)"));
  REQUIRE(d1->id() == "hello");

  auto d2 = yaml::create<TBase>(YAML::Load(R"(
!d2
123
)"));
  REQUIRE(d2->id() == "123");
}

TEST_CASE("YamlCreateDirect")
{
  auto d3 = yaml::create<TBase>(YAML::Load("!d3 {x: 1, y: 2}"));
  REQUIRE(d3->id() == "3");
}

TEST_CASE("YamlMissingTag")
{
  for (const auto * input : {"42", "'quoted'", "null"}) {
    REQUIRE_THROWS_WITH(yaml::create<TBase>(YAML::Load(input)), Catch::Matchers::ContainsSubstring("Missing YAML tag"));
  }
}

TEST_CASE("YamlUnknownTag")
{
  const auto node = YAML::Load("\n  !unknown 123");
  REQUIRE_THROWS_AS(yaml::create<TBase>(node), std::runtime_error);
  REQUIRE_THROWS_WITH(
    yaml::create<TBase>(node), Catch::Matchers::ContainsSubstring("line 2, column 3: Could not find tag '!unknown'"));
}

TEST_CASE("YamlConversionError")
{
  const auto node = YAML::Load("!d3\nx: 1\ny: bad");
  try {
    yaml::create<TBase>(node);
    FAIL("Expected a conversion error");
  } catch (const YAML::Exception & e) {
    REQUIRE_THAT(e.what(), Catch::Matchers::ContainsSubstring("line 3, column 4: Could not decode YAML tag '!d3'"));
    REQUIRE_THROWS_AS(std::rethrow_if_nested(e), YAML::BadConversion);
  }

  const auto missing = YAML::Load("\n  !d3 {x: 1}");
  REQUIRE_THROWS_WITH(
    yaml::create<TBase>(missing),
    Catch::Matchers::ContainsSubstring("line 2, column 3: Could not decode YAML tag '!d3'"));
}

TEST_CASE("YamlCustomCreatorError")
{
  yaml::Factory<TBase> factory;
  factory.add(
    "!custom", [](const YAML::Node &) -> std::unique_ptr<TBase> { throw std::runtime_error("custom error"); });
  REQUIRE_THROWS_WITH(yaml::create_from(factory, YAML::Load("!custom 1")), "custom error");
}

TEST_CASE("YamlNestedFactoryError")
{
  const Factory<TBase> inner;
  yaml::Factory<TBase> outer;
  const auto node = YAML::Load("bad");
  outer.add(node.Tag(), [&](const YAML::Node & y) { return inner.create(y.Scalar()); });

  REQUIRE_THROWS_WITH(
    yaml::create_from(outer, node),
    Catch::Matchers::StartsWith("No tags registered for this factory. Cannot create tag 'bad'"));
}

TEST_CASE("YamlInvalidTag")
{
  yaml::Factory<TBase> f;
  REQUIRE_THROWS_AS((yaml::add_to<TDerived1, std::string>(f, "d3")), std::logic_error);
  REQUIRE_THROWS_AS((yaml::add_to<TDerived1, std::string>(f, "!")), std::logic_error);
}

TEST_CASE("YamlAsUnique")
{
  std::string yaml_str{
    R"(
!d1
hallo
)"};
  auto d1 = YAML::Load(yaml_str).as<std::unique_ptr<TBase>>();
  REQUIRE(d1->id() == "hallo");
}

TEST_CASE("YamlAsShared")
{
  std::string yaml_str{
    R"(
!d1
hallo
)"};
  auto d1 = YAML::Load(yaml_str).as<std::shared_ptr<TBase>>();
  REQUIRE(d1->id() == "hallo");
}

TEST_CASE("YamlAsVector")
{
  std::string yaml_str{
    R"(
- !d1
  hello
- !d1
  holla
- !d2
  4321234
)"};
  const auto vec = YAML::Load(yaml_str).as<std::vector<std::shared_ptr<TBase>>>();
  REQUIRE(vec.size() == 3);
  REQUIRE(vec[0]->id() == "hello");
  REQUIRE(vec[1]->id() == "holla");
  REQUIRE(vec[2]->id() == "4321234");
}
