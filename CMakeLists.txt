cmake_minimum_required(VERSION 4.0)
project(3DIrc)

set(CMAKE_CXX_STANDARD 20)

add_executable(3DIrc main.cpp)
target_link_libraries(3DIrc ctru m)

ctr_create_3dsx(3DIrc)