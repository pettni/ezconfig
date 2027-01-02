// Copyright (c) 2023 Petter Nilsson. MIT License. https://github.com/pettni/ezconfig

#pragma once

#include <variant>

#include <nlohmann/json.hpp>

#include "../variant_hana_maps.hpp"

template<typename... Ts>
  requires requires { ezconfig::variant_hana_maps<std::variant<Ts...>>::value; }
struct nlohmann::adl_serializer<std::variant<Ts...>>
{
  using Variant = std::variant<Ts...>;

  static void from_json(const json & j, Variant & obj)
  {
    if (!j.is_object() || j.size() != 1 || j.begin().key().empty()) {
      throw json::type_error::create(302, "Expected a JSON object with exactly one variant tag", &j);
    }
    const auto & tag = j.begin().key();
    const bool valid = ezconfig::detail::visit_variant_tag<Ts...>(
      "!" + tag, [&]<typename T> { obj.template emplace<T>(j.begin().value().get<T>()); });
    if (!valid) { throw json::type_error::create(302, "Unknown or ambiguous variant tag '" + tag + "'", &j); }
  }

  static void to_json(json & j, const Variant & obj)
  {
    const auto tag = ezconfig::detail::variant_tag(obj);
    if (tag.size() < 2 || tag.front() != '!') {
      throw json::type_error::create(302, "Expected a unique local tag for the variant alternative", &j);
    }
    const bool valid = ezconfig::detail::visit_variant_tag<Ts...>(
      tag, [&]<typename T> { j = json::object({{tag.substr(1), std::get<T>(obj)}}); });
    if (!valid) { throw json::type_error::create(302, "Expected a unique tag for the variant alternative", &j); }
  }
};
