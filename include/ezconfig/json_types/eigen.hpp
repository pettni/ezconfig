// Copyright (c) 2023 Petter Nilsson. MIT License. https://github.com/pettni/ezconfig

#pragma once

#include <cmath>
#include <limits>
#include <type_traits>
#include <utility>

#include <Eigen/Core>
#include <Eigen/Geometry>
#include <nlohmann/json.hpp>

namespace ezconfig::detail {

template<typename T>
nlohmann::json encode_eigen_scalar(const T & value)
{
  using nlohmann::json;
  if constexpr (std::is_floating_point_v<T>) {
    constexpr auto limit = static_cast<long double>(std::numeric_limits<json::number_float_t>::max());
    if (!std::isfinite(value) || std::abs(static_cast<long double>(value)) > limit) {
      throw json::out_of_range::create(406, "Expected a finite JSON number in range", nullptr);
    }
  }
  return value;
}

template<typename T>
T decode_eigen_scalar(const nlohmann::json & value)
{
  using nlohmann::json;
  if constexpr (std::is_floating_point_v<T>) {
    if (!value.is_number()) { throw json::type_error::create(302, "Expected a number", &value); }
    const auto number = value.get<long double>();
    if (!std::isfinite(number) || std::abs(number) > static_cast<long double>(std::numeric_limits<T>::max())) {
      throw json::out_of_range::create(406, "Expected a finite Eigen coefficient in range", &value);
    }
    return static_cast<T>(number);
  } else if constexpr (std::is_integral_v<T> && !std::is_same_v<T, bool>) {
    if (!value.is_number_integer()) { throw json::type_error::create(302, "Expected an integer", &value); }
    // std::in_range excludes plain char and the wide character types.
    using Integer   = std::conditional_t<std::is_signed_v<T>, std::make_signed_t<T>, std::make_unsigned_t<T>>;
    const bool fits = value.is_number_unsigned() ? std::in_range<Integer>(value.get<json::number_unsigned_t>())
                                                 : std::in_range<Integer>(value.get<json::number_integer_t>());
    if (!fits) { throw json::out_of_range::create(406, "Eigen coefficient out of range", &value); }
  }
  return value.get<T>();
}

}  // namespace ezconfig::detail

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

  static void to_json(json & j, const Matrix & obj)
  {
    using ezconfig::detail::encode_eigen_scalar;
    if (Cols != 1 && obj.rows() == 0) {
      throw json::type_error::create(302, "Cannot encode a matrix with no rows", &j);
    }
    j = json::array();
    if constexpr (Cols == 1) {
      for (Eigen::Index i = 0; i < obj.rows(); ++i) { j.push_back(encode_eigen_scalar(obj(i))); }
    } else {
      for (Eigen::Index i = 0; i < obj.rows(); ++i) {
        auto row = json::array();
        for (Eigen::Index k = 0; k < obj.cols(); ++k) { row.push_back(encode_eigen_scalar(obj(i, k))); }
        j.push_back(std::move(row));
      }
    }
  }

  static void from_json(const json & j, Matrix & obj)
  {
    using ezconfig::detail::decode_eigen_scalar;
    const auto & data = j.get_ref<const json::array_t &>();
    const auto rows   = static_cast<Eigen::Index>(data.size());
    if ((Rows != Eigen::Dynamic && rows != Rows) || (MaxRows != Eigen::Dynamic && rows > MaxRows)) {
      throw json::type_error::create(302, "Unexpected Eigen row count", &j);
    }
    Eigen::Index cols = 1;
    if constexpr (Cols != 1) {
      if (data.empty()) { throw json::type_error::create(302, "Expected a matrix with at least one row", &j); }
      cols = static_cast<Eigen::Index>(data.front().get_ref<const json::array_t &>().size());
      if ((Cols != Eigen::Dynamic && cols != Cols) || (MaxCols != Eigen::Dynamic && cols > MaxCols)) {
        throw json::type_error::create(302, "Unexpected Eigen column count", &j);
      }
      for (const auto & row : data) {
        if (!row.is_array() || row.size() != data.front().size()) {
          throw json::type_error::create(302, "Expected arrays of equal length", &row);
        }
      }
    }

    Matrix result(rows, cols);
    for (Eigen::Index i = 0; const auto & row : data) {
      if constexpr (Cols == 1) {
        result(i) = decode_eigen_scalar<T>(row);
      } else {
        for (Eigen::Index k = 0; const auto & value : row) { result(i, k++) = decode_eigen_scalar<T>(value); }
      }
      ++i;
    }
    obj = std::move(result);
  }
};

/// Convert an Eigen quaternion as an object with w, x, y and z coefficients, without normalization.
template<typename T, int Opts>
struct nlohmann::adl_serializer<Eigen::Quaternion<T, Opts>>
{
  using Quaternion = Eigen::Quaternion<T, Opts>;

  static void to_json(json & j, const Quaternion & obj)
  {
    using ezconfig::detail::encode_eigen_scalar;
    j = {
      {"w", encode_eigen_scalar(obj.w())},
      {"x", encode_eigen_scalar(obj.x())},
      {"y", encode_eigen_scalar(obj.y())},
      {"z", encode_eigen_scalar(obj.z())}};
  }

  static void from_json(const json & j, Quaternion & obj)
  {
    using ezconfig::detail::decode_eigen_scalar;
    obj = Quaternion{
      decode_eigen_scalar<T>(j.at("w")),
      decode_eigen_scalar<T>(j.at("x")),
      decode_eigen_scalar<T>(j.at("y")),
      decode_eigen_scalar<T>(j.at("z"))};
  }
};
