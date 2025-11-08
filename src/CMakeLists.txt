cmake_minimum_required(VERSION 3.15)
project(detect)

add_subdirectory(utils)
include_directories(${PROJECT_SOURCE_DIR})
include_directories(${PNG_INCLUDE_DIR})
include_directories(${PROJECT_SOURCE_DIR}/libjpeg/build)
include_directories(${PROJECT_SOURCE_DIR}/libjpeg)

set(EXECUTABLE_OUTPUT_PATH ${CMAKE_BINARY_DIR})

# -------------------------------
# Ejecutable secuencial
# -------------------------------
add_executable(detect_sequential main.cc)
target_link_libraries(detect_sequential PRIVATE PNG::PNG ${PROJECT_SOURCE_DIR}/libjpeg/build/libjpeg.a utils)

# -------------------------------
# Ejecutable OpenMP
# -------------------------------
add_executable(detect_openmp main_openmp.cc)
target_compile_options(detect_openmp PRIVATE -fopenmp)
target_link_libraries(detect_openmp PRIVATE PNG::PNG ${PROJECT_SOURCE_DIR}/libjpeg/build/libjpeg.a utils_openmp gomp)

# -------------------------------
# Ejecutable Async
# -------------------------------
add_executable(detect_async main_async.cc)
target_link_libraries(detect_async PRIVATE PNG::PNG ${PROJECT_SOURCE_DIR}/libjpeg/build/libjpeg.a utils pthread)
