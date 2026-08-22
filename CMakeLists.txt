cmake_minimum_required(VERSION 3.25)
project(
  ducksu-trainer
  VERSION 0.0.1
  LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_INTERPROCEDURAL_OPTIMIZATION_RELEASE ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

file(
  GLOB_RECURSE
  DUCKSU_TRAINER_SOURCES
  CONFIGURE_DEPENDS
  "${CMAKE_SOURCE_DIR}/src/*.cpp"
  "${CMAKE_SOURCE_DIR}/src/*.c"
  "${CMAKE_SOURCE_DIR}/src/*.ui")

file(
  GLOB_RECURSE
  DUCKSU_TRAINER_HEADERS
  CONFIGURE_DEPENDS
  "${CMAKE_SOURCE_DIR}/include/*.hpp"
  "${CMAKE_SOURCE_DIR}/include/*.h")

find_package(Qt6 CONFIG REQUIRED COMPONENTS Widgets Core)
find_package(fmt CONFIG REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)
find_package(SqliteOrm CONFIG REQUIRED)
find_package(Boost REQUIRED COMPONENTS filesystem chrono)

qt_add_executable(
  ${PROJECT_NAME}
  ${DUCKSU_TRAINER_SOURCES}
  ${DUCKSU_TRAINER_HEADERS}
  "${CMAKE_SOURCE_DIR}/resources/resources.qrc")

if(LINUX)
  qt_import_plugins(
    ${PROJECT_NAME}
    INCLUDE_BY_TYPE
    platforms
    Qt6::QWaylandIntegrationPlugin)
endif()

target_compile_definitions(${PROJECT_NAME} PRIVATE GLFW_INCLUDE_NONE)
target_include_directories(${PROJECT_NAME} PRIVATE ${CMAKE_SOURCE_DIR}/include)
target_link_libraries(
  ${PROJECT_NAME}
  PRIVATE Qt6::Widgets
          fmt::fmt
          nlohmann_json::nlohmann_json
          sqlite_orm::sqlite_orm
          Boost::filesystem
          Boost::chrono)

if(APPLE)
  target_link_options(${PROJECT_NAME} PRIVATE $<$<CONFIG:Release>:-Wl,-dead_strip>)
else()
  target_link_options(
    ${PROJECT_NAME}
    PRIVATE
    $<$<CONFIG:Release>:-Wl,--as-needed
    -Wl,--gc-sections>)
endif()

# target_link_options(${PROJECT_NAME} PRIVATE
# $<$<CONFIG:Debug>:-fsanitize=address>)

target_compile_options(
  ${PROJECT_NAME}
  PRIVATE $<$<CONFIG:Release>:-O3
          -march=native
          -ffunction-sections
          -fdata-sections>)

target_compile_options(
  ${PROJECT_NAME}
  PRIVATE $<$<CONFIG:Debug>:-O1
          -g3
          # -fsanitize=address
          -fno-omit-frame-pointer
          -Wodr>)

set_property(TARGET ${PROJECT_NAME} PROPERTY INTERPROCEDURAL_OPTIMIZATION_RELEASE TRUE)
set_property(TARGET ${PROJECT_NAME} PROPERTY INTERPROCEDURAL_OPTIMIZATION_DEBUG FALSE)
