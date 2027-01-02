// Copyright (c) 2023 Petter Nilsson. MIT License. https://github.com/pettni/ezconfig

#pragma once

#include <variant>

#include <nlohmann/json_fwd.hpp>

#include "../variant_hana_maps.hpp"

template<typename... Ts>
  requires requires { ezconfig::variant_hana_maps<std::variant<Ts...>>::value; }
struct nlohmann::adl_serializer<std::variant<Ts...>>
{
  using Variant = std::variant<Ts...>;

  template<typename Json>
  static void from_json(const Json & j, Variant & obj);

  template<typename Json>
  static void to_json(Json & j, const Variant & obj);
};
