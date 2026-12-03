cmake_minimum_required(VERSION 3.25)
project(HomeAutomation LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

find_package(Threads REQUIRED)
find_package(nlohmann_json REQUIRED)

add_executable(HomeAutomation)

target_sources(HomeAutomation
  PRIVATE
  src/Bme280.cpp
  src/Configuration.cpp
  src/GpioController.cpp
  src/HomeAutomation.cpp
  src/HttpServer.cpp
  src/I2cDevice.cpp
  src/Logger.cpp
  src/RadioSocket.cpp
  src/SensorMonitor.cpp
  
  PUBLIC
  FILE_SET HEADERS
  BASE_DIRS include
)

target_compile_options(HomeAutomation PRIVATE -Wall -Wextra -Wno-psabi)

target_link_libraries(HomeAutomation
  PRIVATE
  cpp-httplib
  gpiod
  Threads::Threads
  nlohmann_json::nlohmann_json)
