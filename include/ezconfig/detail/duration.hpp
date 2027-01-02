// Copyright (c) 2023 Petter Nilsson. MIT License. https://github.com/pettni/ezconfig

#pragma once

#include <charconv>
#include <chrono>
#include <cstdint>
#include <limits>
#include <ratio>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>

namespace ezconfig::detail {

struct DurationError : std::runtime_error
{ using std::runtime_error::runtime_error; };

template<typename To, typename From>
To checked_duration_cast(From value)
{
  // duration_cast multiplies by the reduced numerator before dividing.
  constexpr auto factor = std::ratio_divide<typename From::period, typename To::period>::num;
  if (
    value.count() > std::numeric_limits<std::int64_t>::max() / factor
    || value.count() < std::numeric_limits<std::int64_t>::min() / factor) {
    throw DurationError("Duration conversion overflow");
  }
  return std::chrono::duration_cast<To>(value);
}

template<typename Duration>
Duration parse_duration(std::string_view text)
{
  const auto * first = text.data();
  const auto * end   = first + text.size();
  if (text.starts_with('+') && !text.starts_with("+-")) { ++first; }
  std::int64_t count;
  const auto [ptr, error] = std::from_chars(first, end, count);
  if (error != std::errc{}) { throw DurationError("Expected a signed 64-bit duration count"); }

  const auto cast = [count](auto period) {
    return checked_duration_cast<Duration>(std::chrono::duration<std::int64_t, decltype(period)>{count});
  };

  const std::string_view unit(ptr, end);
  if (unit == "h") { return cast(std::chrono::hours::period{}); }
  if (unit == "m") { return cast(std::chrono::minutes::period{}); }
  if (unit == "s") { return cast(std::chrono::seconds::period{}); }
  if (unit == "ms") { return cast(std::milli{}); }
  if (unit == "us") { return cast(std::micro{}); }
  if (unit == "ns") { return cast(std::nano{}); }
  throw DurationError("Expected duration unit h, m, s, ms, us, or ns");
}

template<typename Period>
std::string format_duration(std::chrono::duration<std::int64_t, Period> value)
{
  if constexpr (std::ratio_equal_v<Period, std::ratio<3600>>) {
    return std::to_string(value.count()) + "h";
  } else if constexpr (std::ratio_equal_v<Period, std::ratio<60>>) {
    return std::to_string(value.count()) + "m";
  } else if constexpr (std::ratio_equal_v<Period, std::ratio<1>>) {
    return std::to_string(value.count()) + "s";
  } else if constexpr (std::ratio_equal_v<Period, std::milli>) {
    return std::to_string(value.count()) + "ms";
  } else if constexpr (std::ratio_equal_v<Period, std::micro>) {
    return std::to_string(value.count()) + "us";
  } else if constexpr (std::ratio_equal_v<Period, std::nano>) {
    return std::to_string(value.count()) + "ns";
  } else {
    const auto ns       = checked_duration_cast<std::chrono::nanoseconds>(value);
    using ToNanoseconds = std::ratio_divide<Period, std::nano>;
    if (value.count() % ToNanoseconds::den != 0) {
      throw DurationError("Duration cannot be represented exactly in nanoseconds");
    }
    return std::to_string(ns.count()) + "ns";
  }
}

}  // namespace ezconfig::detail
