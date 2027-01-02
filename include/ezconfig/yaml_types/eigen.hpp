// Copyright (c) 2023 Petter Nilsson. MIT License. https://github.com/pettni/ezconfig

#pragma once

#include <map>
#include <string>
#include <vector>

#include <yaml-cpp/yaml.h>

#include "detail/encode.hpp"
#include "eigen_fwd.hpp"

namespace YAML {

template<typename T, int Rows, int Cols, int Opts, int MaxRows, int MaxCols>
Node convert<Eigen::Matrix<T, Rows, Cols, Opts, MaxRows, MaxCols>>::encode(const Matrix & obj)
{
  Node yaml(NodeType::Sequence);
  if constexpr (Cols == 1) {
    for (Eigen::Index i = 0; i < obj.rows(); ++i) { yaml.push_back(ezconfig::detail::encode_yaml(obj(i))); }
  } else {
    if (obj.rows() == 0) { throw RepresentationException{Mark::null_mark(), "Cannot encode a matrix with no rows"}; }
    for (Eigen::Index i = 0; i < obj.rows(); ++i) {
      Node row(NodeType::Sequence);
      for (Eigen::Index j = 0; j < obj.cols(); ++j) { row.push_back(ezconfig::detail::encode_yaml(obj(i, j))); }
      yaml.push_back(row);
    }
  }
  return yaml;
}

template<typename T, int Rows, int Cols, int Opts, int MaxRows, int MaxCols>
bool convert<Eigen::Matrix<T, Rows, Cols, Opts, MaxRows, MaxCols>>::decode(const Node & yaml, Matrix & obj)
{
  const auto check_size = [&](Eigen::Index actual, int expected, int maximum, const char * dimension) {
    if (expected != Eigen::Dynamic && actual != expected) {
      throw YAML::ParserException{
        yaml.Mark(), "Expected " + std::to_string(expected) + " " + dimension + ", got " + std::to_string(actual)};
    }
    if (maximum != Eigen::Dynamic && actual > maximum) {
      throw ParserException{yaml.Mark(), "Expected at most " + std::to_string(maximum) + " " + dimension};
    }
  };

  if constexpr (Cols == 1) {
    if (yaml.IsSequence()) {
      check_size(static_cast<Eigen::Index>(yaml.size()), Rows, MaxRows, "vector entries");
      const auto data = yaml.as<std::vector<T>>();
      obj.resize(static_cast<Eigen::Index>(data.size()));
      for (Eigen::Index i = 0; i < obj.rows(); ++i) { obj(i) = data[static_cast<std::size_t>(i)]; }
    } else if (yaml.IsMap()) {
      std::map<std::string, T> coordinates;
      for (const auto & item : yaml) {
        const auto key = item.first.as<std::string>();
        if (key != "x" && key != "y" && key != "z") { continue; }
        if (!coordinates.emplace(key, item.second.as<T>()).second) {
          throw YAML::ParserException{item.first.Mark(), "Duplicate coordinate '" + key + "'"};
        }
      }
      if (!coordinates.contains("x") || (coordinates.contains("z") && !coordinates.contains("y"))) {
        throw YAML::ParserException{yaml.Mark(), "Expected coordinates x, x/y or x/y/z"};
      }
      const auto size = static_cast<Eigen::Index>(coordinates.size());
      check_size(size, Rows, MaxRows, "vector entries");
      obj.resize(size);
      for (Eigen::Index i = 0; const auto & [key, value] : coordinates) { obj(i++) = value; }
    } else {
      throw YAML::ParserException{yaml.Mark(), "Expected sequence or map"};
    }
  } else {
    const auto data = yaml.as<std::vector<std::vector<T>>>();
    if (data.empty()) { throw YAML::ParserException{yaml.Mark(), "Can not parse empty matrix"}; }
    const auto rows = static_cast<Eigen::Index>(data.size());
    const auto cols = static_cast<Eigen::Index>(data.front().size());
    check_size(rows, Rows, MaxRows, "rows");
    check_size(cols, Cols, MaxCols, "columns");
    for (const auto & row : data) {
      if (row.size() != data.front().size()) {
        throw YAML::ParserException{yaml.Mark(), "Not all rows have the same length"};
      }
    }
    obj.resize(rows, cols);
    for (Eigen::Index i = 0; const auto & row : data) {
      for (Eigen::Index j = 0; const auto & value : row) { obj(i, j++) = value; }
      ++i;
    }
  }
  return true;
}

template<typename T, int Opts>
Node convert<Eigen::Quaternion<T, Opts>>::encode(const Eigen::Quaternion<T, Opts> & obj)
{
  Node yaml(NodeType::Map);
  yaml["w"] = ezconfig::detail::encode_yaml(obj.w());
  yaml["x"] = ezconfig::detail::encode_yaml(obj.x());
  yaml["y"] = ezconfig::detail::encode_yaml(obj.y());
  yaml["z"] = ezconfig::detail::encode_yaml(obj.z());
  return yaml;
}

template<typename T, int Opts>
bool convert<Eigen::Quaternion<T, Opts>>::decode(const Node & yaml, Eigen::Quaternion<T, Opts> & obj)
{
  if (yaml["w"]) {
    obj.w() = yaml["w"].as<T>();
    obj.x() = yaml["x"].as<T>();
    obj.y() = yaml["y"].as<T>();
    obj.z() = yaml["z"].as<T>();
  } else if (yaml["qw"]) {
    obj.w() = yaml["qw"].as<T>();
    obj.x() = yaml["qx"].as<T>();
    obj.y() = yaml["qy"].as<T>();
    obj.z() = yaml["qz"].as<T>();
  } else {
    throw YAML::ParserException{yaml.Mark(), "Expected key 'w' or 'qw'"};
  }
  return true;
}

}  // namespace YAML
