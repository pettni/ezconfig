// Copyright (c) 2023 Petter Nilsson. MIT License. https://github.com/pettni/ezconfig

#pragma once

#include <smooth/se2.hpp>
#include <smooth/se3.hpp>
#include <smooth/so2.hpp>
#include <smooth/so3.hpp>

#include "detail/convert_fwd.hpp"

namespace YAML {

/**
 * @brief Encode SO2 as an angle in radians and decode from YAML.
 *
 * Supported formats
 *
 * Format 1: <floating>   [angle in radians]
 *
 * Format 2:
 *   qw: <floating>
 *   qz: <floating>
 *
 * Format 3:
 *   w: <floating>
 *   z: <floating>
 */
template<typename T>
struct convert<smooth::SO2<T>>
{
  static bool decode(const Node & yaml, smooth::SO2<T> & obj);
  static Node encode(const smooth::SO2<T> & obj);
};

/**
 * @brief Encode SE2 with nested translation and orientation and decode from YAML.
 *
 * Supported formats
 *
 * Format 1:
 *   x: <floating>
 *   y: <floating>
 *   yaw: <floating>  [radians]
 *
 * Format 2:
 *   x: <floating>
 *   y: <floating>
 *   qw: <floating>
 *   qz: <floating>
 *
 * Format 3:
 *   translation: <vec2>
 *   orientation: <so2>
 */
template<typename T>
struct convert<smooth::SE2<T>>
{
  static bool decode(const Node & yaml, smooth::SE2<T> & obj);
  static Node encode(const smooth::SE2<T> & obj);
};

/**
 * @brief Encode SO3 as a quaternion with keys w, x, y, z and decode from YAML.
 *
 * Supported formats: same as Eigen quaternion.
 */
template<typename T>
struct convert<smooth::SO3<T>>
{
  static bool decode(const Node & yaml, smooth::SO3<T> & obj);
  static Node encode(const smooth::SO3<T> & obj);
};

/**
 * @brief Encode SE3 with nested translation and orientation and decode from YAML.
 *
 * Supported formats:
 *
 * Format 1:
 *
 *   translation: <vec3>
 *   orientation: <so3>
 *
 * Format 2:
 *   x: <floating>
 *   y: <floating>
 *   z: <floating>
 *   qw: <floating>
 *   qx: <floating>
 *   qy: <floating>
 *   qz: <floating>
 */
template<typename T>
struct convert<smooth::SE3<T>>
{
  static bool decode(const Node & yaml, smooth::SE3<T> & obj);
  static Node encode(const smooth::SE3<T> & obj);
};

}  // namespace YAML
