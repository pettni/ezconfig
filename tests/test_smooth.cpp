// Copyright (c) 2023 Petter Nilsson. MIT License. https://github.com/pettni/ezconfig

#include <limits>
#include <utility>

#include <catch2/catch_test_macros.hpp>

#include "ezconfig/json_types/smooth.hpp"
#include "ezconfig/yaml_types/smooth.hpp"

using nlohmann::json;

template<typename T>
std::pair<YAML::Node, json> round_trip(const T & obj)
{
  const YAML::Node yaml = YAML::Load(YAML::Dump(YAML::Node(obj)));
  const json j          = json::parse(json(obj).dump());
  REQUIRE(yaml.as<T>().isApprox(obj));
  REQUIRE(j.get<T>().isApprox(obj));
  return {yaml, j};
}

TEST_CASE("smooth SO2 and SE2 write radians and a translation array")
{
  const smooth::SO2d rotation{-0.75};
  const auto [angle, jangle] = round_trip(rotation);
  REQUIRE(angle.as<double>() == rotation.angle());
  REQUIRE(jangle == rotation.angle());

  const smooth::SE2d pose{rotation, Eigen::Vector2d{1, -2}};
  const auto [yaml, j] = round_trip(pose);
  REQUIRE(yaml.size() == 2);
  REQUIRE(yaml["translation"].IsSequence());
  REQUIRE(yaml["orientation"].as<double>() == rotation.angle());
  REQUIRE(j == json{{"translation", {1, -2}}, {"orientation", jangle}});
}

TEST_CASE("smooth SO3 and SE3 write named quaternion coefficients and a translation array")
{
  const smooth::SO3d rotation{Eigen::Quaterniond{1, -2, 3, -4}};
  const auto [quat, jquat] = round_trip(rotation);
  const auto q             = rotation.quat();
  REQUIRE(quat.size() == 4);
  REQUIRE(quat["w"].as<double>() == q.w());
  REQUIRE(quat["x"].as<double>() == q.x());
  REQUIRE(quat["y"].as<double>() == q.y());
  REQUIRE(quat["z"].as<double>() == q.z());
  REQUIRE(jquat == json{{"w", q.w()}, {"x", q.x()}, {"y", q.y()}, {"z", q.z()}});

  const smooth::SE3d pose{rotation, Eigen::Vector3d{1, -2, 3}};
  const auto [yaml, j] = round_trip(pose);
  REQUIRE(yaml.size() == 2);
  REQUIRE(yaml["translation"].IsSequence());
  REQUIRE(yaml["orientation"]["w"].as<double>() == q.w());
  REQUIRE(j == json{{"translation", {1, -2, 3}}, {"orientation", jquat}});
}

TEST_CASE("smooth JSON safely normalizes large and small quaternions")
{
  const smooth::SO3d so3{Eigen::Quaterniond{0.6, 0, 0, 0.8}};
  REQUIRE(json::parse(R"({"w":3e200,"x":0,"y":0,"z":4e200})").get<smooth::SO3d>().isApprox(so3));
  REQUIRE(json::parse(R"({"w":3e-200,"x":0,"y":0,"z":4e-200})").get<smooth::SO3d>().isApprox(so3));
}

TEST_CASE("smooth JSON rejects invalid rotations and malformed poses")
{
  const double inf = std::numeric_limits<double>::infinity();
  REQUIRE_THROWS_AS(json(inf).get<smooth::SO2d>(), json::exception);
  REQUIRE_THROWS_AS(json(true).get<smooth::SO2d>(), json::exception);
  REQUIRE_THROWS_AS((json{{"w", 0}, {"x", 0}, {"y", 0}, {"z", 0}}.get<smooth::SO3d>()), json::exception);
  REQUIRE_THROWS_AS((json{{"w", 1}, {"x", inf}, {"y", 0}, {"z", 0}}.get<smooth::SO3d>()), json::exception);
  REQUIRE_THROWS_AS(json::parse(R"({"translation":[0],"orientation":0})").get<smooth::SE2d>(), json::exception);
  REQUIRE_THROWS_AS(json::parse(R"({"translation":[1,2,3]})").get<smooth::SE3d>(), json::exception);
}

TEST_CASE("smooth encoders reject invalid rotations even inside poses")
{
  auto pose2 = smooth::SE2d::Identity();
  pose2.so2().coeffs().setZero();
  REQUIRE_THROWS_AS(YAML::Node(pose2), YAML::RepresentationException);
  REQUIRE_THROWS_AS(json(pose2), json::exception);

  auto pose3             = smooth::SE3d::Identity();
  pose3.so3().quat().x() = std::numeric_limits<double>::quiet_NaN();
  REQUIRE_THROWS_AS(YAML::Node(pose3), YAML::RepresentationException);
  REQUIRE_THROWS_AS(json(pose3), json::exception);
}
