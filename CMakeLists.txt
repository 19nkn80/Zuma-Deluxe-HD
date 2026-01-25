cmake_minimum_required(VERSION 3.15)
project(ZumaHD LANGUAGES C VERSION 0.1.0)

# Fix für multiple definitions
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -fcommon")

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# Use system libraries
find_package(SDL2 REQUIRED)
find_package(SDL2_image REQUIRED)
find_package(EXPAT REQUIRED)

# Source files
file(GLOB_RECURSE SOURCES "src/*.c")

# Executable
add_executable(${PROJECT_NAME} ${SOURCES})

# Include directories
target_include_directories(${PROJECT_NAME} PRIVATE 
    ${SDL2_INCLUDE_DIRS}
    ${EXPAT_INCLUDE_DIRS}
    ${PROJECT_SOURCE_DIR}/lib/bass/c
    ${PROJECT_SOURCE_DIR}/lib/bass-fx/C
    ${PROJECT_SOURCE_DIR}/include
)

# Link libraries
target_link_libraries(${PROJECT_NAME} 
    ${SDL2_LIBRARIES}
    SDL2_image
    ${EXPAT_LIBRARIES}
    ${PROJECT_SOURCE_DIR}/lib/bass/libs/x86_64/libbass.so
    ${PROJECT_SOURCE_DIR}/lib/bass-fx/libs/x86_64/libbass_fx.so
    m
)
