// Copyright (c) 2023 Petter Nilsson. MIT License. https://github.com/pettni/ezconfig

#pragma once

#include <Eigen/Core>
#include <Eigen/Geometry>

#include "detail/convert_fwd.hpp"

namespace YAML {

/**
 * @brief Convert an Eigen vector or matrix to and from YAML.
 *
 * Column vectors (Cols == 1) use a flat sequence, e.g. "[1, 2, 3]".
 * Decoding also accepts coordinate maps like "{x: 1, y: 2, z: 3}".
 * Other matrices use a nonempty sequence of rows. Encoding a matrix
 * with no rows throws RepresentationException.
 */
template<typename T, int Rows, int Cols, int Opts, int MaxRows, int MaxCols>
struct convert<Eigen::Matrix<T, Rows, Cols, Opts, MaxRows, MaxCols>>
{
  using Matrix = Eigen::Matrix<T, Rows, Cols, Opts, MaxRows, MaxCols>;
  static bool decode(const Node & yaml, Matrix & obj);
  static Node encode(const Matrix & obj);
};

/**
 * @brief Convert an Eigen quaternion to and from YAML.
 *
 * The map uses keys {w, x, y, z}. Decoding also accepts {qw, qx, qy, qz}.
 */
template<typename T, int Opts>
struct convert<Eigen::Quaternion<T, Opts>>
{
  static bool decode(const Node & yaml, Eigen::Quaternion<T, Opts> & obj);
  static Node encode(const Eigen::Quaternion<T, Opts> & obj);
};

}  // namespace YAML
