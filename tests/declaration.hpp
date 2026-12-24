// Copyright (c) 2023 Petter Nilsson. MIT License. https://github.com/pettni/ezconfig

#include "ezconfig/factory.hpp"

class TestBase
{
public:
  virtual ~TestBase() = default;
  virtual int id()    = 0;
};

const ezconfig::Factory<TestBase> & test_factory();
const ezconfig::Factory<TestBase, int, std::string> & test_factory_with_args();
