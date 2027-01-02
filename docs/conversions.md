# Decoding Boost.Hana structs

Use `<ezconfig/json_types/hana.hpp>` for JSON or `<ezconfig/yaml_types/hana.hpp>`
for YAML. The same Hana adaptation works with both. Even a struct with no
adapted fields requires a JSON object or YAML map, such as `{}`.

Both decoders ignore unknown keys. Every adapted field needs a key,
including `std::optional` fields and fields with defaults. To set an optional to
`std::nullopt`, write `{"retries": null}` in JSON or `retries: null` in YAML.

For `std::optional` fields, include `<ezconfig/yaml_types/stl.hpp>` for YAML.
[nlohmann JSON 3.12.0](https://github.com/nlohmann/json/releases/tag/v3.12.0)
added built-in support. With 3.11, provide your own JSON conversion.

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
