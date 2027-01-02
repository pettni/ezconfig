// Copyright (c) 2023 Petter Nilsson. MIT License. https://github.com/pettni/ezconfig

#include <cmath>
#include <cstdint>
#include <limits>

#include <boost/hana/adapt_struct.hpp>
#include <boost/hana/tuple.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "ezconfig/yaml_types/eigen.hpp"
#include "ezconfig/yaml_types/enum.hpp"
#include "ezconfig/yaml_types/hana.hpp"
#include "ezconfig/yaml_types/smooth.hpp"
#include "ezconfig/yaml_types/stl.hpp"

using namespace std::literals;

std::string yaml_to_str(const YAML::Node & yaml)
{
  YAML::Emitter em;
  em << yaml;
  return em.c_str();
}

TEST_CASE("std_optional_decode")
{
  REQUIRE(YAML::Load("null").as<std::optional<int>>() == std::nullopt);
  REQUIRE(YAML::Load("~").as<std::optional<int>>() == std::nullopt);
  REQUIRE(YAML::Load("123").as<std::optional<int>>() == 123);
}

TEST_CASE("std_optional_encode")
{
  std::optional<std::string> obj1 = "hello";
  REQUIRE(yaml_to_str(YAML::Node(obj1)) == std::string{"hello"});

  std::optional<std::string> obj2 = std::nullopt;
  REQUIRE(yaml_to_str(YAML::Node(obj2)) == std::string{"~"});
}

TEST_CASE("std_map_decode")
{
  const std::string yaml_str = R"(
obj1: 1.23
obj2: 2.23
obj3: 3.23
)";

  auto obj = YAML::Load(yaml_str).as<std::unordered_map<std::string, double>>();

  REQUIRE(obj.size() == 3);
  REQUIRE(obj["obj1"] == 1.23);
  REQUIRE(obj["obj2"] == 2.23);
  REQUIRE(obj["obj3"] == 3.23);
}

TEST_CASE("std_map_encode")
{
  std::map<std::string, int> obj1{
    {"obj1", 3},
    {"obj2", 4},
    {"obj3", 4},
  };

  auto str = yaml_to_str(YAML::Node(obj1));
  REQUIRE(str == R"(obj1: 3
obj2: 4
obj3: 4)");
}

TEST_CASE("std_unordered_map_round_trip")
{
  using Map = std::unordered_map<std::string, int>;
  const Map obj{
    {"obj1", 3},
    {"obj2", 4},
    {"obj3", 5},
  };

  REQUIRE(YAML::Load(yaml_to_str(YAML::Node(obj))).as<Map>() == obj);
}

TEST_CASE("std_unordered_map_rejects_duplicate_keys")
{
  using Map = std::unordered_map<std::string, int>;
  REQUIRE_THROWS_AS(YAML::Load("{obj1: 3, obj1: 4}").as<Map>(), YAML::ParserException);
}

TEST_CASE("std_unordered_map_integer_keys")
{
  using Map = std::unordered_map<int, std::string>;
  const Map obj{{0, "zero"}, {1, "one"}};
  const auto yaml = YAML::Load(yaml_to_str(YAML::Node(obj)));
  REQUIRE(yaml.IsMap());
  REQUIRE(yaml.as<Map>() == obj);
  REQUIRE_THROWS_AS(YAML::Load("{1: one, 0x1: duplicate}").as<Map>(), YAML::ParserException);
}

TEST_CASE("std_unordered_map_empty")
{
  using Map = std::unordered_map<std::string, int>;
  const auto yaml = YAML::Load(yaml_to_str(YAML::Node(Map{})));
  REQUIRE(yaml.IsMap());
  REQUIRE(yaml.as<Map>().empty());
}

TEST_CASE("std_unordered_map_rejects_non_maps")
{
  using Map = std::unordered_map<std::string, int>;
  REQUIRE_THROWS_AS(YAML::Load("scalar").as<Map>(), YAML::BadConversion);
  REQUIRE_THROWS_AS(YAML::Load("[1, 2]").as<Map>(), YAML::BadConversion);
}

