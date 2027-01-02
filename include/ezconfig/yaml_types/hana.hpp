// Copyright (c) 2023 Petter Nilsson. MIT License. https://github.com/pettni/ezconfig

#pragma once

#include <type_traits>

#include <boost/hana/at_key.hpp>
#include <boost/hana/first.hpp>
#include <boost/hana/for_each.hpp>
#include <boost/hana/keys.hpp>
#include <boost/hana/second.hpp>
#include <yaml-cpp/yaml.h>

#include "hana_fwd.hpp"

namespace YAML {

template<typename T>
  requires(boost::hana::Struct<T>::value)
template<typename>
Node convert<T>::encode(const T & t)
{
  Node yaml(NodeType::Map);
  boost::hana::for_each(
    boost::hana::keys(t), [&](auto key) { yaml[boost::hana::to<char const *>(key)] = boost::hana::at_key(t, key); });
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
Node convert<std::variant<Ts...>>::encode(const std::variant<Ts...> & obj)
{
  const auto tag = ::ezconfig::detail::variant_tag(obj);
  Node node;
  const bool valid = ::ezconfig::detail::visit_variant_tag<Ts...>(tag, [&]<typename T> {
    const auto & payload = std::get<T>(obj);
    if constexpr (std::is_same_v<T, Node>) {
      node = Clone(payload);  // A Node copy would also tag the caller's node.
    } else {
      node = payload;
    }
  });
  if (!valid) { throw RepresentationException(Mark::null_mark(), "Expected a unique tag for the variant alternative"); }
  const auto & payload_tag = node.Tag();
  if (!payload_tag.empty() && payload_tag != "?" && payload_tag != "!") {
    throw RepresentationException(
      node.Mark(), "A YAML node can have only one tag. Payload already has '" + payload_tag + "'");
  }
  node.SetTag(tag);
  return node;
}

}  // namespace YAML
