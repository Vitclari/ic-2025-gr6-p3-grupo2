cmake_minimum_required(VERSION 3.15)

include_directories(${PNG_INCLUDE_DIR})
include_directories(${PROJECT_SOURCE_DIR}/libjpeg/build)
include_directories(${PROJECT_SOURCE_DIR}/libjpeg)

# -------------------------------
# Librería base (versión secuencial)
# -------------------------------
add_library(utils image.h image.cc dct.h dct.cc)
target_link_libraries(utils PRIVATE PNG::PNG ${PROJECT_SOURCE_DIR}/libjpeg/build/libjpeg.a)

# -------------------------------
# Librería OpenMP
# -------------------------------
add_library(utils_openmp image.h image_openmp.cc dct.h dct_openmp.cc)
target_compile_options(utils_openmp PRIVATE -fopenmp)
target_link_libraries(utils_openmp PRIVATE PNG::PNG ${PROJECT_SOURCE_DIR}/libjpeg/build/libjpeg.a gomp)
