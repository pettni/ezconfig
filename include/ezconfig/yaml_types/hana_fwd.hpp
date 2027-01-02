// Copyright (c) 2023 Petter Nilsson. MIT License. https://github.com/pettni/ezconfig

#pragma once

#include <variant>

#include <boost/hana/concept/struct.hpp>

#include "../variant_hana_maps.hpp"
#include "detail/convert_fwd.hpp"

namespace YAML {

/**
 * @brief Convert a Boost.Hana struct to and from a YAML map.
 */
template<typename T>
  requires(boost::hana::Struct<T>::value)
struct convert<T>
{
  // Explicitly instantiating convert<T> must work for decode-only members.
  template<typename = void>
  static Node encode(const T & t);

  static bool decode(const Node & yaml, T & t);
};

/**
 * @brief Convert tagged std::variant<> to/from yaml.
 *
 * @ref ezconfig::variant_hana_maps must be specialized for std::variant<Ts...>, and the
 * yaml must contain a tag that matches a key in the map.
 */
template<typename... Ts>
struct convert<std::variant<Ts...>>
{
  static bool decode(const Node & yaml, std::variant<Ts...> & obj);

  template<typename = void>
  static Node encode(const std::variant<Ts...> & obj);
};

}  // namespace YAML
