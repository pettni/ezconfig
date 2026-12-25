#include <memory>

#include <ezconfig/factory.hpp>

static_assert(__cplusplus >= 202002L);

int main()
{
  ezconfig::Factory<int> factory;
  factory.add("answer", [] { return std::make_unique<int>(42); });
  return *factory.create("answer") == 42 ? 0 : 1;
}
