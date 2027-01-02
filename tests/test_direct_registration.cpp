// Copyright (c) 2023 Petter Nilsson. MIT License. https://github.com/pettni/ezconfig

#include "test_yaml_lib.hpp"

#include "ezconfig/json.hpp"
#include "ezconfig/yaml.hpp"

namespace mylib {
namespace {

class TDerived3 : public TBase
{
public:
  TDerived3() : m_x(0) {}
  TDerived3(int x) : m_x(x) {}

  virtual std::string id() { return std::to_string(m_x); }

private:
  int m_x;
};

void from_json(const nlohmann::json & input, TDerived3 & value)
{
  value = TDerived3{input.get<int>()};
}

}  // namespace
}  // namespace mylib

template<>
struct YAML::convert<mylib::TDerived3>
{
  static bool decode(const YAML::Node & y, mylib::TDerived3 & der3)
  {
    der3 = mylib::TDerived3{y.as<int>()};
    return true;
  }
};

EZ_YAML_REGISTER(mylib::TBase, "!d3", mylib::TDerived3);

EZ_JSON_REGISTER(mylib::TBase, "d3", mylib::TDerived3);

namespace {

struct NonVirtualBase {};

struct Value : NonVirtualBase
{
  explicit Value(int) {}
};

template<typename Base>
concept CanAddJsonValue =
  requires(ezconfig::json::Factory<Base> & f) { ezconfig::json::add_to<Value, int>(f, "value"); };

template<typename Base>
concept CanAddYamlValue =
  requires(ezconfig::yaml::Factory<Base> & f) { ezconfig::yaml::add_to<Value, int>(f, "!value"); };

static_assert(!CanAddJsonValue<NonVirtualBase>);
static_assert(!CanAddYamlValue<NonVirtualBase>);
static_assert(CanAddJsonValue<Value>);
static_assert(CanAddYamlValue<Value>);
static_assert(CanAddJsonValue<const Value>);
static_assert(CanAddYamlValue<const Value>);

}  // namespace
