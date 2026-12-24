// Copyright (c) 2023 Petter Nilsson. MIT License. https://github.com/pettni/ezconfig

/**
 * @file factory.hpp
 * @brief Factory base class.
 */

#pragma once

#include <functional>
#include <map>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace ezconfig {

/**
 * @brief A Factory creates objects in a class hierarchy.
 *
 * @tparam many whether to create a one-to-many factory or a one-to-one factory.
 * @tparam Signature type signature Base(Args...) where Base is the hierarchy base class, and Args... are the inputs to
 * the factory methods.
 *
 * If many = false, then the factory is (Args...) -> std::unique_ptr<Base>
 * If many = true,  then the factory is (Args...) -> std::vector<std::unique_ptr<Base>>
 */
template<bool many, typename Base, typename... Args>
class GeneralFactory
{
public:
  using OutputT    = std::conditional_t<many, std::vector<std::unique_ptr<Base>>, std::unique_ptr<Base>>;
  using GeneratorT = std::function<OutputT(Args...)>;

  /**
   * @brief Add a factory method to the factory.
   *
   * @param tag
   * @param factory
   */
  void add(const std::string & tag, GeneratorT factory)
  {
    if (!m_tags.try_emplace(tag, std::move(factory)).second) {
      throw std::logic_error("Tag '" + tag + "' already present");
    }
  }

  /**
   * @brief Create an object.
   */
  OutputT create(const std::string & tag, auto &&... args) const
  {
    if (auto it = m_tags.find(tag); it != m_tags.end()) {
      return std::invoke(it->second, std::forward<decltype(args)>(args)...);
    } else {
      std::stringstream ss;
      ss << "Could not find tag '" << tag << "'. ";
      ss << "Available tags: [";
      for (auto i = 0u; const auto & [tag_i, f] : m_tags) {
        ss << "'" << tag_i << "'";
        if (++i < m_tags.size()) { ss << ", "; }
      }
      ss << "]";
      throw std::logic_error(ss.str());
    }
  }

private:
  std::map<std::string, GeneratorT> m_tags;
};

/**
 * @brief A factory that creates a single instance.
 */
template<typename Base, typename... Args>
using Factory = GeneralFactory<false, Base, Args...>;

/**
 * @brief A factory that creates a vector of instances.
 */
template<typename Base, typename... Args>
using ManyFactory = GeneralFactory<true, Base, Args...>;

}  // namespace ezconfig
