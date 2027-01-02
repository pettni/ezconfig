// Copyright (c) 2023 Petter Nilsson. MIT License. https://github.com/pettni/ezconfig

#pragma once

#include <charconv>
#include <limits>
#include <string>
#include <string_view>

#include <yaml-cpp/yaml.h>

#include "stl_fwd.hpp"

namespace YAML {

template<typename T>
bool convert<std::optional<T>>::decode(const Node & yaml, std::optional<T> & obj)
{
  if (yaml.IsNull()) {
    obj = std::nullopt;
  } else {
    obj = yaml.as<T>();
  }
  return true;
}

template<typename T>
Node convert<std::optional<T>>::encode(const std::optional<T> & obj)
{
  if (obj.has_value()) {
    return Node(*obj);
  } else {
    return Node(Null);
  }
}

template<typename K, typename V, typename C, typename A>
bool convert<std::unordered_map<K, V, C, A>>::decode(const Node & yaml, std::unordered_map<K, V, C, A> & obj)
{
  if (!yaml.IsMap()) { return false; }
  obj.clear();
  for (const auto & node : yaml) {
    if (!obj.emplace(node.first.as<K>(), node.second.as<V>()).second) {
      throw ParserException{node.first.Mark(), "Duplicate map key '" + Dump(node.first) + "'"};
    }
  }
  return true;
}

template<typename K, typename V, typename C, typename A>
Node convert<std::unordered_map<K, V, C, A>>::encode(const std::unordered_map<K, V, C, A> & obj)
{
  Node node(NodeType::Map);
  for (const auto & [key, val] : obj) { node.force_insert(key, val); }
  return node;
}

inline bool convert<std::filesystem::path>::decode(const Node & yaml, std::filesystem::path & obj)
{
  obj = yaml.as<std::string>();
  return true;
}

inline Node convert<std::filesystem::path>::encode(const std::filesystem::path & obj) { return Node(obj.string()); }

namespace detail {

// duration_cast multiplies by the reduced numerator before dividing.
template<typename To, typename From>
bool duration_cast_overflows(From value)
{
  constexpr auto factor = std::ratio_divide<typename From::period, typename To::period>::num;
  return value.count() > std::numeric_limits<int64_t>::max() / factor
         || value.count() < std::numeric_limits<int64_t>::min() / factor;
}

}  // namespace detail

template<intmax_t Num, intmax_t Den>
bool convert<std::chrono::duration<int64_t, std::ratio<Num, Den>>>::decode(
  const Node & yaml, std::chrono::duration<int64_t, std::ratio<Num, Den>> & obj)
{
  using Duration = std::chrono::duration<int64_t, std::ratio<Num, Den>>;
  const std::string_view text = yaml.Scalar();
  const auto * first = text.data();
  const auto * end = first + text.size();
  if (text.starts_with('+') && !text.starts_with("+-")) { ++first; }
  int64_t count;
  const auto [ptr, error] = std::from_chars(first, end, count);
  if (error != std::errc{}) { throw ParserException{yaml.Mark(), "Expected a signed 64-bit duration count"}; }

  const auto assign = [&](auto period) {
    const std::chrono::duration<int64_t, decltype(period)> value{count};
    if (detail::duration_cast_overflows<Duration>(value)) {
      throw ParserException{yaml.Mark(), "Duration conversion overflow"};
    }
    obj = std::chrono::duration_cast<Duration>(value);
  };

  const std::string_view unit(ptr, end);
  if (unit == "h") {
    assign(std::chrono::hours::period{});
  } else if (unit == "m") {
    assign(std::chrono::minutes::period{});
  } else if (unit == "s") {
    assign(std::chrono::seconds::period{});
  } else if (unit == "ms") {
    assign(std::milli{});
  } else if (unit == "us") {
    assign(std::micro{});
  } else if (unit == "ns") {
    assign(std::nano{});
  } else {
    throw ParserException{yaml.Mark(), "Expected duration unit h, m, s, ms, us, or ns"};
  }
  return true;
}

template<intmax_t Num, intmax_t Den>
Node convert<std::chrono::duration<int64_t, std::ratio<Num, Den>>>::encode(
  const std::chrono::duration<int64_t, std::ratio<Num, Den>> & obj)
{
  using R = std::ratio<Num, Den>;
  if constexpr (std::ratio_equal_v<R, std::ratio<3600>>) {
    return Node(std::to_string(obj.count()) + "h");
  } else if constexpr (std::ratio_equal_v<R, std::ratio<60>>) {
    return Node(std::to_string(obj.count()) + "m");
  } else if constexpr (std::ratio_equal_v<R, std::ratio<1>>) {
    return Node(std::to_string(obj.count()) + "s");
  } else if constexpr (std::ratio_equal_v<R, std::milli>) {
    return Node(std::to_string(obj.count()) + "ms");
  } else if constexpr (std::ratio_equal_v<R, std::micro>) {
    return Node(std::to_string(obj.count()) + "us");
  } else if constexpr (std::ratio_equal_v<R, std::nano>) {
    return Node(std::to_string(obj.count()) + "ns");
  } else {
    if (detail::duration_cast_overflows<std::chrono::nanoseconds>(obj)) {
      throw RepresentationException{Mark::null_mark(), "Duration conversion overflow"};
    }
    using ToNanoseconds = std::ratio_divide<R, std::nano>;
    if (obj.count() % ToNanoseconds::den != 0) {
      throw RepresentationException{Mark::null_mark(), "Duration cannot be represented exactly in nanoseconds"};
    }
    return Node(std::chrono::duration_cast<std::chrono::nanoseconds>(obj));
  }
}

}  // namespace YAML
