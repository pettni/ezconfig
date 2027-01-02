// Copyright (c) 2023 Petter Nilsson. MIT License. https://github.com/pettni/ezconfig

#pragma once

#include <nlohmann/json_fwd.hpp>
#include <smooth/se2.hpp>
#include <smooth/se3.hpp>
#include <smooth/so2.hpp>
#include <smooth/so3.hpp>

template<typename T>
struct nlohmann::adl_serializer<smooth::SO2<T>>
{
  static void from_json(const json & j, smooth::SO2<T> & obj);

  static void to_json(json & j, const smooth::SO2<T> & obj);
};

template<typename T>
struct nlohmann::adl_serializer<smooth::SO3<T>>
{
  static void from_json(const json & j, smooth::SO3<T> & obj);

  static void to_json(json & j, const smooth::SO3<T> & obj);
};

template<typename T>
struct nlohmann::adl_serializer<smooth::SE2<T>>
{
  static void from_json(const json & j, smooth::SE2<T> & obj);

  static void to_json(json & j, const smooth::SE2<T> & obj);
};

template<typename T>
struct nlohmann::adl_serializer<smooth::SE3<T>>
{
  static void from_json(const json & j, smooth::SE3<T> & obj);

  static void to_json(json & j, const smooth::SE3<T> & obj);
};
