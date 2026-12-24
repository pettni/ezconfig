// Copyright (c) 2023 Petter Nilsson. MIT License. https://github.com/pettni/ezconfig

#include "test_yaml_lib.hpp"

#include "ezconfig/json.hpp"
#include "ezconfig/yaml.hpp"

namespace mylib {
namespace {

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

}  // namespace
}  // namespace mylib

EZ_YAML_REGISTER(mylib::TBase, "!d1", mylib::TDerived1, std::string);
EZ_YAML_REGISTER(mylib::TBase, "!d2", mylib::TDerived2, int);

EZ_JSON_REGISTER(mylib::TBase, "d1", mylib::TDerived1, std::string);
