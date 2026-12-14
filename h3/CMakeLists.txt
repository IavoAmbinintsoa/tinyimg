cmake_minimum_required(VERSION 3.16)
project(tinyimg_h3 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

find_package(JPEG REQUIRED)
find_package(HDF5 REQUIRED COMPONENTS C)
find_library(MATIO_LIBRARY NAMES matio REQUIRED)
find_path(MATIO_INCLUDE_DIR NAMES matio.h REQUIRED)

add_executable(h3_experiment
    src/main.cpp
    src/Jpeg.cpp
    src/MatGroundTruth.cpp
    src/NyuReader.cpp
    src/CoreOperators.cpp
    src/Filters.cpp
    src/Features.cpp
    src/Dataset.cpp
    src/LogisticRegression.cpp
    src/Metrics.cpp
    src/Experiment.cpp
)

target_include_directories(h3_experiment PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/..
    ${MATIO_INCLUDE_DIR}
    ${HDF5_INCLUDE_DIRS}
)
target_link_libraries(h3_experiment PRIVATE
    ${JPEG_LIBRARIES}
    ${HDF5_LIBRARIES}
    ${MATIO_LIBRARY}
)
target_compile_options(h3_experiment PRIVATE -Wall -Wextra -Wpedantic -O3)

add_executable(h3_plot src/plot.cpp)
target_compile_options(h3_plot PRIVATE -Wall -Wextra -Wpedantic -O2)

add_executable(h3_report src/report.cpp)
target_compile_options(h3_report PRIVATE -Wall -Wextra -Wpedantic -O2)

add_executable(h3_compare src/compare.cpp)
target_compile_options(h3_compare PRIVATE -Wall -Wextra -Wpedantic -O2)

add_executable(h3_ablation src/ablation.cpp)
target_compile_options(h3_ablation PRIVATE -Wall -Wextra -Wpedantic -O2)

enable_testing()

add_executable(h3_tests
    tests/test_core.cpp
    src/CoreOperators.cpp
    src/Filters.cpp
    src/Features.cpp
    src/LogisticRegression.cpp
    src/Metrics.cpp
)
target_include_directories(h3_tests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)
target_compile_options(h3_tests PRIVATE -Wall -Wextra -Wpedantic -O2)
add_test(NAME h3_core COMMAND h3_tests)
