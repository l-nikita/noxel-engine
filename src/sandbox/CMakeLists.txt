file( GLOB_RECURSE SOURCES CONFIGURE_DEPENDS
        "client/*.cpp"
        "server/*.cpp"
        "shared/*.cpp"
        "game.cpp"
        "main.cpp"
)

file( GLOB_RECURSE HEADERS CONFIGURE_DEPENDS
        "client/*.hpp"
        "server/*.hpp"
        "shared/*.hpp"
        "game.hpp"
)

set( ALL_SOURCES ${SOURCES} ${HEADERS} )

add_executable( sandbox ${ALL_SOURCES} )

target_include_directories( sandbox PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} )

noxel_setup_game( sandbox )