using MyVariant = std::variant<double, std::string, int>;

template<>
struct ezconfig::variant_hana_maps<MyVariant>
{
  static constexpr auto value = boost::hana::make_tuple(
    boost::hana::make_pair("!double", boost::hana::type_c<double>),
    boost::hana::make_pair("!int", boost::hana::type_c<int>),
    boost::hana::make_pair("!string", boost::hana::type_c<std::string>));
};

TEST_CASE("variant")
{
  const auto x = YAML::Load("!double 3.14").as<MyVariant>();
  REQUIRE(x.index() == 0);
  REQUIRE_THAT(std::get<double>(x), Catch::Matchers::WithinRel(3.14));

  const auto y = YAML::Load("!string 3.14").as<MyVariant>();
  REQUIRE(y.index() == 1);
  REQUIRE(std::get<std::string>(y) == "3.14");

  const auto z = YAML::Load("!int 3").as<MyVariant>();
  REQUIRE(z.index() == 2);
  REQUIRE(std::get<int>(z) == 3);

  REQUIRE_THROWS_AS(YAML::Load("!undefined 3.14").as<MyVariant>(), YAML::BadConversion);
  REQUIRE_THROWS_AS(YAML::Load("!double hello").as<MyVariant>(), YAML::BadConversion);
}

TEST_CASE("variant_vec")
{
  const std::string yaml_str = R"(
- !double
  3.14
- !int
  3
- !string
  3.14
- !double
  6.14
)";

  const auto data = YAML::Load(yaml_str).as<std::vector<MyVariant>>();

  REQUIRE(data.size() == 4);
  REQUIRE(data[0].index() == 0);
  REQUIRE(std::get<double>(data[0]) == 3.14);
  REQUIRE(data[1].index() == 2);
  REQUIRE(std::get<int>(data[1]) == 3);
  REQUIRE(data[2].index() == 1);
  REQUIRE(std::get<std::string>(data[2]) == "3.14");
  REQUIRE(data[3].index() == 0);
  REQUIRE(std::get<double>(data[3]) == 6.14);
}

TEST_CASE("variant_map")
{
  const std::string yaml_str = R"(
first_item: !double
            3.14
second_item: !int
             3
third_item: !string
  3.14
fourth_item: !double 6.14
)";

  const auto data = YAML::Load(yaml_str).as<std::unordered_map<std::string, MyVariant>>();

  REQUIRE(data.size() == 4);
  REQUIRE(data.at("first_item").index() == 0);
  REQUIRE(std::get<double>(data.at("first_item")) == 3.14);
  REQUIRE(data.at("second_item").index() == 2);
  REQUIRE(std::get<int>(data.at("second_item")) == 3);
  REQUIRE(data.at("third_item").index() == 1);
  REQUIRE(std::get<std::string>(data.at("third_item")) == "3.14");
  REQUIRE(data.at("fourth_item").index() == 0);
  REQUIRE(std::get<double>(data.at("fourth_item")) == 6.14);
}

TEST_CASE("stl_chrono")
{
  using namespace std::chrono_literals;

  REQUIRE(YAML::Load("5ns").as<std::chrono::nanoseconds>() == 5ns);
  REQUIRE(YAML::Load("5ns").as<std::chrono::hours>() == 0h);  // casts away precision..
  REQUIRE(YAML::Load("5us").as<std::chrono::microseconds>() == 5us);
  REQUIRE(YAML::Load("5ms").as<std::chrono::milliseconds>() == 5ms);
  REQUIRE(YAML::Load("5s").as<std::chrono::seconds>() == 5s);
  REQUIRE(YAML::Load("5m").as<std::chrono::minutes>() == 300s);
  REQUIRE(YAML::Load("5h").as<std::chrono::hours>() == 5h);
  REQUIRE(YAML::Load("5h").as<std::chrono::nanoseconds>() == 5h);
  REQUIRE(YAML::Load("+5s").as<std::chrono::seconds>() == 5s);
  REQUIRE(YAML::Load("-1500ms").as<std::chrono::seconds>() == -1s);
  REQUIRE(YAML::Load("9223372036854775807ns").as<std::chrono::nanoseconds>().count()
          == std::numeric_limits<std::int64_t>::max());
  REQUIRE(YAML::Load("-9223372036854775808ns").as<std::chrono::nanoseconds>().count()
          == std::numeric_limits<std::int64_t>::min());
}

