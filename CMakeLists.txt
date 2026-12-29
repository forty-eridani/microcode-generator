cmake_minimum_required(VERSION 3.20)
project(microcode-generator)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_BUILD_TYPE Debug)

set(SOURCE_FILES src/c/main.c src/c/Token.c src/c/Parser.c 
	src/c/ConfigParser.c src/c/RoutineParser.c)
set(INCLUDE_DIR src/include)
set(OUT_TARGET microgen)
set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

add_executable(${OUT_TARGET})
target_link_libraries(${OUT_TARGET} PUBLIC m)
target_include_directories(${OUT_TARGET} PUBLIC ${INCLUDE_DIR})
target_sources(${OUT_TARGET} PUBLIC ${SOURCE_FILES})
