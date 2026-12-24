// Copyright (c) 2023 Petter Nilsson. MIT License. https://github.com/pettni/ezconfig

#pragma once

#include <nlohmann/json.hpp>

#include "factory.hpp"

namespace ezconfig::json {

template<typename Base>
using Factory = ezconfig::Factory<Base, const nlohmann::json &>;

/// Declare register_types in the base class namespace before the first conversion.
template<typename Base>
concept Registered = requires(Factory<Base> & f) { register_types(f); };

/// Decode the tagged value as Intermediate and use it to construct Derived.
template<typename Derived, typename Intermediate = Derived, typename Base>
void AddTo(Factory<Base> & factory, const std::string & tag)
{
  factory.add(tag, [](const nlohmann::json & j) { return std::make_unique<Derived>(j.get<Intermediate>()); });
}

template<typename Base>
std::unique_ptr<Base> CreateFrom(const Factory<Base> & factory, const nlohmann::json & json)
{
  if (!json.is_object() || json.size() != 1) {
    throw std::logic_error("Expected dictionary of size 1 of format {tag: object}");
  }
  return factory.create(json.begin().key(), json.begin().value());
}

template<Registered Base>
std::unique_ptr<Base> Create(const nlohmann::json & json)
{
  static const auto factory = [] {
    Factory<Base> f;
    register_types(f);
    return f;
  }();
  return CreateFrom(factory, json);
}

}  // namespace ezconfig::json

template<ezconfig::json::Registered Base>
struct nlohmann::adl_serializer<std::shared_ptr<Base>>
{
  static void from_json(const json & j, std::shared_ptr<Base> & ptr)
  {
    ptr = ezconfig::json::Create<Base>(j);
  }
};

template<ezconfig::json::Registered Base>
struct nlohmann::adl_serializer<std::unique_ptr<Base>>
{
  static void from_json(const json & j, std::unique_ptr<Base> & ptr)
  {
    ptr = ezconfig::json::Create<Base>(j);
  }
};
