// Copyright (c) 2023 Petter Nilsson. MIT License. https://github.com/pettni/ezconfig

#pragma once

#include <exception>

#include <yaml-cpp/yaml.h>

#include "factory.hpp"

/// Register a derived type at namespace scope in one implementation file.
#define EZ_YAML_REGISTER(Base, tag, ...) EZCONFIG_REGISTER(yaml, Base, tag, __VA_ARGS__)

namespace ezconfig::detail {

template<typename T>
T decode_yaml(const YAML::Node & y, const std::string & tag)
{
  try {
    return y.as<T>();
  } catch (const YAML::Exception & e) {
    const auto mark = e.mark.is_null() ? y.Mark() : e.mark;
    std::throw_with_nested(YAML::RepresentationException(mark, "Could not decode YAML tag '" + tag + "': " + e.msg));
  }
}

}  // namespace ezconfig::detail

namespace ezconfig::yaml {

template<typename Base>
using Factory = ezconfig::Factory<Base, const YAML::Node &>;

/// Whether ezconfig provides YAML conversions for unique_ptr<Base> and shared_ptr<Base>.
template<typename Base>
concept SmartPointerEligible =
  requires(Factory<Base> & f) { register_types(f); } || std::has_virtual_destructor_v<Base>;

/// Decode the tagged node as Intermediate and use it to construct Derived.
template<typename Derived, typename Intermediate = Derived, typename Base>
  requires(std::is_same_v<std::remove_cv_t<Derived>, std::remove_cv_t<Base>> || std::has_virtual_destructor_v<Base>)
void add(Factory<Base> & factory, const std::string & tag)
{
  if (tag.size() < 2 || tag[0] != '!') { throw std::logic_error("yaml tag must start with !"); }
  factory.add(
    tag, [tag](const YAML::Node & y) { return std::make_unique<Derived>(detail::decode_yaml<Intermediate>(y, tag)); });
}

/// Return the sorted tags registered with the default YAML factory.
template<typename Base>
std::vector<std::string> tags()
{
  return detail::default_factory<Factory<Base>>().tags();
}

/// Create an object from a tagged YAML node using the supplied factory.
template<typename Base>
std::unique_ptr<Base> create(const Factory<Base> & factory, const YAML::Node & y)
{
  const auto & tag = y.Tag();
  try {
    return factory.create(tag, y);
  } catch (const detail::TagError & e) {
    // A registered creator may have failed a nested lookup.
    if (factory.contains(tag)) { throw; }
    const bool missing = tag.empty() || tag == "?" || tag == "!";
    throw YAML::RepresentationException(
      y.Mark(), missing ? "Missing YAML tag. Expected a tag such as !name." : e.what());
  }
}

/// Create an object using the default YAML factory.
template<typename Base>
std::unique_ptr<Base> create(const YAML::Node & y)
{ return ::ezconfig::yaml::create(detail::default_factory<Factory<Base>>(), y); }

}  // namespace ezconfig::yaml

template<ezconfig::yaml::SmartPointerEligible Base>
struct YAML::convert<std::shared_ptr<Base>>
{
  static bool decode(const YAML::Node & y, std::shared_ptr<Base> & ptr)
  {
    ptr = ezconfig::yaml::create<Base>(y);
    return true;
  }
};

template<ezconfig::yaml::SmartPointerEligible Base>
struct YAML::convert<std::unique_ptr<Base>>
{
  static bool decode(const YAML::Node & y, std::unique_ptr<Base> & ptr)
  {
    ptr = ezconfig::yaml::create<Base>(y);
    return true;
  }
};
