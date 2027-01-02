# ezconfig: Easy creation of C++ classes from json and yaml

[![Docs][doc-shield]][doc-link]
[![CI][ci-shield]][ci-link]
[![Coverage][cov-shield]][cov-link]
[![License][license-shield]][license-link]

* Small header-only library for creating objects from dynamic json or yaml data.
* Uses [nlohmann_json][nlohjson-link] and [yaml-cpp][yamlcpp-link] for parsing.
* [Documentation][doc-link].

## CMake presets

On Ubuntu 26.04, install the test dependencies with

```bash
sudo apt install cmake ninja-build git g++ libboost-dev libcatch2-dev libeigen3-dev libmagicenum-dev libyaml-cpp-dev nlohmann-json3-dev
```

CMake fetches `smooth` from `master` for the tests. With CMake 3.25 or newer, run
`cmake --preset default`, then `cmake --build --preset debug` and
`ctest --preset debug`. Use `release` for an optimized build.
`cmake --workflow --preset ci` runs both configurations with Debug coverage and sanitizers.

## Examples

Suppose we have a class hierarchy with members that need to be instantiated from config files or
some other dynamic data.
```cpp
#include <cassert>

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
assert(obj && obj->x == 1 && obj->y == 2);
```
Similarly for json:
```cpp
std::string json_data = R"(
{"mytag": {"x": 1, "y": 2}}
)";

auto obj = nlohmann::json::parse(json_data).get<std::unique_ptr<MyBase>>();
assert(obj && obj->x == 1 && obj->y == 2);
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
assert(obj.size() == 2);
const auto & first = obj.at("key1");
const auto & second = obj.at("key2");
assert(first && first->x == 1 && first->y == 2);
assert(second && second->x == 3 && second->y == 4);
```

## Register a derived class in its .cpp file

Place each registration at namespace scope after the converter for its
input type. The base header needs no ezconfig declarations. Give the base
a virtual destructor so a smart pointer can safely destroy derived objects.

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

### Initialization and linking

The macros add creators during static initialization. Use each tag once
per base and format. A duplicate or invalid registration throws during
startup and terminates the program. Read configurations after startup,
since initialization order across translation units is unspecified.

Compile registration sources directly into the executable or use an
object library. A static linker can skip archive members that only register
types. To include every registration in a static library with CMake 3.24
or newer, link it like this.

```cmake
target_link_libraries(app PRIVATE "$<LINK_LIBRARY:WHOLE_ARCHIVE,my_types>")
```

### Explicit registration

For control over initialization, replace the macros for a base and format
with a function in the base class namespace. Declare it in a header visible
to every reader and define it once after the converters.

```cpp
// Header
void register_types(ezconfig::yaml::Factory<MyBase> & factory);

// Implementation
void register_types(ezconfig::yaml::Factory<MyBase> & factory)
{
  ezconfig::yaml::AddTo<MyDerived, MyDerived::Config>(factory, "!mytag");
}
```

The first read calls this function. Later reads reuse the table. If the
function throws, the next read retries with an empty table. Use the same
pattern with `ezconfig::json::Factory` and `ezconfig::json::AddTo` for JSON.
Choose one registration style per base and format.

For a separate set of tags, populate a local factory and pass it to
`CreateFrom`. Nested smart-pointer conversions use their default tables.

## Migrating from 0.1 to 0.2.0

Keep existing `EZ_YAML_REGISTER` and `EZ_JSON_REGISTER` calls, tags, and
read calls. Remove the corresponding `DECLARE` and `DEFINE` macros.
Replace `yaml_fwd.hpp` and `json_fwd.hpp` with the full format headers
at registration and read sites. Check static library linking as described
above. Rebuild consumers with `find_package(ezconfig 0.2 CONFIG REQUIRED)`.

For manual registration, replace `yaml::Add` and `json::Add` with `AddTo`
and pass the factory explicitly. Replace `EZ_FACTORY_*`, `EZ_GLOBAL_*`,
and `gInstance` with a local factory or a [named accessor](tests/registration.cpp).
The old factory traits, `global.hpp`, and `macro.hpp` are removed.
`ManyFactory` now returns a vector of pointers. Use `Factory` for one result.

## Using the installed package

Install the headers and CMake package with `cmake -S . -B build` followed by
`cmake --install build --prefix /path/to/prefix`. Add that prefix to
`CMAKE_PREFIX_PATH` when configuring the consuming project.

```cmake
find_package(ezconfig 0.2 CONFIG REQUIRED)
target_link_libraries(my_app PRIVATE ezconfig::ezconfig)
```

The target requests C++20. Link the parser you use separately, such as
`yaml-cpp::yaml-cpp` or `nlohmann_json::nlohmann_json`. Only the test build
downloads dependencies.

## Optional YAML converters

Include the corresponding header under `ezconfig/yaml_types/` before using
a conversion. The additional dependencies are needed only for that header.

| Header | Types | Operations |
| --- | --- | --- |
| `stl.hpp` | Optional values, unordered maps, filesystem paths, and signed 64-bit durations | Decode and encode |
| `eigen.hpp` | Eigen vectors, matrices, and quaternions | Decode |
| `enum.hpp` | Scoped enums by name using magic_enum | Decode |
| `hana.hpp` | Boost.Hana structs and tagged variants using `ezconfig::variant_hana_maps` | Decode |
| `smooth.hpp` | smooth SO2, SE2, SO3, and SE3 using Eigen | Decode |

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
