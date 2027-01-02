// Copyright (c) 2023 Petter Nilsson. MIT License. https://github.com/pettni/ezconfig

#pragma once

#include <string>

#include <yaml-cpp/yaml.h>

#include "../detail/duration.hpp"
#include "detail/encode.hpp"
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
    return ezconfig::detail::encode_yaml(*obj);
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

template<intmax_t Num, intmax_t Den>
bool convert<std::chrono::duration<int64_t, std::ratio<Num, Den>>>::decode(
  const Node & yaml, std::chrono::duration<int64_t, std::ratio<Num, Den>> & obj)
{
  using Duration = std::chrono::duration<int64_t, std::ratio<Num, Den>>;
  try {
    obj = ezconfig::detail::parse_duration<Duration>(yaml.Scalar());
  } catch (const ezconfig::detail::DurationError & e) {
    throw ParserException{yaml.Mark(), e.what()};
  }
  return true;
}

template<intmax_t Num, intmax_t Den>
Node convert<std::chrono::duration<int64_t, std::ratio<Num, Den>>>::encode(
  const std::chrono::duration<int64_t, std::ratio<Num, Den>> & obj)
{
  try {
    return Node(ezconfig::detail::format_duration(obj));
  } catch (const ezconfig::detail::DurationError & e) {
    throw RepresentationException{Mark::null_mark(), e.what()};
  }
}

}  // namespace YAML
