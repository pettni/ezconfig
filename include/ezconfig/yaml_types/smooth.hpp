// Copyright (c) 2023 Petter Nilsson. MIT License. https://github.com/pettni/ezconfig

#pragma once

#include <cmath>

#include <yaml-cpp/yaml.h>

#include "eigen.hpp"
#include "smooth_fwd.hpp"

namespace YAML {

namespace detail {

template<typename T, int N>
bool rescale_rotation(Eigen::Vector<T, N> & coeffs)
{
  if (!coeffs.allFinite()) { return false; }
  const T scale = coeffs.cwiseAbs().maxCoeff();
  if (scale == 0) { return false; }
  // Keep the sum of squares in range when smooth normalizes the coefficients.
  coeffs /= scale;
  return true;
}

}  // namespace detail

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
  if (!detail::rescale_rotation(coeffs)) { return false; }
  obj = smooth::SO2<T>(coeffs[0], coeffs[1]);
  return true;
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
bool convert<smooth::SO3<T>>::decode(const Node & yaml, smooth::SO3<T> & obj)
{
  auto quat = yaml.as<Eigen::Quaternion<T>>();
  if (!detail::rescale_rotation(quat.coeffs())) { return false; }
  obj = smooth::SO3<T>(quat);
  return true;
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

}  // namespace YAML
