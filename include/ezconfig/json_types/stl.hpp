// Copyright (c) 2023 Petter Nilsson. MIT License. https://github.com/pettni/ezconfig

#pragma once

#include <chrono>
#include <cstdint>

#include <nlohmann/json.hpp>

#include "../detail/duration.hpp"

/**
 * @brief Convert durations to and from JSON strings such as "-40ms".
 *
 * Use a signed 64-bit integer immediately followed by h, m, s, ms, us or ns.
 * Decoding truncates fractional ticks toward zero. Other periods encode as
 * nanoseconds only when the conversion is exact. Invalid strings, overflow
 * and inexact encoding throw nlohmann::json::type_error.
 */
template<typename Period>
struct nlohmann::adl_serializer<std::chrono::duration<std::int64_t, Period>>
{
  using Duration = std::chrono::duration<std::int64_t, Period>;

  static void from_json(const json & j, Duration & value)
  {
    try {
      value = ezconfig::detail::parse_duration<Duration>(j.get_ref<const json::string_t &>());
    } catch (const ezconfig::detail::DurationError & e) {
      throw json::type_error::create(302, e.what(), &j);
    }
  }

  static void to_json(json & j, Duration value)
  {
    try {
      j = ezconfig::detail::format_duration(value);
    } catch (const ezconfig::detail::DurationError & e) {
      throw json::type_error::create(302, e.what(), &j);
    }
  }
};
