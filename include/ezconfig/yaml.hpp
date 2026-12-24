// Copyright (c) 2023 Petter Nilsson. MIT License. https://github.com/pettni/ezconfig

#pragma once

#include <yaml-cpp/yaml.h>

#include "factory.hpp"

namespace ezconfig::yaml {

template<typename Base>
using Factory = ezconfig::Factory<Base, const YAML::Node &>;

/// Declare register_types in the base class namespace before the first conversion.
template<typename Base>
concept Registered = requires(Factory<Base> & f) { register_types(f); };

/// Decode the tagged node as Intermediate and use it to construct Derived.
template<typename Derived, typename Intermediate = Derived, typename Base>
void AddTo(Factory<Base> & factory, const std::string & tag)
{
  if (tag.size() < 2 || tag[0] != '!') { throw std::logic_error("yaml tag must start with !"); }
  factory.add(tag, [](const YAML::Node & y) { return std::make_unique<Derived>(y.as<Intermediate>()); });
}

template<typename Base>
std::unique_ptr<Base> CreateFrom(const Factory<Base> & factory, const YAML::Node & y)
{
  return factory.create(y.Tag(), y);
}

template<Registered Base>
std::unique_ptr<Base> Create(const YAML::Node & y)
{
  static const auto factory = [] {
    Factory<Base> f;
    register_types(f);
    return f;
  }();
  return CreateFrom(factory, y);
}

}  // namespace ezconfig::yaml

template<ezconfig::yaml::Registered Base>
struct YAML::convert<std::shared_ptr<Base>>
{
  static bool decode(const YAML::Node & y, std::shared_ptr<Base> & ptr)
  {
    ptr = ezconfig::yaml::Create<Base>(y);
    return true;
  }
};

template<ezconfig::yaml::Registered Base>
struct YAML::convert<std::unique_ptr<Base>>
{
  static bool decode(const YAML::Node & y, std::unique_ptr<Base> & ptr)
  {
    ptr = ezconfig::yaml::Create<Base>(y);
    return true;
  }
};
