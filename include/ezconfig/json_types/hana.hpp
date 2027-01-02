// Copyright (c) 2023 Petter Nilsson. MIT License. https://github.com/pettni/ezconfig

/**
 * @file
 * @brief Convert JSON objects using the same Boost.Hana adaptation as YAML.
 *
 * Include this header before converting or registering the type. Encoding
 * writes every adapted member to an object, even for an empty struct.
 * Decoding requires an object with a key for each adapted member, even if
 * the member has a default value. Extra keys are ignored. Handwritten
 * to_json and from_json functions take precedence independently.
 *
 * @code
 * #include <boost/hana/adapt_struct.hpp>
 * #include <ezconfig/json_types/hana.hpp>
 * #include <ezconfig/yaml_types/hana.hpp>
 *
 * struct Size { int width, height; };
 * BOOST_HANA_ADAPT_STRUCT(Size, width, height);
 *
 * auto size_json = nlohmann::json::parse(R"({"width": 3, "height": 4})").get<Size>();
 * auto size_yaml = YAML::Load("{width: 3, height: 4}").as<Size>();
 * @endcode
 *
 * If Rectangle derives from Shape and takes a Size, register it in one
 * implementation file after the adaptation.
 * @code
 * #include <ezconfig/json.hpp>
 * #include <ezconfig/yaml.hpp>
 *
 * EZ_JSON_REGISTER(Shape, "rectangle", Rectangle, Size);
 * EZ_YAML_REGISTER(Shape, "!rectangle", Rectangle, Size);
 * @endcode
 */

#pragma once

#include <type_traits>
#include <utility>

#include <boost/hana/at_key.hpp>
#include <boost/hana/concept/struct.hpp>
#include <boost/hana/for_each.hpp>
#include <boost/hana/keys.hpp>
#include <nlohmann/json.hpp>

template<typename T>
  requires(boost::hana::Struct<T>::value)
struct nlohmann::adl_serializer<T>
{
  template<typename Json, typename Value>
  static void to_json(Json & j, Value && value)
  {
    if constexpr (requires { nlohmann::to_json(j, std::forward<Value>(value)); }) {
      nlohmann::to_json(j, std::forward<Value>(value));
    } else {
      j = Json::object();
      boost::hana::for_each(
        boost::hana::keys(value), [&](auto key) { j[key.c_str()] = boost::hana::at_key(value, key); });
    }
  }

  template<typename Json>
  static void from_json(const Json & j, T & value)
  {
    if constexpr (requires { nlohmann::from_json(j, value); }) {
      nlohmann::from_json(j, value);
    } else {
      j.template get_ref<const typename Json::object_t &>();
      boost::hana::for_each(boost::hana::keys(value), [&](auto key) {
        const auto & input = j.at(key.c_str());
        auto & field       = boost::hana::at_key(value, key);
        using Field        = std::remove_cvref_t<decltype(field)>;
        if constexpr (requires { field = input.template get<Field>(); }) {
          field = input.template get<Field>();
        } else {
          input.get_to(field);
        }
      });
    }
  }
};