TEST_CASE("stl_chrono_invalid")
{
  REQUIRE_THROWS_AS(YAML::Load("+-5s").as<std::chrono::seconds>(), YAML::ParserException);
  REQUIRE_THROWS_AS(YAML::Load("5").as<std::chrono::seconds>(), YAML::ParserException);
  REQUIRE_THROWS_AS(YAML::Load("1.5s").as<std::chrono::seconds>(), YAML::ParserException);
  REQUIRE_THROWS_AS(YAML::Load("10xs").as<std::chrono::seconds>(), YAML::ParserException);
  REQUIRE_THROWS_AS(YAML::Load("5d").as<std::chrono::seconds>(), YAML::ParserException);
  REQUIRE_THROWS_AS(YAML::Load("9223372036854775808ns").as<std::chrono::nanoseconds>(), YAML::ParserException);
  REQUIRE_THROWS_AS(YAML::Load("-9223372036854775809ns").as<std::chrono::nanoseconds>(), YAML::ParserException);
}

TEST_CASE("stl_chrono_conversion_overflow")
{
  REQUIRE_THROWS_AS(YAML::Load("9223372037s").as<std::chrono::nanoseconds>(), YAML::ParserException);
  REQUIRE_THROWS_AS(YAML::Load("-9223372037s").as<std::chrono::nanoseconds>(), YAML::ParserException);

  using TwoSeconds = std::chrono::duration<std::int64_t, std::ratio<2>>;
  REQUIRE(YAML::Node(TwoSeconds{3}).Scalar() == "6000000000ns");
  REQUIRE_THROWS_AS(YAML::Node(TwoSeconds{std::numeric_limits<std::int64_t>::max()}), YAML::RepresentationException);
}

TEST_CASE("stl_chrono_custom_period")
{
  using Tick = std::chrono::duration<std::int64_t, std::ratio<1, 60>>;

  REQUIRE_THROWS_AS(YAML::Node(Tick{1}), YAML::RepresentationException);
  REQUIRE_THROWS_AS(YAML::Node(Tick{-1}), YAML::RepresentationException);

  const auto exact = YAML::Node(Tick{3});
  REQUIRE(exact.Scalar() == "50000000ns");
  REQUIRE(exact.as<Tick>() == Tick{3});
  REQUIRE(YAML::Load("-49999999ns").as<Tick>() == Tick{-2});
}

TEST_CASE("stl_chrono_round_trip")
{
  using namespace std::chrono_literals;
  auto check = []<typename Duration>(Duration value) {
    REQUIRE(YAML::Load(yaml_to_str(YAML::Node(value))).as<Duration>() == value);
  };

  check(5ns);
  check(5us);
  check(5ms);
  check(5s);
  check(5min);
  check(5h);
}

TEST_CASE("stl_filesystem")
{
  REQUIRE(YAML::Load("my/file").as<std::filesystem::path>() == std::filesystem::path("my/file"));
}

struct MyStruct
{
  MyVariant member1;
  std::vector<MyVariant> member2;
  std::optional<std::string> member3;
};

BOOST_HANA_ADAPT_STRUCT(MyStruct, member1, member2, member3);

TEST_CASE("boost_hana")
{
  const std::string yaml_str = R"(
member1: !string
  hello
member2:
  - !int
    5
  - !int
    6
member3: null
)";

  const auto data = YAML::Load(yaml_str).as<MyStruct>();

  REQUIRE(data.member1 == MyVariant("hello"));
  REQUIRE(data.member2.size() == 2);
  REQUIRE(data.member2[0] == MyVariant(5));
  REQUIRE(data.member2[1] == MyVariant(6));
  REQUIRE(data.member3 == std::nullopt);
}

