cmake_minimum_required(VERSION 3.21)
project(carven_consumer LANGUAGES CXX)
find_package(Carven CONFIG REQUIRED)

add_library(math_native STATIC crafts/math/value.cpp)
target_include_directories(math_native PRIVATE crafts/math)

add_library(bridge STATIC)
carven_target_sources(bridge NO_ENTRY bridge.cv)
target_link_libraries(bridge PRIVATE math_native)

add_executable(native main.cpp)
target_link_libraries(native PRIVATE bridge)

add_executable(app)
carven_target_sources(app app.cv)

add_executable(suite)
carven_target_sources(suite TESTS checks/suite.cv)

enable_testing()
add_test(NAME native COMMAND native)
set_tests_properties(native PROPERTIES PASS_REGULAR_EXPRESSION "42")
add_test(NAME app COMMAND app)
set_tests_properties(app PROPERTIES PASS_REGULAR_EXPRESSION "folder.*file")
add_test(NAME suite COMMAND suite)
