// Copyright (c) 2023 Petter Nilsson. MIT License. https://github.com/pettni/ezconfig

#include <catch2/catch_test_macros.hpp>

#include "declaration.hpp"

using namespace ezconfig;

TEST_CASE("CreateWithoutArgs")
{
  auto d1 = test_factory().create("d1");
  auto d2 = test_factory().create("d2");

  REQUIRE(d1->id() == 1);
  REQUIRE(d2->id() == 2);
}

TEST_CASE("CreateWithArgs")
{
  auto d1 = test_factory_with_args().create("d1", 1, "hello");
  auto d2 = test_factory_with_args().create("d2", 1, "hello");

  REQUIRE(d1->id() == 1);
  REQUIRE(d2->id() == 2);
}

class TestDerived3 : public TestBase
{
public:
  virtual int id() { return 3; }
};

TEST_CASE("AddExisting")
{
  Factory<TestBase> factory;
  auto creator = [] { return std::make_unique<TestDerived3>(); };
  factory.add("d3", creator);
  REQUIRE_THROWS_AS(factory.add("d3", creator), std::logic_error);
}

TEST_CASE("TagsAreASortedSnapshot")
{
  Factory<TestBase> factory;
  REQUIRE(factory.tags().empty());
  auto creator = [] { return std::make_unique<TestDerived3>(); };
  factory.add("z", creator);
  const auto before = factory.tags();
  factory.add("a", creator);
  REQUIRE(before == std::vector<std::string>{"z"});
  REQUIRE(factory.tags() == std::vector<std::string>{"a", "z"});
}

TEST_CASE("CreateDoesNotExist") { REQUIRE_THROWS_AS(test_factory().create("d5"), std::runtime_error); }

TEST_CASE("CreateMany")
{
  ManyFactory<TestBase> factory;
  factory.add("many", [] {
    std::vector<std::unique_ptr<TestBase>> results;
    results.push_back(test_factory().create("d1"));
    results.push_back(test_factory().create("d2"));
    return results;
  });

  REQUIRE(factory.tags() == std::vector<std::string>{"many"});
  const auto results = factory.create("many");
  REQUIRE(results.size() == 2);
  REQUIRE(results[0]->id() == 1);
  REQUIRE(results[1]->id() == 2);
}