TEST_CASE("eigen_vec_static")
{
  REQUIRE(YAML::Load("[1., 2., 3.]").as<Eigen::Vector3d>().isApprox(Eigen::Vector3d{1, 2, 3}));
  auto vec_str = R"(
x: 1.
y: 2.
z: 3.
  )";
  REQUIRE(YAML::Load(vec_str).as<Eigen::Vector3d>().isApprox(Eigen::Vector3d{{1, 2, 3}}));
  REQUIRE(YAML::Load("[1., 2., 3., 4.]").as<Eigen::Vector4d>().isApprox(Eigen::Vector4d{1, 2, 3, 4}));
}

TEST_CASE("eigen_vec_wrongsize")
{
  REQUIRE_THROWS_AS(YAML::Load("[1., 2., 3., 4.]").as<Eigen::Vector3d>(), YAML::ParserException);
}

TEST_CASE("eigen_vec_map_wrongsize")
{
  REQUIRE_THROWS_AS(YAML::Load("{x: 1.}").as<Eigen::Vector2d>(), YAML::ParserException);
  REQUIRE_THROWS_AS(YAML::Load("{x: 1., y: 2., z: 3.}").as<Eigen::Vector2d>(), YAML::ParserException);
}

TEST_CASE("eigen_vec_map_coordinates")
{
  REQUIRE(YAML::Load("{x: 1}").as<Eigen::VectorXd>().isApprox(Eigen::VectorXd{{1}}));
  REQUIRE(YAML::Load("{y: 2, x: 1}").as<Eigen::VectorXd>().isApprox(Eigen::Vector2d{1, 2}));
  REQUIRE_THROWS_AS(YAML::Load("{x: 1, x: 2}").as<Eigen::Vector2d>(), YAML::ParserException);
  REQUIRE_THROWS_AS(YAML::Load("{x: 1, z: 3}").as<Eigen::Vector2d>(), YAML::ParserException);
}

TEST_CASE("eigen_vec_map_rejects_invalid_coordinates")
{
  const Eigen::VectorXd original{{7, 8}};
  auto vec = original;
  for (const auto * input : {"{}", "{yaw: 1}", "{y: 2}", "{x: 1, z: 3}", "{x: 1, y: 2, y: 3}"}) {
    CAPTURE(input);
    REQUIRE_THROWS_AS(YAML::convert<Eigen::VectorXd>::decode(YAML::Load(input), vec), YAML::ParserException);
    REQUIRE(vec.isApprox(original));
  }
  REQUIRE_THROWS_AS(YAML::convert<Eigen::VectorXd>::decode(YAML::Load("{x: 1, y: bad}"), vec), YAML::BadConversion);
  REQUIRE(vec.isApprox(original));
}

TEST_CASE("eigen_mat_static")
{
  REQUIRE(YAML::Load("[[1., 2., 3.], [4., 5., 6.]]")
            .as<Eigen::Matrix<double, 2, 3>>()
            .isApprox(Eigen::MatrixXd{{1, 2, 3}, {4, 5, 6}}));
}

TEST_CASE("eigen_mat_static_wrongsize")
{
  using Matrix = Eigen::Matrix<double, 2, 3>;
  REQUIRE_THROWS_AS(YAML::Load("[[1., 2., 3.]]").as<Matrix>(), YAML::ParserException);
  REQUIRE_THROWS_AS(YAML::Load("[[1., 2.], [3., 4.]]").as<Matrix>(), YAML::ParserException);
}

TEST_CASE("eigen_vec_dynamic")
{
  REQUIRE(YAML::Load("[1., 2., 3.]").as<Eigen::VectorXd>().isApprox(Eigen::VectorXd{{1, 2, 3}}));
  auto vec_str = R"(
x: 1.
y: 2.
z: 3.
  )";
  REQUIRE(YAML::Load(vec_str).as<Eigen::VectorXd>().isApprox(Eigen::Vector3d{{1, 2, 3}}));
  REQUIRE(YAML::Load("[1., 2., 3., 4.]").as<Eigen::VectorXd>().isApprox(Eigen::VectorXd{{1, 2, 3, 4}}));
}

