// Copyright (c) 2023 Petter Nilsson. MIT License. https://github.com/pettni/ezconfig

#pragma once

#include <chrono>
#include <cstdint>

#include <nlohmann/json_fwd.hpp>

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

  static void from_json(const json & j, Duration & value);

  static void to_json(json & j, Duration value);
};
