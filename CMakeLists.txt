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
    lib/bass/c
    lib/bass-fx/C
    include
)

# Verwende relative Link-Verzeichnisse (relativ zum Build-Ordner)
set(BASS_LIB_DIR "${CMAKE_SOURCE_DIR}/lib/bass/libs/x86_64")
set(BASSFX_LIB_DIR "${CMAKE_SOURCE_DIR}/lib/bass-fx/libs/x86_64")
link_directories(${BASS_LIB_DIR} ${BASSFX_LIB_DIR})

# Link libraries (verwende Bibliotheksnamen, Linker nutzt die oben angegebenen -L Pfade)
target_link_libraries(${PROJECT_NAME} 
    ${SDL2_LIBRARIES}
    SDL2_image
    ${EXPAT_LIBRARIES}
    ${CMAKE_SOURCE_DIR}/lib/bass/libs/x86_64/libbass.so
    ${CMAKE_SOURCE_DIR}/lib/bass-fx/libs/x86_64/libbass_fx.so
    m
)

# Copy the content/ subfolders into the build tree so runtime relative paths work
add_custom_target(copy_content ALL
    COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_BINARY_DIR}/content
    COMMAND ${CMAKE_SOURCE_DIR}/tools/copy_content.sh ${CMAKE_SOURCE_DIR}/content ${CMAKE_BINARY_DIR}/content
    COMMENT "Copy regular files from content/ to ${CMAKE_BINARY_DIR}/content using rsync (skips symlinks)"
)

add_dependencies(${PROJECT_NAME} copy_content)

# Optional unit tests
option(BUILD_TESTS "Build unit tests" ON)
if(BUILD_TESTS)
    add_executable(test_gap tests/test_gap.c)
    target_include_directories(test_gap PRIVATE ${SDL2_INCLUDE_DIRS} ${EXPAT_INCLUDE_DIRS} include)
    enable_testing()
    add_test(NAME test_gap COMMAND ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/test_gap)
endif()
