// Copyright (c) 2023 Petter Nilsson. MIT License. https://github.com/pettni/ezconfig

#pragma once

#include <yaml-cpp/yaml.h>

#include "eigen.hpp"
#include "smooth_fwd.hpp"

namespace YAML {

template<typename T>
bool convert<smooth::SO2<T>>::decode(const Node & yaml, smooth::SO2<T> & obj)
{
  if (yaml.IsScalar()) {
    obj = smooth::SO2<T>(yaml.as<T>());
    return true;
  }
  if (!yaml.IsMap()) { return false; }

  const bool prefixed = yaml["qz"] || yaml["qw"];
  const auto z = yaml[prefixed ? "qz" : "z"];
  const auto w = yaml[prefixed ? "qw" : "w"];
  if (!z || !w) { return false; }
  const T sine = z.as<T>();
  const T cosine = w.as<T>();
  if (sine == 0 && cosine == 0) { return false; }
  obj = smooth::SO2<T>(sine, cosine);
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
  obj = smooth::SO3<T>(yaml.as<Eigen::Quaternion<T>>());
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