TEST_CASE("eigen_mat_dynamic")
{
  REQUIRE(
    YAML::Load("[[1., 2., 3.], [4., 5., 6.]]").as<Eigen::MatrixXd>().isApprox(Eigen::MatrixXd{{1, 2, 3}, {4, 5, 6}}));
}

TEST_CASE("eigen_mat_partially_dynamic")
{
  using FixedRows = Eigen::Matrix<double, 2, Eigen::Dynamic>;
  using FixedCols = Eigen::Matrix<double, Eigen::Dynamic, 3>;
  const auto input = YAML::Load("[[1., 2., 3.], [4., 5., 6.]]");
  const Eigen::MatrixXd expected{{1, 2, 3}, {4, 5, 6}};
  REQUIRE(input.as<FixedRows>().isApprox(expected));
  REQUIRE(input.as<FixedCols>().isApprox(expected));
}

TEST_CASE("eigen_mat_empty") { REQUIRE_THROWS_AS(YAML::Load("[]").as<Eigen::MatrixXd>(), YAML::ParserException); }

TEST_CASE("eigen_mat_wrongsize")
{
  const Eigen::MatrixXd original{{7, 8}, {9, 10}};
  Eigen::MatrixXd matrix = original;
  const auto input = YAML::Load("[[1., 2., 3.], [4., 5.]]");
  REQUIRE_THROWS_AS(YAML::convert<Eigen::MatrixXd>::decode(input, matrix), YAML::ParserException);
  REQUIRE(matrix.rows() == original.rows());
  REQUIRE(matrix.cols() == original.cols());
  REQUIRE(matrix.isApprox(original));
}

TEST_CASE("eigen_quat")
{
  auto quat_str1 = R"(
w: 0.
x: 0.
y: 0.
z: 1.
  )";
  REQUIRE(YAML::Load(quat_str1).as<Eigen::Quaterniond>().isApprox(Eigen::Quaterniond{0, 0, 0, 1}));

  auto quat_str2 = R"(
qw: 0.
qx: 0.
qy: 0.
qz: 1.
  )";
  REQUIRE(YAML::Load(quat_str2).as<Eigen::Quaterniond>().isApprox(Eigen::Quaterniond{0, 0, 0, 1}));
}

TEST_CASE("smooth_so2")
{
  const smooth::SO2d expected{std::atan2(4., 3.)};
  REQUIRE(YAML::Load("{qz: 4., qw: 3.}").as<smooth::SO2d>().isApprox(expected));
  REQUIRE(YAML::Load("{z: 4., w: 3.}").as<smooth::SO2d>().isApprox(expected));
  REQUIRE(YAML::Load("{qz: 4e200, qw: 3e200}").as<smooth::SO2d>().isApprox(expected));
  REQUIRE(YAML::Load("{z: 4e-200, w: 3e-200}").as<smooth::SO2d>().isApprox(expected));
  REQUIRE(YAML::Load("0.5").as<smooth::SO2d>().isApprox(smooth::SO2d{0.5}));
}

TEST_CASE("smooth_so2_rejects_nonfinite_rotations")
{
  REQUIRE_THROWS_AS(YAML::Load(".nan").as<smooth::SO2d>(), YAML::BadConversion);
  REQUIRE_THROWS_AS(YAML::Load("{qz: 1, qw: .inf}").as<smooth::SO2d>(), YAML::BadConversion);
  REQUIRE_THROWS_AS(YAML::Load("{z: .nan, w: 1}").as<smooth::SO2d>(), YAML::BadConversion);
}

TEST_CASE("smooth_so2_rejects_invalid_maps")
{
  REQUIRE_THROWS_AS(YAML::Load("{qz: 0., qw: 0.}").as<smooth::SO2d>(), YAML::BadConversion);
  REQUIRE_THROWS_AS(YAML::Load("{qz: 4.}").as<smooth::SO2d>(), YAML::BadConversion);
  REQUIRE_THROWS_AS(YAML::Load("{qw: 3.}").as<smooth::SO2d>(), YAML::BadConversion);
  REQUIRE_THROWS_AS(YAML::Load("{z: 4.}").as<smooth::SO2d>(), YAML::BadConversion);
  REQUIRE_THROWS_AS(YAML::Load("{w: 3.}").as<smooth::SO2d>(), YAML::BadConversion);
}

