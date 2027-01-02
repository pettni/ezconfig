// Copyright (c) 2023 Petter Nilsson. MIT License. https://github.com/pettni/ezconfig

#pragma once

#include <nlohmann/json.hpp>

#include "../detail/duration.hpp"
#include "stl_fwd.hpp"

template<typename Period>
void nlohmann::adl_serializer<std::chrono::duration<std::int64_t, Period>>::from_json(const json & j, Duration & value)
{
  try {
    value = ezconfig::detail::parse_duration<Duration>(j.get_ref<const json::string_t &>());
  } catch (const ezconfig::detail::DurationError & e) {
    throw json::type_error::create(302, e.what(), &j);
  }
}

template<typename Period>
void nlohmann::adl_serializer<std::chrono::duration<std::int64_t, Period>>::to_json(json & j, Duration value)
{
  try {
    j = ezconfig::detail::format_duration(value);
  } catch (const ezconfig::detail::DurationError & e) {
    throw json::type_error::create(302, e.what(), &j);
  }
}
