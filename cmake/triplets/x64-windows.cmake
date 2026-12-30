set( VCPKG_TARGET_ARCHITECTURE x64 )
set( VCPKG_CRT_LINKAGE dynamic )
set( VCPKG_LIBRARY_LINKAGE dynamic )
set( VCPKG_PROVIDED_FORTRAN ON )

# /fp:fast makes resting bodies drift in optimized MSVC builds
if ( PORT STREQUAL "joltphysics" )
    set( VCPKG_CMAKE_CONFIGURE_OPTIONS -DCROSS_PLATFORM_DETERMINISTIC=ON )
endif ()
