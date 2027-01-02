// Copyright (c) 2023 Petter Nilsson. MIT License. https://github.com/pettni/ezconfig

#pragma once

#include <string>

#include <magic_enum/magic_enum.hpp>
#include <yaml-cpp/yaml.h>

#include "enum_fwd.hpp"

template<ezconfig::ScopedEnum T>
YAML::Node YAML::convert<T>::encode(T value)
{
  const auto name = magic_enum::enum_name(value);
  if (name.empty()) { throw RepresentationException(Mark::null_mark(), "Cannot encode unnamed enum value"); }
  return Node(std::string(name));
}

template<ezconfig::ScopedEnum T>
bool YAML::convert<T>::decode(const Node & yaml, T & obj)
{
  if (!yaml.IsScalar()) { return false; }
  const auto value = magic_enum::enum_cast<T>(yaml.Scalar());
  if (!value) { return false; }
  obj = *value;
  return true;
}
