cmake_minimum_required(VERSION 3.15)
project(ZumaHD LANGUAGES C VERSION 0.1.0)

# Fix für multiple definitions
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -fcommon")

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# Use system libraries
find_package(SDL2 REQUIRED)
find_package(SDL2_image REQUIRED)
find_package(EXPAT REQUIRED)
#find_package(Vorbis CONFIG REQUIRED) # needs unreleased 1.3.8
find_package(PkgConfig QUIET REQUIRED)
pkg_check_modules(VorbisFile REQUIRED IMPORTED_TARGET vorbisfile)
find_package(libxmp CONFIG REQUIRED)

# Source files
file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS "src/*.c" "lib/*.c")

# Executable
add_executable(${PROJECT_NAME} ${SOURCES})

target_compile_definitions(${PROJECT_NAME} PRIVATE
    MA_USE_STDINT
    MA_NO_ENCODING MA_NO_FLAC MA_NO_MP3 MA_NO_GENERATION
    MA_NO_DEVICE_IO MA_NO_THREADING
    MA_DEBUG_OUTPUT
)

# Include directories
target_include_directories(${PROJECT_NAME} PRIVATE 
    ${SDL2_INCLUDE_DIRS}
    ${EXPAT_INCLUDE_DIRS}
    lib
    include
)

# Link libraries (verwende Bibliotheksnamen, Linker nutzt die oben angegebenen -L Pfade)
target_link_libraries(${PROJECT_NAME} 
    ${SDL2_LIBRARIES}
    SDL2_image
    ${EXPAT_LIBRARIES}
    #Vorbis::vorbisfile
    PkgConfig::VorbisFile
    libxmp::xmp_shared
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
