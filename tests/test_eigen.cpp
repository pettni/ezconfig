// Copyright (c) 2023 Petter Nilsson. MIT License. https://github.com/pettni/ezconfig

#include <cstdint>
#include <limits>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "ezconfig/json_types/eigen.hpp"
#include "ezconfig/yaml_types/eigen.hpp"

using nlohmann::json;

namespace {

template<typename T>
YAML::Node check_round_trip(const T & obj, const json & expected)
{
  const auto encoded = json::parse(json(obj).dump());
  REQUIRE(encoded == expected);
  REQUIRE(encoded.get<T>() == obj);

  const auto yaml = YAML::Load(YAML::Dump(YAML::Node(obj)));
  REQUIRE(yaml.as<T>() == obj);
  return yaml;
}

}  // namespace

TEST_CASE("Eigen column vectors use flat arrays")
{
  const auto vec  = YAML::Load("{z: 3, x: 1.125, y: -2}").as<Eigen::Vector3d>();
  const auto yaml = check_round_trip(vec, {1.125, -2, 3});
  REQUIRE(yaml.as<std::vector<double>>() == std::vector<double>{1.125, -2, 3});
  check_round_trip(Eigen::VectorXd(vec), {1.125, -2, 3});
  check_round_trip(Eigen::VectorXd{}, json::array());
}

TEST_CASE("Eigen byte coefficients round-trip as numbers")
{
  check_round_trip(Eigen::Vector2<std::uint8_t>{49, 255}, {49, 255});
  check_round_trip(Eigen::Vector2<std::int8_t>{-1, 49}, {-1, 49});
  REQUIRE(json::array({65}).get<Eigen::Matrix<char, 1, 1>>()(0) == 'A');
}

TEST_CASE("Eigen matrices use rows regardless of storage order")
{
  const Eigen::Matrix<int, 2, 3> mat{{1, 2, 3}, {4, 5, 6}};
  const json rows = {{1, 2, 3}, {4, 5, 6}};
  const auto yaml = check_round_trip(mat, rows);
  REQUIRE(yaml[0].as<std::vector<int>>() == std::vector<int>{1, 2, 3});
  REQUIRE(yaml[1].as<std::vector<int>>() == std::vector<int>{4, 5, 6});
  check_round_trip(Eigen::Matrix<int, 2, Eigen::Dynamic, Eigen::RowMajor>(mat), rows);
  check_round_trip(Eigen::Matrix<int, Eigen::Dynamic, 3>(mat), rows);
  check_round_trip(Eigen::RowVector3i{1, 2, 3}, {{1, 2, 3}});
  check_round_trip(Eigen::MatrixXi(Eigen::Vector2i{1, 2}), {{1}, {2}});
  check_round_trip(Eigen::MatrixXi(2, 0), {json::array(), json::array()});
}

TEST_CASE("Eigen quaternions keep the scalar first and preserve the coefficients")
{
  using Quaternion = Eigen::Quaternion<double, Eigen::DontAlign>;
  const auto quat  = YAML::Load("{qw: -4, qx: 1, qy: 2, qz: 3}").as<Quaternion>();
  const auto yaml  = check_round_trip(quat, {{"w", -4}, {"x", 1}, {"y", 2}, {"z", 3}});
  REQUIRE(yaml.size() == 4);
  REQUIRE(yaml["w"].as<double>() == -4);
  REQUIRE(yaml["x"].as<double>() == 1);
  REQUIRE(yaml["y"].as<double>() == 2);
  REQUIRE(yaml["z"].as<double>() == 3);
  const json missing = {{"w", 1}, {"x", 2}, {"y", 3}};
  REQUIRE_THROWS_AS(missing.get<Quaternion>(), json::out_of_range);
}

TEST_CASE("Eigen matrix conversion rejects shapes that cannot round-trip")
{
  const Eigen::MatrixXd empty(0, 3);
  REQUIRE_THROWS_AS(YAML::Node(empty), YAML::RepresentationException);
  REQUIRE_THROWS_AS(json(empty), json::type_error);
  REQUIRE_THROWS_AS(json::array().get<Eigen::MatrixXd>(), json::type_error);

  using FixedRows = Eigen::Matrix<int, 2, Eigen::Dynamic>;
  using FixedCols = Eigen::Matrix<int, Eigen::Dynamic, 3>;
  using Bounded   = Eigen::Matrix<int, Eigen::Dynamic, Eigen::Dynamic, 0, 2, 2>;
  const json row  = {{1, 2}};
  REQUIRE_THROWS_AS(row.get<FixedRows>(), json::type_error);
  REQUIRE_THROWS_AS(row.get<FixedCols>(), json::type_error);
  REQUIRE_THROWS_AS(row.get<Eigen::Vector3i>(), json::type_error);
  REQUIRE_THROWS_AS(json::parse("[[1, 2, 3]]").get<Bounded>(), json::type_error);
  REQUIRE_THROWS_AS(YAML::Load("[[1], [2], [3]]").as<Bounded>(), YAML::ParserException);
}

TEST_CASE("Invalid JSON leaves the destination matrix unchanged")
{
  const Eigen::MatrixXi original{{7, 8}, {9, 10}};
  auto matrix = original;
  for (const auto * input : {"{}", "[1,2]", "[[1],2]", "[[1],[2,3]]", "[[1,true]]", "[[1,2.5]]", "[[4294967296]]"}) {
    CAPTURE(input);
    REQUIRE_THROWS_AS(json::parse(input).get_to(matrix), json::exception);
    REQUIRE(matrix == original);
  }
}

TEST_CASE("Eigen rejects nonfinite JSON coefficients before they become null")
{
  const double inf = std::numeric_limits<double>::infinity();
  const Eigen::Vector2d vec{1, inf};
  const Eigen::Quaterniond quat{1, 2, 3, std::numeric_limits<double>::quiet_NaN()};
  REQUIRE_THROWS_AS(json(vec), json::out_of_range);
  REQUIRE_THROWS_AS(json(quat), json::out_of_range);
  REQUIRE_THROWS_AS(json::array({1, inf}).get<Eigen::Vector2d>(), json::out_of_range);
  REQUIRE_THROWS_AS(json::array({1, 1e80}).get<Eigen::Vector2f>(), json::out_of_range);
}
