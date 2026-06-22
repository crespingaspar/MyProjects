cmake_minimum_required(VERSION 3.16)
project(DungeonRPG)

set(CMAKE_CXX_STANDARD 17)

set(SFML_DIR "D:/SFML/SFML-2.6.1/lib/cmake/SFML")

find_package(SFML 2.6 COMPONENTS graphics window system REQUIRED)

add_executable(DungeonRPG main.cpp)

target_link_libraries(DungeonRPG PRIVATE sfml-graphics sfml-window sfml-system)