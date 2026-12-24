// Copyright (c) 2023 Petter Nilsson. MIT License. https://github.com/pettni/ezconfig

#include <catch2/catch_test_macros.hpp>

#include "ezconfig/yaml.hpp"

using namespace ezconfig;

class TBase
{
public:
  virtual ~TBase()         = default;
  virtual std::string id() = 0;
};

EZ_YAML_DECLARE(TBase);
EZ_YAML_DEFINE(TBase);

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

EZ_YAML_REGISTER(TBase, "!d1", TDerived1, std::string);
EZ_YAML_REGISTER(TBase, "!d2", TDerived2, int);
EZ_YAML_REGISTER(TBase, "!d3", TDerived3);

namespace yaml_registration {

struct Value : TDerived2
{
  using TDerived2::TDerived2;
};

int registrations = 0;

void register_types(yaml::Factory<Value> & f)
{
  ++registrations;
  yaml::AddTo<Value, int>(f, "!value");
}

struct RetryValue : TDerived2
{
  using TDerived2::TDerived2;
};

int attempts = 0;

void register_types(yaml::Factory<RetryValue> & f)
{
  ++attempts;
  yaml::AddTo<RetryValue, int>(f, "!value");
  if (attempts == 1) { yaml::AddTo<RetryValue, int>(f, "!value"); }
}

}  // namespace yaml_registration

TEST_CASE("YamlLazyRegistration")
{
  using namespace yaml_registration;
  const auto node = YAML::Load("!value 42");
  REQUIRE(registrations == 0);
  REQUIRE(yaml::Create<Value>(node)->id() == "42");
  REQUIRE(registrations == 1);
  REQUIRE(yaml::Create<Value>(node)->id() == "42");
  REQUIRE(node.as<std::unique_ptr<Value>>()->id() == "42");
  REQUIRE(node.as<std::shared_ptr<Value>>()->id() == "42");
  REQUIRE(registrations == 1);
}

TEST_CASE("YamlRegistrationRetry")
{
  using namespace yaml_registration;
  const auto node = YAML::Load("!value 42");
  REQUIRE_THROWS_AS(yaml::Create<RetryValue>(node), std::logic_error);
  REQUIRE(attempts == 1);
  REQUIRE(yaml::Create<RetryValue>(node)->id() == "42");
  REQUIRE(attempts == 2);
}

TEST_CASE("YamlLocalFactories")
{
  yaml::Factory<TBase> strings;
  yaml::Factory<TBase> integers;
  yaml::AddTo<TDerived1, std::string>(strings, "!local");
  yaml::AddTo<TDerived2, int>(integers, "!local");
  const auto node = YAML::Load("!local +42");
  REQUIRE(yaml::CreateFrom(strings, node)->id() == "+42");
  REQUIRE(yaml::CreateFrom(integers, node)->id() == "42");
}

TEST_CASE("YamlCreate")
{
  auto d1 = yaml::Create<TBase>(YAML::Load(R"(
!d1
hello
)"));
  REQUIRE(d1->id() == "hello");

  auto d2 = yaml::Create<TBase>(YAML::Load(R"(
!d2
123
)"));
  REQUIRE(d2->id() == "123");
}

TEST_CASE("YamlCreateDirect")
{
  auto d3 = yaml::Create<TBase>(YAML::Load("!d3 {x: 1, y: 2}"));
  REQUIRE(d3->id() == "3");
}

TEST_CASE("YamlUnknownTag")
{
  const auto node = YAML::Load("!unknown 123");
  REQUIRE_THROWS_AS(yaml::Create<TBase>(node), std::logic_error);
}

TEST_CASE("YamlInvalidTag1")
{
  auto f = [] { yaml::Add<TBase, TDerived1, std::string>("d3"); };
  REQUIRE_THROWS_AS(f(), std::logic_error);
}

TEST_CASE("YamlInvalidTag2")
{
  auto f = [] { yaml::Add<TBase, TDerived1, std::string>("!"); };
  REQUIRE_THROWS_AS(f(), std::logic_error);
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
