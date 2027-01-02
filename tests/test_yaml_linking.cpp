// Copyright (c) 2023 Petter Nilsson. MIT License. https://github.com/pettni/ezconfig

#include <iostream>

#include <catch2/catch_test_macros.hpp>
#include <yaml-cpp/yaml.h>

#include "ezconfig/json.hpp"
#include "ezconfig/yaml.hpp"
#include "test_yaml_lib.hpp"

TEST_CASE("YamlCreateLinked")
{
  REQUIRE(ezconfig::yaml::tags<mylib::TBase>() == std::vector<std::string>{"!d1", "!d2", "!d3"});

  const auto y1 = YAML::Load(R"(
!d1
hello
)");

  auto d1 = ezconfig::yaml::create<mylib::TBase>(y1);
  REQUIRE(d1->id() == "hello");

  const auto y2 = YAML::Load(R"(
!d2
123
)");

  auto d2 = ezconfig::yaml::create<mylib::TBase>(y2);
  REQUIRE(d2->id() == "123");

  const auto y3 = YAML::Load(R"(
!d3
124
)");

  auto d3 = y3.as<std::shared_ptr<mylib::TBase>>();
  REQUIRE(d3->id() == "124");

  const auto y4 = YAML::Load(R"(
!d3
125
)");

  auto d4 = y4.as<std::unique_ptr<mylib::TBase>>();
  REQUIRE(d4->id() == "125");
}

TEST_CASE("JsonCreateLinked")
{
  REQUIRE(ezconfig::json::tags<mylib::TBase>() == std::vector<std::string>{"d1", "d3"});

  const nlohmann::json intermediate = {{"d1", "hello"}};
  REQUIRE(ezconfig::json::create<mylib::TBase>(intermediate)->id() == "hello");

  const nlohmann::json direct = {{"d3", 124}};
  REQUIRE(direct.get<std::shared_ptr<mylib::TBase>>()->id() == "124");
  REQUIRE(direct.get<std::unique_ptr<mylib::TBase>>()->id() == "124");
}
