cmake_minimum_required(VERSION 3.20)
project(FC2MouseFix CXX)

if (NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
  message(FATAL_ERROR "Far Cry 2 is 32-bit: configure with -A Win32")
endif()

# Static CRT, so players need no Visual C++ redistributable.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

add_library(FC2MouseFix SHARED src/main.cpp)
target_include_directories(FC2MouseFix PRIVATE include)
set_target_properties(FC2MouseFix PROPERTIES CXX_STANDARD 20 PREFIX "")
