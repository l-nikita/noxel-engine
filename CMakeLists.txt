cmake_minimum_required( VERSION 3.24 )

project( noxel-engine
        VERSION 1.0.0
        LANGUAGES C CXX
)

# ------------------ Output Directories -----------------------
set( CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin )
set( CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin )
set( CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib )

# ------------------ C++ -----------------------
set( CMAKE_CXX_STANDARD 23 )
set( CMAKE_CXX_STANDARD_REQUIRED ON )
set( CMAKE_CXX_EXTENSIONS OFF )

# ------------------ Platform Specifics ------------------
if ( MSVC )
    # C4324: padding from alignas, we want it in the cbuffers
    set( NOXEL_COMPILE_OPTIONS /W4 /wd4324 /permissive- /utf-8 /MP )
    set( NOXEL_COMPILE_DEFINITIONS UNICODE _UNICODE )
else ()
    set( NOXEL_COMPILE_OPTIONS -Wall -Wextra -Wpedantic )
endif ()

set( PLATFORM_WIN32 FALSE CACHE INTERNAL "" )
set( PLATFORM_LINUX FALSE CACHE INTERNAL "" )

if ( WIN32 )
    set( PLATFORM_WIN32 TRUE CACHE INTERNAL "Target platform: Win32" )
    message( "Target platform: Win32" )
else ()
    if ( ${CMAKE_SYSTEM_NAME} STREQUAL "Linux" )
        set( PLATFORM_LINUX TRUE CACHE INTERNAL "Target platform: Linux" )
        message( "Target platform: Linux" )
    endif ()
endif ()

# ------------------ Dependencies ------------------
# Games outside of this repository link the engine, so they have to see its libraries too
set( CMAKE_FIND_PACKAGE_TARGETS_GLOBAL ON )

find_package( SDL3 REQUIRED CONFIG )
find_package( glm REQUIRED CONFIG )
find_package( Jolt REQUIRED CONFIG )
find_package( nlohmann_json REQUIRED CONFIG )
find_package( imgui REQUIRED CONFIG )
find_package( mimalloc REQUIRED CONFIG )
find_package( Stb REQUIRED )
find_path( TINYGLTF_INCLUDE_DIRS "tiny_gltf.h" )
find_package( tinyobjloader REQUIRED CONFIG )
find_package( boost_uuid REQUIRED CONFIG )
find_package( EnTT REQUIRED CONFIG )
#find_package(Tracy CONFIG REQUIRED)

set( CMAKE_FIND_PACKAGE_TARGETS_GLOBAL OFF )

set( DILIGENT_BUILD_TESTS OFF CACHE BOOL "" FORCE )
set( DILIGENT_NO_WEBGPU ON CACHE BOOL "" FORCE )

include( FetchContent )
FetchContent_Declare(
        DiligentCore
        GIT_REPOSITORY https://github.com/DiligentGraphics/DiligentCore.git
        GIT_TAG master
        GIT_SUBMODULES_RECURSE TRUE
        SOURCE_DIR _deps/DiligentCore
        PATCH_COMMAND ${CMAKE_COMMAND}
        -DDILIGENT_CORE_SOURCE_DIR=<SOURCE_DIR>
        -P ${CMAKE_CURRENT_LIST_DIR}/cmake/patch_diligent_core.cmake
)
FetchContent_MakeAvailable( DiligentCore )

# After Diligent, it has its own flags
add_compile_options( ${NOXEL_COMPILE_OPTIONS} )
add_compile_definitions( ${NOXEL_COMPILE_DEFINITIONS} )

# Diligent disables RTTI in Release for everything that links it, but the engine uses dynamic_cast
get_target_property( DILIGENT_OPTIONS Diligent-BuildSettings INTERFACE_COMPILE_OPTIONS )
string( REPLACE "/GR-" "/GR" DILIGENT_OPTIONS "${DILIGENT_OPTIONS}" )
set_target_properties( Diligent-BuildSettings PROPERTIES INTERFACE_COMPILE_OPTIONS "${DILIGENT_OPTIONS}" )

# ------------------ Settings ------------------
set( JSON_BuildTests OFF CACHE INTERNAL "" )

# ------------------ Subdirectories --------------------

include( cmake/noxel_game.cmake )

add_subdirectory( src/engine )

# A game that uses the engine doesn't need these
if ( PROJECT_IS_TOP_LEVEL )
    add_subdirectory( src/sandbox )

    enable_testing()
    add_subdirectory( src/tests )

    set_property( DIRECTORY PROPERTY VS_STARTUP_PROJECT "sandbox" )
endif ()
