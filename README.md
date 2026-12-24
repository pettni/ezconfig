# ezconfig: Easy creation of C++ classes from json and yaml

[![Github][lines-shield]][lines-link]
[![CI Build and Test][ci-shield]][ci-link]
[![License][license-shield]][license-link]

* Small header-only library for creating objects from dynamic json or yaml data.
* Uses [nlohmann_json][nlohjson-link] and [yaml-cpp][yamlcpp-link] for parsing.
* [Documentation][doc-link].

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

### Register YAML types on first use

Include `<ezconfig/yaml.hpp>` and declare this function in the namespace of
the base class, where every caller can see it.

```cpp
void register_types(ezconfig::yaml::Factory<MyBase> & factory);
```

Define it after the `YAML::convert<MyDerived::Config>` specialization shown
below. Use this function in place of all three YAML macros for that base.

```cpp
void register_types(ezconfig::yaml::Factory<MyBase> & factory)
{
  ezconfig::yaml::AddTo<MyDerived, MyDerived::Config>(factory, "!mytag");
}
```

The first `yaml::Create<MyBase>` or smart-pointer conversion builds the
table. Later reads reuse it. Only register creators inside the function.
For a separate set of tags, populate a local factory with `AddTo` and call
`ezconfig::yaml::CreateFrom(factory, node)`.

### Register YAML types with macros

Yaml conversion uses [`yaml-cpp`][yamlcpp-link].

```cpp
// In the header file
#include <ezconfig/yaml_fwd.hpp>
EZ_YAML_DECLARE(MyBase);

// In the implementation file
#include <ezconfig/yaml.hpp>
EZ_YAML_DEFINE(MyBase);

// make Config struct parse-able from json
// this can be automated with boost::hana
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

// register a factory method with a tag via MyDerived::Config
EZ_YAML_REGISTER(MyBase, "!mytag", MyDerived, MyDerived::Config);
```

### Register JSON types on first use

Include `<ezconfig/json.hpp>` and declare this overload in the base class
namespace, visible to every caller.

```cpp
void register_types(ezconfig::json::Factory<MyBase> & factory);
```

Define it after the `from_json` function shown below. Use it in place of
the three JSON macros for that base.

```cpp
void register_types(ezconfig::json::Factory<MyBase> & factory)
{
  ezconfig::json::AddTo<MyDerived, MyDerived::Config>(factory, "mytag");
}
```

The first JSON read builds its own table, independent of YAML. To choose
tags for a single read, populate a local factory with `AddTo` and call
`ezconfig::json::CreateFrom(factory, value)`.

### Register JSON types with macros

Json conversion uses [`nlohmann_json`][nlohjson-link].

```cpp
#include <ezconfig/json_fwd.hpp>

// In the header file
EZ_JSON_DECLARE(MyBase);

// In the implementation file
#include <ezconfig/json.hpp>
EZ_JSON_DEFINE(MyBase);

// make Config struct parse-able from json
// this can be automated with boost::hana
void from_json(const nlohmann::json & j, MyDerived::Config & p)
{
  p.x = j.at("x").get<int>();
  p.y = j.at("y").get<int>();
}

// register a factory method with a tag via MyDerived::Config
EZ_JSON_REGISTER(MyBase, "mytag", MyDerived, MyDerived::Config);
```

## TODOs

- [x] Extra yaml types decode
- [ ] Extra yaml types encode
- [ ] Extra json types decode
- [ ] Extra json types encode


<!-- MARKDOWN LINKS AND IMAGES -->
[doc-link]: https://pettni.github.io/ezconfig

[ci-shield]: https://img.shields.io/github/actions/workflow/status/pettni/ezconfig/build_and_test.yml?style=flat-square
[ci-link]: https://github.com/pettni/ezconfig/actions/workflows/build_and_test.yml

[license-shield]: https://img.shields.io/github/license/pettni/ezconfig.svg?style=flat-square
[license-link]: https://github.com/pettni/ezconfig/blob/master/LICENSE

[lines-shield]: https://img.shields.io/tokei/lines/github/pettni/ezconfig?style=flat-square
[lines-link]: https://github.com/pettni/ezconfig

[yamlcpp-link]: https://github.com/jbeder/yaml-cpp
[nlohjson-link]: https://github.com/nlohmann/json
