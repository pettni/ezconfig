// Copyright (c) 2023 Petter Nilsson. MIT License. https://github.com/pettni/ezconfig

#pragma once

#include <Eigen/Core>
#include <Eigen/Geometry>

#include "detail/convert_fwd.hpp"

namespace YAML {

/**
 * @brief Decode an Eigen vector or matrix from YAML.
 *
 * A matrix is a sequence of rows. A column vector is a list, e.g. "[1, 2, 3]",
 * or, for vectors of size at most 3, a dictionary like
 * "{x: 1, y: 2, z: 3}".
 */
template<typename T, int Rows, int Cols, int Opts>
struct convert<Eigen::Matrix<T, Rows, Cols, Opts>>
{
  static bool decode(const Node & yaml, Eigen::Matrix<T, Rows, Cols, Opts> & obj);
};

/**
 * @brief Decode an Eigen quaternion from yaml.
 *
 * The YAML representation is a map with keys {w, x, y, z}, or with keys {qw, qx, qy, qz}.
 */
template<typename T, int Opts>
struct convert<Eigen::Quaternion<T, Opts>>
{
  static bool decode(const Node & yaml, Eigen::Quaternion<T, Opts> & obj);
};

}  // namespace YAML
