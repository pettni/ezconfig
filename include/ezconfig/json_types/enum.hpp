// Copyright (c) 2023 Petter Nilsson. MIT License. https://github.com/pettni/ezconfig

/**
 * @file
 * @brief Read and write selected scoped enums as JSON strings with magic_enum.
 *
 * Opt in at global scope in the enum's header before any JSON conversion.
 * Leave enums with handwritten converters or numeric JSON representations
 * opted out. Unknown names, non-string inputs and values without a reflected
 * name throw nlohmann::json::type_error.
 *
 * @code
 * #include <ezconfig/json_types/enum.hpp>
 *
 * enum class Mode { slow, fast };
 * template<>
 * inline constexpr bool ezconfig::json::use_enum_names<Mode> = true;
 *
 * nlohmann::json j = Mode::fast;
 * auto mode = nlohmann::json::parse(j.dump()).get<Mode>();
 * @endcode
 */

#pragma once

#include <magic_enum/magic_enum.hpp>
#include <nlohmann/json.hpp>

#include "enum_fwd.hpp"

template<ezconfig::ScopedEnum T>
  requires ezconfig::json::use_enum_names<T>
void nlohmann::adl_serializer<T>::to_json(json & j, T value)
{
  const auto name = magic_enum::enum_name(value);
  if (name.empty()) { throw json::type_error::create(302, "Cannot encode unnamed enum value", &j); }
  j = name;
}

template<ezconfig::ScopedEnum T>
  requires ezconfig::json::use_enum_names<T>
void nlohmann::adl_serializer<T>::from_json(const json & j, T & value)
{
  const auto & name = j.get_ref<const json::string_t &>();
  const auto parsed = magic_enum::enum_cast<T>(name);
  if (!parsed) { throw json::type_error::create(302, "Unknown enum name '" + name + "'", &j); }
  value = *parsed;
}
