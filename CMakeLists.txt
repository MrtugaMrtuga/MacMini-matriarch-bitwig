cmake_minimum_required(VERSION 3.18)
project(MatriarchControl VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CLAP_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/clap/include")

add_library(MatriarchControl MODULE src/plugin.cpp)
target_include_directories(MatriarchControl PRIVATE "${CLAP_INCLUDE_DIR}" "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_options(MatriarchControl PRIVATE
  $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-Wall -Wextra -Wpedantic -fvisibility=hidden>
)

if(APPLE)
  set_target_properties(MatriarchControl PROPERTIES
    BUNDLE TRUE
    BUNDLE_EXTENSION "clap"
    OUTPUT_NAME "Matriarch Control"
    MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/cmake/Info.plist.in"
    XCODE_ATTRIBUTE_WRAPPER_EXTENSION "clap"
  )
else()
  set_target_properties(MatriarchControl PROPERTIES
    PREFIX ""
    SUFFIX ".clap"
    OUTPUT_NAME "Matriarch Control"
  )
endif()

enable_testing()
add_executable(matriarch_tests tests/test_matriarch.cpp src/plugin.cpp)
target_include_directories(matriarch_tests PRIVATE "${CLAP_INCLUDE_DIR}" "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_options(matriarch_tests PRIVATE
  $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-Wall -Wextra -Wpedantic>
)
add_test(NAME MatriarchClapUnitTests COMMAND matriarch_tests)
