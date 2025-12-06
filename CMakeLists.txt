cmake_minimum_required(VERSION 3.30)

project(
    app
    LANGUAGES CXX C
)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

option(BUILD_SHARED_LIBS "Build using shared libraries" OFF)

find_package(Boost REQUIRED)
find_package(PCL REQUIRED)
find_package(Qt6 COMPONENTS Widgets OpenGLWidgets REQUIRED)

include(GenerateExportHeader)

file(GLOB_RECURSE HEADER_FILES src/*.h include/*.h)
file(GLOB_RECURSE SOURCE_FILES src/*.cpp src/*.cxx)

add_library(
    ${PROJECT_NAME}
)

generate_export_header(
    ${PROJECT_NAME}
    BASE_NAME ${PROJECT_NAME}
    EXPORT_FILE_NAME ${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}_export.h
)

target_sources(
    ${PROJECT_NAME}
    PRIVATE
    ${HEADER_FILES}
    ${SOURCE_FILES}
)

target_include_directories(
    ${PROJECT_NAME}
    PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include/
    ${CMAKE_CURRENT_BINARY_DIR}
    PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src/
)

target_precompile_headers(
    ${PROJECT_NAME}
    PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src/pch.h
)

target_link_libraries(
    ${PROJECT_NAME}
    PUBLIC
    ${PCL_LIBRARIES}
    Qt6::Widgets
    Qt6::OpenGLWidgets
)

target_compile_features(
    ${PROJECT_NAME}
    PUBLIC
    cxx_std_20
)

target_compile_definitions(
    ${PROJECT_NAME}
    PUBLIC
    ROOT_DIR="${CMAKE_CURRENT_SOURCE_DIR}/"
)

if (WIN32)
    target_compile_definitions(
        ${PROJECT_NAME}
        PUBLIC
        NOMINMAX
        WIN32_LEAN_AND_MEAN
    )
endif ()

add_subdirectory(sample)