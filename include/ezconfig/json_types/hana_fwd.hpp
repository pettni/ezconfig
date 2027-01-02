// Copyright (c) 2023 Petter Nilsson. MIT License. https://github.com/pettni/ezconfig

#pragma once

#include <boost/hana/concept/struct.hpp>
#include <nlohmann/json_fwd.hpp>

template<typename T>
  requires(boost::hana::Struct<T>::value)
struct nlohmann::adl_serializer<T>
{
  template<typename Json, typename Value>
  static void to_json(Json & j, Value && value);

  template<typename Json>
  static void from_json(const Json & j, T & value);
};
