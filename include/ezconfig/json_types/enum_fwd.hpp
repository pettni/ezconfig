// Copyright (c) 2023 Petter Nilsson. MIT License. https://github.com/pettni/ezconfig

#pragma once

#include <nlohmann/json_fwd.hpp>

#include "../meta.hpp"

namespace ezconfig::json {

/// Specialize in the enum's header before use. Include enum.hpp for conversions.
template<ScopedEnum T>
inline constexpr bool use_enum_names = false;

}  // namespace ezconfig::json

template<ezconfig::ScopedEnum T>
  requires ezconfig::json::use_enum_names<T>
struct nlohmann::adl_serializer<T>
{
  static void to_json(json & j, T value);

  static void from_json(const json & j, T & value);
};
