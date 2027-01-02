// Copyright (c) 2023 Petter Nilsson. MIT License. https://github.com/pettni/ezconfig

#include <ezconfig/factory.hpp>
#include <ezconfig/json_types/eigen_fwd.hpp>
#include <ezconfig/json_types/enum_fwd.hpp>
#include <ezconfig/json_types/hana_fwd.hpp>
#include <ezconfig/json_types/smooth_fwd.hpp>
#include <ezconfig/json_types/stl_fwd.hpp>
#include <ezconfig/json_types/variant_fwd.hpp>
#include <ezconfig/yaml_types/eigen_fwd.hpp>
#include <ezconfig/yaml_types/enum_fwd.hpp>
#include <ezconfig/yaml_types/hana_fwd.hpp>
#include <ezconfig/yaml_types/smooth_fwd.hpp>
#include <ezconfig/yaml_types/stl_fwd.hpp>

template<typename T>
concept Complete = requires { sizeof(T); };

static_assert(!Complete<nlohmann::json>);
static_assert(!Complete<YAML::Node>);

enum class Mode { fast };

template<>
inline constexpr bool ezconfig::json::use_enum_names<Mode> = true;

static_assert(requires(const nlohmann::json & json, const YAML::Node & yaml, Mode & mode) {
  nlohmann::adl_serializer<Mode>::from_json(json, mode);
  YAML::convert<Mode>::decode(yaml, mode);
});
