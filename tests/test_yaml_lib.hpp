// Copyright (c) 2023 Petter Nilsson. MIT License. https://github.com/pettni/ezconfig

#include <string>

#include "ezconfig/yaml.hpp"

using namespace ezconfig;

namespace mylib {

class TBase
{
public:
  virtual ~TBase()         = default;
  virtual std::string id() = 0;
};

void register_types(ezconfig::yaml::Factory<TBase> & f);

}  // namespace mylib
