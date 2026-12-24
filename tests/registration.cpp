// Copyright (c) 2023 Petter Nilsson. MIT License. https://github.com/pettni/ezconfig

#include "declaration.hpp"

using namespace ezconfig;

class TestDerived1 : public TestBase
{
public:
  virtual int id() { return 1; }
};

class TestDerived2 : public TestBase
{
public:
  virtual int id() { return 2; }
};

const Factory<TestBase> & test_factory()
{
  static const auto factory = [] {
    Factory<TestBase> f;
    f.add("d1", [] { return std::make_unique<TestDerived1>(); });
    f.add("d2", [] { return std::make_unique<TestDerived2>(); });
    return f;
  }();
  return factory;
}

const Factory<TestBase, int, std::string> & test_factory_with_args()
{
  static const auto factory = [] {
    Factory<TestBase, int, std::string> f;
    f.add("d1", [](int, std::string) { return std::make_unique<TestDerived1>(); });
    f.add("d2", [](int, std::string) { return std::make_unique<TestDerived2>(); });
    return f;
  }();
  return factory;
}
