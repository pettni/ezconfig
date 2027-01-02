// Copyright (c) 2023 Petter Nilsson. MIT License. https://github.com/pettni/ezconfig

#pragma once

#include <string>
#include <string_view>
#include <variant>

#include <boost/hana/first.hpp>
#include <boost/hana/for_each.hpp>
#include <boost/hana/pair.hpp>
#include <boost/hana/second.hpp>
#include <boost/hana/tuple.hpp>
#include <boost/hana/type.hpp>

#include "meta.hpp"

namespace ezconfig {

/**
 * @brief Map YAML tags to variant alternatives. JSON uses the same tags without the leading !.
 *
 * @code
 * using MyVariant = std::variant<double, std::string, int>;
 *
 * template<>
 * struct ezconfig::variant_hana_maps<MyVariant>
 * {
 *   static constexpr auto value = boost::hana::make_tuple(
 *     boost::hana::make_pair("!double", boost::hana::type_c<double>),
 *     boost::hana::make_pair("!int", boost::hana::type_c<int>),
 *     boost::hana::make_pair("!string", boost::hana::type_c<std::string>));
 * };
 * @endcode
 */
template<typename T>
struct variant_hana_maps
{};

namespace detail {

// Several tags can decode to the same type, but writing requires a unique tag.
template<typename... Ts>
std::string variant_tag(const std::variant<Ts...> & obj)
{
  std::string tag;
  int matches = 0;
  boost::hana::for_each(variant_hana_maps<std::variant<Ts...>>::value, [&](const auto & entry) {
    const auto type = boost::hana::second(entry);
    using T         = typename decltype(type)::type;
    if (obj.index() == index_in_typepack<T, Ts...>()) {
      tag = boost::hana::first(entry);
      ++matches;
    }
  });
  return matches == 1 ? tag : std::string{};
}

template<typename... Ts, typename Action>
bool visit_variant_tag(std::string_view tag, Action action)
{
  if (tag.size() < 2 || tag.front() != '!') { return false; }

  const auto & map = variant_hana_maps<std::variant<Ts...>>::value;
  int matches      = 0;
  boost::hana::for_each(map, [&](const auto & entry) {
    if (boost::hana::first(entry) == tag) { ++matches; }
  });
  if (matches != 1) { return false; }

  bool found = false;
  boost::hana::for_each(map, [&](const auto & entry) {
    if (boost::hana::first(entry) != tag) { return; }
    const auto type = boost::hana::second(entry);
    using T         = typename decltype(type)::type;
    if constexpr (index_in_typepack<T, Ts...>() < sizeof...(Ts)) {
      action.template operator()<T>();
      found = true;
    }
  });
  return found;
}

}  // namespace detail
}  // namespace ezconfig
