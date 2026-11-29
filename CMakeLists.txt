cmake_minimum_required(VERSION 3.20)
project(SalesCRM_Capstone LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

file(GLOB SOURCES CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/src/*.cpp")
add_executable(SalesCRM_Capstone ${SOURCES})
target_include_directories(SalesCRM_Capstone PRIVATE "${PROJECT_SOURCE_DIR}/include")
if(MSVC)
  target_compile_options(SalesCRM_Capstone PRIVATE /W4)
else()
  target_compile_options(SalesCRM_Capstone PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_custom_command(TARGET SalesCRM_Capstone POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_directory
          "${PROJECT_SOURCE_DIR}/data" "${CMAKE_BINARY_DIR}/data")
