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

## Register types on first use

Declare one `register_types` overload per format in the namespace of the
base class. Put the declarations in a header visible to every reader.
Include only the formats you use.

```cpp
#include <ezconfig/yaml.hpp>
#include <ezconfig/json.hpp>

void register_types(ezconfig::yaml::Factory<MyBase> & factory);
void register_types(ezconfig::json::Factory<MyBase> & factory);
```

Define each function in one implementation file, after its converters.
Derived classes can stay private to that file.

### YAML

```cpp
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

void register_types(ezconfig::yaml::Factory<MyBase> & factory)
{
  ezconfig::yaml::AddTo<MyDerived, MyDerived::Config>(factory, "!mytag");
}
```

### JSON

```cpp
void from_json(const nlohmann::json & j, MyDerived::Config & p)
{
  p.x = j.at("x").get<int>();
  p.y = j.at("y").get<int>();
}

void register_types(ezconfig::json::Factory<MyBase> & factory)
{
  ezconfig::json::AddTo<MyDerived, MyDerived::Config>(factory, "mytag");
}
```

The first `Create<MyBase>` or smart-pointer conversion builds the table
for that base and format. Later reads reuse it. Only install creators in
`register_types`. Calling `Create` for the same table during initialization
would recursively enter the initializer. If registration throws, the next
read retries with an empty table.

Omit the second template argument to `AddTo` when the parser can decode
the derived type directly. For a custom constructor, use `factory.add(tag,
creator)`. To choose a separate set of tags for a read, populate a local
factory and pass it to `CreateFrom`. Nested smart-pointer conversions
still use their own default tables.

## Migrating from 0.1 to 0.2.0

Existing YAML tags, JSON keys, and read calls stay the same. Rebuild all
consumers together. Update versioned CMake requests to
`find_package(ezconfig 0.2 CONFIG REQUIRED)`.

| 0.1 | 0.2.0 |
| --- | --- |
| `yaml_fwd.hpp` or `json_fwd.hpp` | Include `ezconfig/yaml.hpp` or `ezconfig/json.hpp`. |
| `EZ_YAML_DECLARE(MyBase)` | Declare `void register_types(ezconfig::yaml::Factory<MyBase> &);` in the base namespace. |
| `EZ_YAML_DEFINE(MyBase)` | Define that function once. |
| `EZ_YAML_REGISTER(MyBase, "!mytag", MyDerived, Config)` | Inside the function, call `ezconfig::yaml::AddTo<MyDerived, Config>(factory, "!mytag");`. |
| `EZ_JSON_REGISTER(MyBase, "mytag", MyDerived, Config)` | Use the JSON overload above and call `ezconfig::json::AddTo<MyDerived, Config>(factory, "mytag");`. |
| `yaml::Add` or `json::Add` | Pass the factory to `AddTo`. Put the derived type first. |
| `EZ_FACTORY_*`, `EZ_GLOBAL_*`, or `gInstance` | Own a factory directly or expose a named function returning a const reference. See [the shared-library example](tests/registration.cpp). |

If registrations live in several files, call each module's registration
function from `register_types`. Linking a file alone no longer registers
its types. The old `global.hpp` and `macro.hpp` headers are removed.

For compile-time checks, use `ezconfig::yaml::Registered<Base>` or
`ezconfig::json::Registered<Base>` in place of the old factory traits.
Standalone `ManyFactory` now returns a vector of pointers as documented.
Use `Factory` for a single result.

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
