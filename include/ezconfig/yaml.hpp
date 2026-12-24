// Copyright (c) 2023 Petter Nilsson. MIT License. https://github.com/pettni/ezconfig

#pragma once

#include <yaml-cpp/yaml.h>

#include "factory.hpp"

/// Register a derived type at namespace scope in one implementation file.
#define EZ_YAML_REGISTER(Base, tag, ...) EZCONFIG_REGISTER(yaml, Base, tag, __VA_ARGS__)

namespace ezconfig::yaml {

template<typename Base>
using Factory = ezconfig::Factory<Base, const YAML::Node &>;

template<typename Base>
concept Decodable = requires(Factory<Base> & f) { register_types(f); } || std::has_virtual_destructor_v<Base>;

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

template<typename Base>
std::unique_ptr<Base> Create(const YAML::Node & y)
{
  return CreateFrom(detail::default_factory<Factory<Base>>(), y);
}

}  // namespace ezconfig::yaml

template<ezconfig::yaml::Decodable Base>
struct YAML::convert<std::shared_ptr<Base>>
{
  static bool decode(const YAML::Node & y, std::shared_ptr<Base> & ptr)
  {
    ptr = ezconfig::yaml::Create<Base>(y);
    return true;
  }
};

template<ezconfig::yaml::Decodable Base>
struct YAML::convert<std::unique_ptr<Base>>
{
  static bool decode(const YAML::Node & y, std::unique_ptr<Base> & ptr)
  {
    ptr = ezconfig::yaml::Create<Base>(y);
    return true;
  }
};
