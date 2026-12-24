// Copyright (c) 2023 Petter Nilsson. MIT License. https://github.com/pettni/ezconfig

#pragma once

#include <nlohmann/json.hpp>

#include "factory.hpp"

/// Register a derived type at namespace scope in one implementation file.
#define EZ_JSON_REGISTER(Base, tag, ...) EZCONFIG_REGISTER(json, Base, tag, __VA_ARGS__)

namespace ezconfig::json {

template<typename Base>
using Factory = ezconfig::Factory<Base, const nlohmann::json &>;

template<typename Base>
concept Decodable = requires(Factory<Base> & f) { register_types(f); } || std::has_virtual_destructor_v<Base>;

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

template<typename Base>
std::unique_ptr<Base> Create(const nlohmann::json & json)
{
  return CreateFrom(detail::default_factory<Factory<Base>>(), json);
}

}  // namespace ezconfig::json

template<ezconfig::json::Decodable Base>
struct nlohmann::adl_serializer<std::shared_ptr<Base>>
{
  static void from_json(const json & j, std::shared_ptr<Base> & ptr)
  {
    ptr = ezconfig::json::Create<Base>(j);
  }
};

template<ezconfig::json::Decodable Base>
struct nlohmann::adl_serializer<std::unique_ptr<Base>>
{
  static void from_json(const json & j, std::unique_ptr<Base> & ptr)
  {
    ptr = ezconfig::json::Create<Base>(j);
  }
};
