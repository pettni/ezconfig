// Copyright (c) 2023 Petter Nilsson. MIT License. https://github.com/pettni/ezconfig

#pragma once

#include <type_traits>

#include <boost/hana/at_key.hpp>
#include <boost/hana/for_each.hpp>
#include <boost/hana/keys.hpp>
#include <yaml-cpp/yaml.h>

#include "detail/encode.hpp"
#include "hana_fwd.hpp"

namespace YAML {

template<typename T>
  requires(boost::hana::Struct<T>::value)
template<typename>
Node convert<T>::encode(const T & t)
{
  Node yaml(NodeType::Map);
  boost::hana::for_each(boost::hana::keys(t), [&](auto key) {
    yaml[boost::hana::to<char const *>(key)] = ezconfig::detail::encode_yaml(boost::hana::at_key(t, key));
  });
  return yaml;
}

template<typename T>
  requires(boost::hana::Struct<T>::value)
bool convert<T>::decode(const Node & yaml, T & t)
{
  if (!yaml.IsMap()) { return false; }

  boost::hana::for_each(boost::hana::keys(t), [&](auto key) {
    using ValT                  = std::decay_t<decltype(boost::hana::at_key(t, key))>;
    char const * key_c          = boost::hana::to<char const *>(key);
    boost::hana::at_key(t, key) = yaml[key_c].template as<ValT>();
  });

  return true;
}

template<typename... Ts>
bool convert<std::variant<Ts...>>::decode(const Node & yaml, std::variant<Ts...> & obj)
{
  return ::ezconfig::detail::visit_variant_tag<Ts...>(
    yaml.Tag(), [&]<typename T> { obj.template emplace<T>(yaml.as<T>()); });
}

template<typename... Ts>
template<typename>
Node convert<std::variant<Ts...>>::encode(const std::variant<Ts...> & obj)
{
  const auto tag = ::ezconfig::detail::variant_tag(obj);
  Node node;
  const bool valid = ::ezconfig::detail::visit_variant_tag<Ts...>(
    tag, [&]<typename T> { node = ezconfig::detail::encode_yaml(std::get<T>(obj)); });
  if (!valid || tag == "?" || tag == "!") {
    throw RepresentationException(Mark::null_mark(), "Expected a unique tag for the variant alternative");
  }
  // yaml-cpp emits null without its tag, losing the active alternative.
  if (!node.IsDefined() || node.IsNull()) {
    throw RepresentationException(Mark::null_mark(), "Cannot tag a null YAML variant payload");
  }
  const auto & payload_tag = node.Tag();
  if (!payload_tag.empty() && payload_tag != "?" && payload_tag != "!" && payload_tag != tag) {
    throw RepresentationException(
      node.Mark(), "A YAML node can have only one tag. Payload already has '" + payload_tag + "'");
  }
  // A converter can return a handle to a node owned by the caller.
  auto tagged = Clone(node);
  tagged.SetTag(tag);
  return tagged;
}

}  // namespace YAML
