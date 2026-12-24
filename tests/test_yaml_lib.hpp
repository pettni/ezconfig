// Copyright (c) 2023 Petter Nilsson. MIT License. https://github.com/pettni/ezconfig

#include <string>

namespace mylib {

class TBase
{
public:
  virtual ~TBase()         = default;
  virtual std::string id() = 0;
};

}  // namespace mylib
