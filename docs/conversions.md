# Read and write configuration values

Adapt a struct once and use the usual nlohmann JSON and yaml-cpp operations.
This example writes the same settings to both formats and reads them back.

```cpp
#include <chrono>
#include <boost/hana/adapt_struct.hpp>
#include <ezconfig/json_types/hana.hpp>
#include <ezconfig/json_types/stl.hpp>
#include <ezconfig/yaml_types/hana.hpp>
#include <ezconfig/yaml_types/stl.hpp>

struct Settings
{
  int retries;
  std::chrono::milliseconds delay;
  bool operator==(const Settings &) const = default;
};

BOOST_HANA_ADAPT_STRUCT(Settings, retries, delay);

int main()
{
  const Settings settings{3, std::chrono::milliseconds{250}};
  const auto json = nlohmann::json(settings).dump();
  const auto yaml = YAML::Dump(YAML::Node(settings));
  const auto a = nlohmann::json::parse(json).get<Settings>();
  const auto b = YAML::Load(yaml).as<Settings>();
  return a == settings && b == settings ? 0 : 1;
}
```

The JSON text is `{"delay":"250ms","retries":3}`. YAML writes the same two
keys in a map. Each member needs a converter for the operations you use.
For polymorphic objects, keep the original configuration if you need to
write it later. A factory knows how to construct an object from its config.
It cannot recover the config from the object.

## Choose the headers

Include the files below under `ezconfig/json_types/` or `ezconfig/yaml_types/`
before converting the type. The JSON headers work independently of yaml-cpp.

| Type | JSON header | YAML header | Written form |
| --- | --- | --- | --- |
| Boost.Hana struct | `hana.hpp` | `hana.hpp` | Object or map with one key per adapted member |
| Scoped enum | `enum.hpp` | `enum.hpp` | Name from `magic_enum` (opt in per enum for JSON) |
| `std::chrono::duration<std::int64_t, Period>` | `stl.hpp` | `stl.hpp` | Count and unit, such as `-40ms` |
| Eigen column vector | `eigen.hpp` | `eigen.hpp` | Flat array such as `[1, 2]` |
| Other Eigen matrices | `eigen.hpp` | `eigen.hpp` | Array of rows such as `[[1, 2], [3, 4]]` |
| Eigen quaternion | `eigen.hpp` | `eigen.hpp` | Coefficients `w`, `x`, `y`, `z` |
| smooth SO2 and SO3 | `smooth.hpp` | `smooth.hpp` | Angle in radians or unit quaternion |
| smooth SE2 and SE3 | `smooth.hpp` | `smooth.hpp` | `translation` array and nested `orientation` |
| Mapped `std::variant` | `variant.hpp` | `hana.hpp` | Single-key JSON object or tagged YAML value |

### Public headers

If callers only need `Settings`, put the struct and its Hana adaptation in
your public header. Keep the parser and converter includes in the `.cpp`
that reads the settings. A function such as `Settings read_settings(std::string_view text)`
keeps both parser libraries out of the public header entirely.

If the header also needs converter declarations or references to parser
types, use the corresponding `*_fwd.hpp` headers. For example,
`<ezconfig/json_types/hana_fwd.hpp>` uses `<nlohmann/json_fwd.hpp>` and
`<ezconfig/yaml_types/hana_fwd.hpp>` declares `YAML::Node` without including
yaml-cpp. Include the matching full headers where you perform conversions
or register types.

### Enum names

The YAML header enables names for scoped enums. To use the same names
in JSON, put this specialization in the enum's header before any conversions.

```cpp
#include <ezconfig/json_types/enum_fwd.hpp>

enum class Mode { slow, fast };
template<>
inline constexpr bool ezconfig::json::use_enum_names<Mode> = true;
```

Include `<ezconfig/json_types/enum.hpp>` where you read or write the enum.
Other JSON enums keep their numeric or handwritten conversions. Both name
converters reject unknown names and values without a reflected name.

### Tagged variants

Give each alternative a distinct local YAML tag. JSON drops the leading
`!`, so `!count 7` corresponds to `{"count":7}`.

```cpp
#include <string>
#include <variant>
#include <ezconfig/json_types/variant.hpp>
#include <ezconfig/yaml_types/hana.hpp>

using Value = std::variant<int, std::string>;

template<>
struct ezconfig::variant_hana_maps<Value>
{
  static constexpr auto value = boost::hana::make_tuple(
    boost::hana::make_pair("!count", boost::hana::type_c<int>),
    boost::hana::make_pair("!label", boost::hana::type_c<std::string>));
};
```

Several tags may read into one type. Writing requires a unique mapping in
both directions. YAML also accepts full tag URIs. A YAML node can carry
only one tag, so writing a variant fails if the payload already has a
different explicit tag or is null. Use a struct or sequence to contain
nested tagged values.

### Durations and geometry

* Durations accept a signed integer followed by `h`, `m`, `s`, `ms`, `us` or
  `ns`. Reading truncates fractional ticks toward zero. Other periods write
  as nanoseconds only when the conversion is exact. Overflow is an error.
* A column vector has one column at compile time and may be empty. Other
  matrices need at least one row to store their width. JSON rejects
  nonfinite coefficients. YAML also reads coordinate maps and quaternions
  with `qw`, `qx`, `qy`, `qz` keys.
* Eigen quaternions retain their coefficients. smooth SO3 normalizes
  finite, nonzero quaternions on input. Both writers reject invalid rotations.

## Decoding Boost.Hana structs

Even a struct with no adapted fields requires a JSON object or YAML map,
such as `{}`. Handwritten JSON readers and writers take precedence independently.

Both decoders ignore unknown keys. Every adapted field needs a key,
including `std::optional` fields and fields with defaults. To set an optional to
`std::nullopt`, write `{"retries": null}` in JSON or `retries: null` in YAML.

For `std::optional` fields, include `<ezconfig/yaml_types/stl.hpp>` for YAML.
JSON uses the installed nlohmann converters. Version 3.11 needs a custom
converter. Some 3.12 packages can write optionals but lack
`get<std::optional<T>>()`. Provide a decoder in that case.

The parsers handle duplicate keys and numeric conversions. These examples
show how their defaults affect an `int` field.

| Input | nlohmann JSON 3.12.0 | yaml-cpp 0.9.0 |
| --- | --- | --- |
| Same key twice | Parsing keeps the last value | Field lookup reads the first value |
| `2.5` | Truncates to `2` | Rejects |
| `"2"` | Rejects | Reads `2` |
| `null` | Rejects | Rejects |

For portable input, write each key once. Use unquoted integers within
the field's range.
