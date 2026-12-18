cmake_minimum_required(VERSION 3.16)
project(Laba6_SDTools LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(watermark_lib
    src/ImageBMP.cpp
    src/WatermarkProcessor.cpp
)

target_include_directories(watermark_lib PUBLIC include)

add_executable(watermark src/main.cpp)
target_link_libraries(watermark PRIVATE watermark_lib)

enable_testing()

add_executable(bmp_tests tests/ImageBMPTests.cpp)
target_link_libraries(bmp_tests PRIVATE watermark_lib)

add_test(NAME ImageBMPTests COMMAND bmp_tests)

add_executable(watermark_tests tests/WatermarkTests.cpp)
target_link_libraries(watermark_tests PRIVATE watermark_lib)

add_test(NAME WatermarkTests COMMAND watermark_tests)

add_test(NAME RunExample COMMAND watermark
    "${CMAKE_CURRENT_SOURCE_DIR}/examples/original.bmp"
    "${CMAKE_CURRENT_SOURCE_DIR}/examples/watermark.bmp"
    "${CMAKE_CURRENT_BINARY_DIR}/example-result.bmp"
)

add_test(NAME CompareExample COMMAND ${CMAKE_COMMAND} -E compare_files
    "${CMAKE_CURRENT_BINARY_DIR}/example-result.bmp"
    "${CMAKE_CURRENT_SOURCE_DIR}/examples/expected.bmp"
)

set_tests_properties(CompareExample PROPERTIES DEPENDS RunExample)