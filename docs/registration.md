# Registration and linking

Each base type has a separate default factory for YAML and JSON. Use
`register_types` to populate it on first use, or macros to let each derived
class register itself. Use a local factory when the caller chooses the
available types.

## Register on first use

Declare `register_types` in the base type's namespace so argument-dependent
lookup (ADL) can find it. A definition hidden in a `.cpp` file is invisible
to readers in other files. Include the same declarations from a shared
header before using the default factory in any translation unit, including
those with registration macros.

`sensor.hpp`

```cpp
#pragma once

#include <ezconfig/json.hpp>
#include <ezconfig/yaml.hpp>

namespace app {

struct Sensor
{
  virtual ~Sensor() = default;
  virtual int read() const = 0;
};

struct Constant : Sensor
{
  explicit Constant(int n) : value(n) {}
  int read() const override { return value; }
  int value;
};

void register_types(ezconfig::yaml::Factory<Sensor> & factory);
void register_types(ezconfig::json::Factory<Sensor> & factory);

}  // namespace app
```

Define each overload once, where the derived types and their converters are
visible. Here `add_to<Constant, int>` decodes an integer and passes it to the
constructor. Use `add_to<Constant>` if the parser can decode `Constant` directly.

`sensor.cpp`

```cpp
#include "sensor.hpp"

namespace app {

void register_types(ezconfig::yaml::Factory<Sensor> & factory)
{
  ezconfig::yaml::add_to<Constant, int>(factory, "!constant");
}

void register_types(ezconfig::json::Factory<Sensor> & factory)
{
  ezconfig::json::add_to<Constant, int>(factory, "constant");
}

}  // namespace app
```

`main.cpp`

```cpp
#include "sensor.hpp"
#include <memory>

int main()
{
  auto a = YAML::Load("!constant 42").as<std::unique_ptr<app::Sensor>>();
  const nlohmann::json input = {{"constant", 42}};
  auto b = input.get<std::shared_ptr<app::Sensor>>();
  return a->read() == 42 && b->read() == 42 ? 0 : 1;
}
```

In both `ezconfig::yaml` and `ezconfig::json`, `create<Base>`, `tags<Base>()`
and the smart-pointer adapters use the default factory. The first use calls
the matching `register_types`. Later reads reuse the initialized factory.
If the hook throws, the exception reaches the caller, the partial factory
is discarded and the next use retries initialization.

In the hook, populate the supplied factory. Calling `create<Base>` or
`tags<Base>()` for the same format there would re-enter initialization.

## Register with macros

For a macro-only version, remove the two declarations from `sensor.hpp` and
replace `sensor.cpp` with the following code. The reader stays the same.

```cpp
#include "sensor.hpp"

EZ_YAML_REGISTER(app::Sensor, "!constant", app::Constant, int);
EZ_JSON_REGISTER(app::Sensor, "constant", app::Constant, int);
```

Put each macro at namespace scope in one `.cpp` file, after any converter.
The macro registers a tag when a namespace-scope variable is initialized,
usually before `main`. If you combine both approaches, the first macro can
trigger `register_types`. Use distinct tags. Keep reads out of global
initializers because registration order across translation units is
unspecified.

## Link the registration code

Linking `sensor.cpp` directly into the executable or including its object
file through a CMake object library works for either approach. In a static
archive, the call to an out-of-line `register_types` gives the linker a
symbol to resolve. The linker can skip an object containing only registration
macros, leaving its tags unknown at runtime.

With CMake 3.24 or later, use whole-archive linking to retain all objects
in a static library named `sensors`, as in the [linking test](../tests/CMakeLists.txt).

```cmake
target_link_libraries(my_app PRIVATE "$<LINK_LIBRARY:WHOLE_ARCHIVE,sensors>")
```

## Use a local factory

A local factory starts empty, independent of macros and `register_types`.
Populate it with `add_to` and pass it to `create_from`. Two factories can give
the same tag different meanings.

```cpp
#include "sensor.hpp"

int main()
{
  ezconfig::yaml::Factory<app::Sensor> yaml;
  ezconfig::yaml::add_to<app::Constant, int>(yaml, "!local");
  auto a = ezconfig::yaml::create_from(yaml, YAML::Load("!local 42"));

  ezconfig::json::Factory<app::Sensor> json;
  ezconfig::json::add_to<app::Constant, int>(json, "local");
  auto b = ezconfig::json::create_from(json, {{"local", 42}});
  return a->read() == 42 && b->read() == 42 ? 0 : 1;
}
```

## Registration errors

`add_to` throws `std::logic_error` for a duplicate tag in the same factory.
YAML throws the same exception for a missing leading `!` or a bare `!`.
JSON uses the key of a single-entry object as written.

You can catch registration errors around a local `add_to` or the first
call that triggers `register_types`. An exception escaping a macro initializer
calls `std::terminate`, so a handler in `main` cannot catch it.

## Smart-pointer adapters

The format header provides decoders for `std::unique_ptr<Base>` and
`std::shared_ptr<Base>` when `SmartPointerEligible<Base>` holds. This
requires a virtual destructor **or** a matching `register_types` found by
ADL for that format. A type with a virtual destructor qualifies even if
it has no registered tags.

The adapters always use the default factory. A tag added only to a local
factory will be unknown to `.as<...>()` and `.get<...>()`.

Give `Base` a public virtual destructor when storing derived objects
through a base pointer. Custom creators passed to `factory.add` must
also ensure that deleting the returned object through `Base` is safe.
