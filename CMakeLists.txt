cmake_minimum_required(VERSION 3.21)
project(graviteam-tactics-performance VERSION 1.0.1 LANGUAGES CXX)

if(NOT WIN32 OR MSVC)
	message(FATAL_ERROR "Build with MinGW-w64: cmake --preset mingw")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_SHARED_LIBRARY_PREFIX "")
add_compile_options(-Wall -Wextra -fno-exceptions -fno-rtti)
# no runtime DLLs: the game folder has none of them
add_link_options(-static)

add_library(performance SHARED src/performance.cpp)
set_source_files_properties(src/performance.cpp PROPERTIES COMPILE_DEFINITIONS "ENGINE_MAP=\"${CMAKE_SOURCE_DIR}/src/engine.map\"" OBJECT_DEPENDS ${CMAKE_SOURCE_DIR}/src/engine.map)

# cmake --install build --prefix "<game folder>"
install(TARGETS performance RUNTIME DESTINATION modkit/mods)
