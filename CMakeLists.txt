cmake_minimum_required(VERSION 3.16)

# Use gcc/g++ (must be set before project()).
# Can still be overridden with -DCMAKE_CXX_COMPILER=...
if(NOT DEFINED CMAKE_C_COMPILER)
  set(CMAKE_C_COMPILER gcc)
endif()
if(NOT DEFINED CMAKE_CXX_COMPILER)
  set(CMAKE_CXX_COMPILER g++)
endif()

project(pyrnt LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Default to an optimized build if none is specified
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# All .cpp files next to this file and under src/
file(GLOB SOURCES CONFIGURE_DEPENDS
  ${CMAKE_SOURCE_DIR}/*.cpp
  ${CMAKE_SOURCE_DIR}/src/*.cpp
)

find_package(Python COMPONENTS Interpreter Development REQUIRED)
find_package(pybind11 CONFIG REQUIRED)
pybind11_add_module(${PROJECT_NAME} ${SOURCES})
target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra)

# Select the GPIO library: cmake -DGPIO_BACKEND=lgpio  or  -DGPIO_BACKEND=gpiod
# Both gpio_rpi_*.cpp files are compiled, but the define leaves only one non-empty.
set(GPIO_BACKEND lgpio CACHE STRING "GPIO library to use: lgpio or gpiod")
set_property(CACHE GPIO_BACKEND PROPERTY STRINGS lgpio gpiod)

if(GPIO_BACKEND STREQUAL "lgpio")
  target_compile_definitions(${PROJECT_NAME} PRIVATE GPIO_BACKEND_RPI_LGPIO)
  target_link_libraries(${PROJECT_NAME} PRIVATE lgpio)
elseif(GPIO_BACKEND STREQUAL "gpiod")
  # The code uses the v2 API, which does not exist in libgpiod 1.x
  find_package(PkgConfig REQUIRED)
  pkg_check_modules(GPIOD REQUIRED IMPORTED_TARGET libgpiod>=2.0)
  target_compile_definitions(${PROJECT_NAME} PRIVATE GPIO_BACKEND_RPI_GPIOD)
  target_link_libraries(${PROJECT_NAME} PRIVATE PkgConfig::GPIOD)
else()
  message(FATAL_ERROR "GPIO_BACKEND must be lgpio or gpiod, not '${GPIO_BACKEND}'")
endif()

# Define DEBUG in debug builds
target_compile_definitions(${PROJECT_NAME} PRIVATE $<$<CONFIG:Debug>:DEBUG>)

# Uncomment if you have an include/ folder for headers
# target_include_directories(${PROJECT_NAME} PRIVATE ${CMAKE_SOURCE_DIR}/include)