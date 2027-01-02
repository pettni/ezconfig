// Copyright (c) 2023 Petter Nilsson. MIT License. https://github.com/pettni/ezconfig

/**
 * @file
 * @brief Convert smooth rotations and poses to and from JSON.
 *
 * SO2 uses an angle in radians. SO3 uses a quaternion with keys w, x, y, z.
 * SE2 and SE3 use a translation array and a nested orientation.
 */

#pragma once

#include <nlohmann/json.hpp>

#include "../detail/smooth.hpp"
#include "eigen.hpp"
#include "smooth_fwd.hpp"

template<typename T>
void nlohmann::adl_serializer<smooth::SO2<T>>::from_json(const json & j, smooth::SO2<T> & obj)
{ obj = smooth::SO2<T>(ezconfig::detail::decode_eigen_scalar<T>(j)); }

template<typename T>
void nlohmann::adl_serializer<smooth::SO2<T>>::to_json(json & j, const smooth::SO2<T> & obj)
{
  if (!ezconfig::detail::is_unit_rotation(obj.coeffs())) {
    throw json::type_error::create(302, "Invalid SO2 rotation", &j);
  }
  j = obj.angle();
}

template<typename T>
void nlohmann::adl_serializer<smooth::SO3<T>>::from_json(const json & j, smooth::SO3<T> & obj)
{
  auto quat = j.get<Eigen::Quaternion<T>>();
  if (!ezconfig::detail::rescale_rotation(quat.coeffs())) {
    throw json::type_error::create(302, "Invalid SO3 rotation", &j);
  }
  obj = smooth::SO3<T>(quat);
}

template<typename T>
void nlohmann::adl_serializer<smooth::SO3<T>>::to_json(json & j, const smooth::SO3<T> & obj)
{
  if (!ezconfig::detail::is_unit_rotation(obj.coeffs())) {
    throw json::type_error::create(302, "Invalid SO3 rotation", &j);
  }
  j = Eigen::Quaternion<T>(obj.quat());
}

template<typename T>
void nlohmann::adl_serializer<smooth::SE2<T>>::from_json(const json & j, smooth::SE2<T> & obj)
{ obj = smooth::SE2<T>(j.at("orientation").get<smooth::SO2<T>>(), j.at("translation").get<Eigen::Vector2<T>>()); }

template<typename T>
void nlohmann::adl_serializer<smooth::SE2<T>>::to_json(json & j, const smooth::SE2<T> & obj)
{ j = {{"translation", Eigen::Vector2<T>(obj.r2())}, {"orientation", smooth::SO2<T>(obj.so2())}}; }

template<typename T>
void nlohmann::adl_serializer<smooth::SE3<T>>::from_json(const json & j, smooth::SE3<T> & obj)
{ obj = smooth::SE3<T>(j.at("orientation").get<smooth::SO3<T>>(), j.at("translation").get<Eigen::Vector3<T>>()); }

template<typename T>
void nlohmann::adl_serializer<smooth::SE3<T>>::to_json(json & j, const smooth::SE3<T> & obj)
{ j = {{"translation", Eigen::Vector3<T>(obj.r3())}, {"orientation", smooth::SO3<T>(obj.so3())}}; }
