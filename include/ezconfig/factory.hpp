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

namespace detail {

struct TagError : std::runtime_error
{ using std::runtime_error::runtime_error; };

}  // namespace detail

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
   * @throws std::logic_error if the tag is already registered.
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

  /// Whether a creator is registered for this tag.
  bool contains(const std::string & tag) const { return m_tags.contains(tag); }

  /// Return a sorted snapshot of the registered tags.
  std::vector<std::string> tags() const
  {
    std::vector<std::string> result;
    result.reserve(m_tags.size());
    for (const auto & [tag, generator] : m_tags) { result.push_back(tag); }
    return result;
  }

  /**
   * @brief Create an object.
   * @throws std::runtime_error if the tag is missing or unregistered.
   */
  OutputT create(const std::string & tag, auto &&... args) const
  {
    if (auto it = m_tags.find(tag); it != m_tags.end()) {
      return std::invoke(it->second, std::forward<decltype(args)>(args)...);
    }
    if (tag.empty()) { throw detail::TagError("Missing tag. Expected a non-empty tag."); }
    if (m_tags.empty()) {
      throw detail::TagError(
        "No tags registered for this factory. Cannot create tag '" + tag
        + "'. Register types or link the registration object files directly into the target.");
    }

    std::stringstream ss;
    ss << "Could not find tag '" << tag << "'. Available tags: [";
    for (auto i = 0u; const auto & [tag_i, f] : m_tags) {
      ss << "'" << tag_i << "'";
      if (++i < m_tags.size()) { ss << ", "; }
    }
    ss << "]";
    throw detail::TagError(ss.str());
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

namespace detail {

template<typename Factory>
Factory & default_factory()
{
  static auto factory = [] {
    Factory f;
    if constexpr (requires { register_types(f); }) { register_types(f); }
    return f;
  }();
  return factory;
}

}  // namespace detail

}  // namespace ezconfig

#define EZCONFIG_JOIN_IMPL(a, b) a##b
#define EZCONFIG_JOIN(a, b) EZCONFIG_JOIN_IMPL(a, b)
#define EZCONFIG_REGISTER(format, Base, tag, ...)                                         \
  [[maybe_unused]] static const bool EZCONFIG_JOIN(ezconfig_registration_, __COUNTER__) = \
    (::ezconfig::format::add_to<__VA_ARGS__>(                                             \
       ::ezconfig::detail::default_factory<::ezconfig::format::Factory<Base>>(), tag),    \
     true)
