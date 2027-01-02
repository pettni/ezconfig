// Copyright (c) 2023 Petter Nilsson. MIT License. https://github.com/pettni/ezconfig

/**
 * @file
 * @brief Decode JSON objects using the same Boost.Hana adaptation as YAML.
 *
 * Include this header before decoding or registering the type. JSON decoding
 * needs only Boost.Hana and nlohmann JSON. The input must be an object, even
 * for an empty struct. Each adapted member requires a matching key, even if
 * the member has a default value. Extra keys are ignored. A handwritten
 * from_json takes precedence.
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

#include <boost/hana/at_key.hpp>
#include <boost/hana/concept/struct.hpp>
#include <boost/hana/for_each.hpp>
#include <boost/hana/keys.hpp>
#include <nlohmann/json.hpp>

template<typename T>
  requires(
    boost::hana::Struct<T>::value && !requires(const nlohmann::json & j, T & value) { nlohmann::from_json(j, value); })
struct nlohmann::adl_serializer<T>
{
  // Keep handwritten encoders available when only decoding uses Hana.
  static constexpr auto & to_json = nlohmann::to_json;

  static void from_json(const json & j, T & value)
  {
    j.get_ref<const json::object_t &>();
    boost::hana::for_each(boost::hana::keys(value), [&](auto key) {
      const json & input = j.at(key.c_str());
      auto & field       = boost::hana::at_key(value, key);
      using Field        = std::remove_cvref_t<decltype(field)>;
      if constexpr (requires { field = input.get<Field>(); }) {
        field = input.get<Field>();
      } else {
        input.get_to(field);
      }
    });
  }
};