TEST_CASE("smooth_se2")
{
  const smooth::SE2d expected{smooth::SO2d{std::atan2(4., 3.)}, Eigen::Vector2d{1, -2}};
  REQUIRE(YAML::Load("{x: 1., y: -2., qz: 4., qw: 3.}").as<smooth::SE2d>().isApprox(expected));
  const auto with_yaw = YAML::Load("{yaw: 0, y: -2, x: 1, frame: map}").as<smooth::SE2d>();
  REQUIRE(with_yaw.isApprox(smooth::SE2d{smooth::SO2d{0.}, Eigen::Vector2d{1, -2}}));
  REQUIRE(YAML::Load("{translation: [1., -2.], orientation: {z: 4., w: 3.}}")
            .as<smooth::SE2d>()
            .isApprox(expected));
}

TEST_CASE("smooth_so3_scaled_quaternions")
{
  const smooth::SO3d expected{Eigen::Quaterniond{0.6, 0., 0., 0.8}};
  REQUIRE(YAML::Load("{w: 3e200, x: 0, y: 0, z: 4e200}").as<smooth::SO3d>().isApprox(expected));
  REQUIRE(YAML::Load("{qw: 3e-200, qx: 0, qy: 0, qz: 4e-200}").as<smooth::SO3d>().isApprox(expected));
}

TEST_CASE("smooth_so3_rejects_invalid_rotations")
{
  REQUIRE_THROWS_AS(YAML::Load("{w: 0, x: 0, y: 0, z: 0}").as<smooth::SO3d>(), YAML::BadConversion);
  REQUIRE_THROWS_AS(YAML::Load("{qw: 1, qx: .nan, qy: 0, qz: 0}").as<smooth::SO3d>(), YAML::BadConversion);
  REQUIRE_THROWS_AS(YAML::Load("{w: 1, x: 0, y: -.inf, z: 0}").as<smooth::SO3d>(), YAML::BadConversion);
}

TEST_CASE("smooth")
{
  auto quat_str = R"(
w: 0.
x: 0.
y: 0.
z: 1.
  )";

  auto pose_str1 = R"(
translation:
  x: 1.
  y: -1.
  z: 1.
orientation:
  w: 0.
  x: 0.
  y: 0.
  z: 1.
  )";

  auto pose_str2 = R"(
  frame: map
  x: 1.
  y: -1.
  z: 1.
  qw: 0.
  qx: 0.
  qy: 0.
  qz: 1.
  )";

  REQUIRE(YAML::Load(quat_str).as<smooth::SO3d>().isApprox(smooth::SO3d(Eigen::Quaterniond{0, 0, 0, 1})));
  REQUIRE(YAML::Load(pose_str1).as<smooth::SE3d>().isApprox(
    smooth::SE3d(smooth::SO3d{Eigen::Quaterniond{0, 0, 0, 1}}, Eigen::Vector3d{1, -1, 1})));
  REQUIRE(YAML::Load(pose_str2).as<smooth::SE3d>().isApprox(
    smooth::SE3d(smooth::SO3d{Eigen::Quaterniond{0, 0, 0, 1}}, Eigen::Vector3d{1, -1, 1})));
}

enum class TestEnum {
  VALUE_1,
  VALUE_2,
  VALUE_3,
};

enum TestUnscopedEnum { TEST_UNSCOPED_VALUE };

static_assert(ezconfig::ScopedEnum<TestEnum>);
static_assert(!ezconfig::ScopedEnum<TestUnscopedEnum>);
static_assert(!ezconfig::ScopedEnum<int>);

TEST_CASE("enum")
{
  REQUIRE(YAML::Load("VALUE_1").as<TestEnum>() == TestEnum::VALUE_1);
  REQUIRE(YAML::Load("VALUE_3").as<TestEnum>() == TestEnum::VALUE_3);
  REQUIRE_THROWS(YAML::Load("VALUE_4").as<TestEnum>());
}
