// Copyright (c) 2023 Petter Nilsson. MIT License. https://github.com/pettni/ezconfig

#pragma once

#include <Eigen/Core>
#include <Eigen/Geometry>
#include <nlohmann/json_fwd.hpp>

/**
 * @brief Convert Eigen column vectors (Cols == 1) as flat arrays and other matrices as nonempty arrays of rows.
 *
 * Zero-row matrices have no first row to specify their width. Empty column
 * vectors and matrices with empty rows are supported.
 */
template<typename T, int Rows, int Cols, int Opts, int MaxRows, int MaxCols>
struct nlohmann::adl_serializer<Eigen::Matrix<T, Rows, Cols, Opts, MaxRows, MaxCols>>
{
  using Matrix = Eigen::Matrix<T, Rows, Cols, Opts, MaxRows, MaxCols>;

  static void to_json(json & j, const Matrix & obj);

  static void from_json(const json & j, Matrix & obj);
};

/// Convert an Eigen quaternion as an object with w, x, y and z coefficients, without normalization.
template<typename T, int Opts>
struct nlohmann::adl_serializer<Eigen::Quaternion<T, Opts>>
{
  using Quaternion = Eigen::Quaternion<T, Opts>;

  static void to_json(json & j, const Quaternion & obj);

  static void from_json(const json & j, Quaternion & obj);
};
