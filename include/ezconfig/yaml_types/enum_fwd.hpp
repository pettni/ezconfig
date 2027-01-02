// Copyright (c) 2023 Petter Nilsson. MIT License. https://github.com/pettni/ezconfig

#pragma once

#include "../meta.hpp"
#include "detail/convert_fwd.hpp"

namespace YAML {

/**
 * @brief Convert scoped enums to and from YAML scalars using magic_enum names.
 *
 * Unknown names fail decoding. Encoding a value without a reflected name
 * throws YAML::RepresentationException.
 */
template<ezconfig::ScopedEnum T>
struct convert<T>
{
  static Node encode(T value);
  static bool decode(const Node & yaml, T & obj);
};

}  // namespace YAML
