// Copyright (c) 2023 Petter Nilsson. MIT License. https://github.com/pettni/ezconfig

#pragma once

#include <cmath>

#include <Eigen/Core>

namespace ezconfig::detail {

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

template<typename T, int N>
bool is_unit_rotation(const Eigen::Vector<T, N> & coeffs)
{ return std::abs(coeffs.squaredNorm() - T(1)) <= Eigen::NumTraits<T>::dummy_precision(); }

}  // namespace ezconfig::detail
