cmake_minimum_required(VERSION 3.22)

project(prbs LANGUAGES CXX)

include(CTest)

add_library(prbs INTERFACE)
target_include_directories(prbs INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})

if(BUILD_TESTING)

include(FetchContent)

FetchContent_Declare(catch2
  GIT_REPOSITORY https://github.com/catchorg/Catch2.git
  GIT_TAG v3.10.0
)

FetchContent_MakeAvailable(catch2)

add_executable(prbs_test prbs_test.cpp prbs_check.cpp)
target_link_libraries(prbs_test PRIVATE Catch2::Catch2WithMain prbs)

add_test(NAME prbs_test COMMAND prbs_test)

endif()