# ezconfig: Easy creation of C++ classes from json and yaml

[![Docs][doc-shield]][doc-link]
[![CI][ci-shield]][ci-link]
[![Coverage][cov-shield]][cov-link]
[![License][license-shield]][license-link]

* Small header-only library for creating objects from dynamic json or yaml data. Requires C++20.
* Uses [nlohmann_json][nlohjson-link] and [yaml-cpp][yamlcpp-link] for parsing.
* [Documentation][doc-link].

## Examples

Suppose we have a class hierarchy with members that need to be instantiated from config files or
some other dynamic data.
```cpp
struct MyBase
{
  MyBase(int x_value, int y_value) : x(x_value), y(y_value) {}
  virtual ~MyBase() = default;

  int x, y;
};

struct MyDerived : public MyBase
{
  struct Config
  {
    int x, y;
  };

  MyDerived(const Config & config) : MyBase(config.x, config.y) {}
};
```
This library helps create objects in the hierarchy from json or yaml data.

After registering tags with derived types (see below) creating instances is as easy as this for yaml:

```cpp
std::string yaml_data = R"(
!mytag
x: 1
y: 2
)";

auto obj = YAML::Load(yaml_data).as<std::unique_ptr<MyBase>>();
```
Similarly for json:
```cpp
std::string json_data = R"(
{"mytag": {"x": 1, "y": 2}}
)";

auto obj = nlohmann::json::parse(json_data).get<std::unique_ptr<MyBase>>();
```
It also works with STL types. For example:
```cpp
std::string json_data = R"(
{
    "key1": {"mytag": {"x": 1, "y": 2}},
    "key2": {"mytag": {"x": 3, "y": 4}}
}
)";

auto obj = nlohmann::json::parse(json_data).get<std::map<std::string, std::unique_ptr<MyBase>>>();
```

## Register a derived class in its .cpp file

Register each type at namespace scope after defining its converter.

### YAML

```cpp
#include <ezconfig/yaml.hpp>

template<>
struct YAML::convert<MyDerived::Config>
{
  static bool decode(const YAML::Node & yaml, MyDerived::Config & obj)
  {
    obj.x = yaml["x"].as<int>();
    obj.y = yaml["y"].as<int>();
    return true;
  }
};

EZ_YAML_REGISTER(MyBase, "!mytag", MyDerived, MyDerived::Config);
```

### JSON

```cpp
#include <ezconfig/json.hpp>

void from_json(const nlohmann::json & j, MyDerived::Config & p)
{
  p.x = j.at("x").get<int>();
  p.y = j.at("y").get<int>();
}

EZ_JSON_REGISTER(MyBase, "mytag", MyDerived, MyDerived::Config);
```

Omit the fourth argument if the derived class itself can be decoded.
Include the corresponding ezconfig header at the read site too.

Use each tag once per base and format. Compile registration files directly
into your target or an object library so the linker keeps them. For explicit
registration, see [Registration and linking](https://github.com/pettni/ezconfig/blob/master/docs/registration.md).

Use `factory.tags()` on a `Factory` or `ManyFactory` for a sorted copy of its tags.
For the default factories, call `ezconfig::yaml::tags<MyBase>()` or `ezconfig::json::tags<MyBase>()`.

## Read and write configuration values

Use the [JSON and YAML converters](docs/conversions.md) to round-trip Boost.Hana
structs, scoped enums, durations, Eigen types, smooth poses and tagged variants.
Include only the converters you use. Factory registration still handles construction
only, so save the configuration values you need to reconstruct an object.

## Upgrading to 0.3

Change CMake package requests from `0.2` to `0.3`. In both `ezconfig::yaml` and
`ezconfig::json`, replace `AddTo` with `add`. The registration macros are unchanged.

| 0.2 | 0.3 | Factory |
| --- | --- | --- |
| `Create<Base>(input)` | `create<Base>(input)` | Default for the base and format |
| `CreateFrom(factory, input)` | `create(factory, input)` | Supplied by the caller, with `Base` deduced |

The former `Decodable<Base>` is now `SmartPointerEligible<Base>`. A virtual destructor
or a matching `register_types` function enables smart-pointer conversion even if no tags are registered.

When upgrading from 0.1, keep `EZ_YAML_REGISTER` and `EZ_JSON_REGISTER`,
remove the declaration and definition macros, and include `ezconfig/yaml.hpp`
or `ezconfig/json.hpp` in place of the forward headers.

## Build and test

Install with `cmake -S . -B build` and `cmake --install build --prefix /path/to/prefix`.
Add the prefix to `CMAKE_PREFIX_PATH` and link your parser separately.

```cmake
find_package(ezconfig 0.3 CONFIG REQUIRED)
target_link_libraries(my_app PRIVATE ezconfig::ezconfig)
```

To run the tests on Ubuntu 26.04, install the packages below. CMake fetches
`smooth` from `master`.

```bash
sudo apt install cmake ninja-build git g++ libboost-dev libcatch2-dev libeigen3-dev libmagicenum-dev libyaml-cpp-dev nlohmann-json3-dev
cmake --workflow --preset ci
```

<!-- MARKDOWN LINKS AND IMAGES -->

[yamlcpp-link]: https://github.com/jbeder/yaml-cpp
[nlohjson-link]: https://github.com/nlohmann/json

[doc-shield]: https://img.shields.io/badge/docs-API-blue?style=flat-square
[doc-link]: https://pettni.github.io/ezconfig/
[ci-shield]: https://img.shields.io/github/actions/workflow/status/pettni/ezconfig/build_and_test.yml?branch=master&label=CI&style=flat-square
[ci-link]: https://github.com/pettni/ezconfig/actions/workflows/build_and_test.yml
[cov-shield]: https://img.shields.io/badge/dynamic/json?url=https%3A%2F%2Fpettni.github.io%2Fezconfig%2Fcoverage%2Fbadge%2Fcoverage.json&query=%24.line_percent&suffix=%25&label=coverage&color=blue&style=flat-square
[cov-link]: https://pettni.github.io/ezconfig/coverage/
[license-shield]: https://img.shields.io/github/license/pettni/ezconfig?style=flat-square
[license-link]: https://github.com/pettni/ezconfig/blob/master/LICENSE
