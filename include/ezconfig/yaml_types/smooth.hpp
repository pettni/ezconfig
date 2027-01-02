// Copyright (c) 2023 Petter Nilsson. MIT License. https://github.com/pettni/ezconfig

#pragma once

#include <cmath>

#include <yaml-cpp/yaml.h>

#include "../detail/smooth.hpp"
#include "eigen.hpp"
#include "smooth_fwd.hpp"

namespace YAML {

template<typename T>
bool convert<smooth::SO2<T>>::decode(const Node & yaml, smooth::SO2<T> & obj)
{
  if (yaml.IsScalar()) {
    const T angle = yaml.as<T>();
    if (!std::isfinite(angle)) { return false; }
    obj = smooth::SO2<T>(angle);
    return true;
  }
  if (!yaml.IsMap()) { return false; }

  const bool prefixed = yaml["qz"] || yaml["qw"];
  const auto z        = yaml[prefixed ? "qz" : "z"];
  const auto w        = yaml[prefixed ? "qw" : "w"];
  if (!z || !w) { return false; }
  Eigen::Vector2<T> coeffs{z.as<T>(), w.as<T>()};
  if (!ezconfig::detail::rescale_rotation(coeffs)) { return false; }
  obj = smooth::SO2<T>(coeffs[0], coeffs[1]);
  return true;
}

template<typename T>
Node convert<smooth::SO2<T>>::encode(const smooth::SO2<T> & obj)
{
  if (!ezconfig::detail::is_unit_rotation(obj.coeffs())) {
    throw RepresentationException{Mark::null_mark(), "Invalid SO2 rotation"};
  }
  return Node(obj.angle());
}

template<typename T>
bool convert<smooth::SE2<T>>::decode(const Node & yaml, smooth::SE2<T> & obj)
{
  if (yaml["qw"] || yaml["w"]) {
    obj.so2() = yaml.as<smooth::SO2<T>>();
    obj.r2()  = yaml.as<Eigen::Vector2<T>>();
  } else if (yaml["yaw"]) {
    obj.so2() = yaml["yaw"].as<smooth::SO2<T>>();
    obj.r2()  = yaml.as<Eigen::Vector2<T>>();
  } else {
    obj.so2() = yaml["orientation"].as<smooth::SO2<T>>();
    obj.r2()  = yaml["translation"].as<Eigen::Vector2<T>>();
  }
  return true;
}

template<typename T>
Node convert<smooth::SE2<T>>::encode(const smooth::SE2<T> & obj)
{
  Node node;
  node["translation"] = Eigen::Vector2<T>(obj.r2());
  node["orientation"] = smooth::SO2<T>(obj.so2());
  return node;
}

template<typename T>
bool convert<smooth::SO3<T>>::decode(const Node & yaml, smooth::SO3<T> & obj)
{
  auto quat = yaml.as<Eigen::Quaternion<T>>();
  if (!ezconfig::detail::rescale_rotation(quat.coeffs())) { return false; }
  obj = smooth::SO3<T>(quat);
  return true;
}

template<typename T>
Node convert<smooth::SO3<T>>::encode(const smooth::SO3<T> & obj)
{
  if (!ezconfig::detail::is_unit_rotation(obj.coeffs())) {
    throw RepresentationException{Mark::null_mark(), "Invalid SO3 rotation"};
  }
  return Node(Eigen::Quaternion<T>(obj.quat()));
}

template<typename T>
bool convert<smooth::SE3<T>>::decode(const Node & yaml, smooth::SE3<T> & obj)
{
  if (yaml["qw"]) {
    obj.so3() = yaml.as<smooth::SO3<T>>();
    obj.r3()  = yaml.as<Eigen::Vector3<T>>();
  } else {
    obj.so3() = yaml["orientation"].as<smooth::SO3<T>>();
    obj.r3()  = yaml["translation"].as<Eigen::Vector3<T>>();
  }
  return true;
}

template<typename T>
Node convert<smooth::SE3<T>>::encode(const smooth::SE3<T> & obj)
{
  Node node;
  node["translation"] = Eigen::Vector3<T>(obj.r3());
  node["orientation"] = smooth::SO3<T>(obj.so3());
  return node;
}

}  // namespace YAML
