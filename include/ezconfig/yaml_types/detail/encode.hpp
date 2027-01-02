// Copyright (c) 2023 Petter Nilsson. MIT License. https://github.com/pettni/ezconfig

#pragma once

#include <type_traits>
#include <vector>

#include <yaml-cpp/yaml.h>

namespace ezconfig::detail {

template<typename T>
concept Byte = std::is_same_v<T, signed char> || std::is_same_v<T, unsigned char>;

template<typename T>
YAML::Node encode_yaml(const T & value)
{
  // yaml-cpp writes signed and unsigned bytes as characters but reads them as integers.
  if constexpr (Byte<T>) {
    return YAML::Node(static_cast<int>(value));
  } else {
    return YAML::Node(value);
  }
}

template<Byte T, typename Allocator>
YAML::Node encode_yaml(const std::vector<T, Allocator> & values)
{
  YAML::Node node(YAML::NodeType::Sequence);
  for (auto value : values) { node.push_back(static_cast<int>(value)); }
  return node;
}

}  // namespace ezconfig::detail
