set( CMAKE_FOLDER tests )

add_executable( filesystem_test filesystem_test.cpp )
target_link_libraries( filesystem_test PRIVATE engine )

add_test( NAME filesystem COMMAND filesystem_test )

add_executable( resources_test resources_test.cpp )
target_link_libraries( resources_test PRIVATE mimalloc engine )
target_compile_definitions( resources_test PRIVATE GAME_DIR=u8"${PROJECT_SOURCE_DIR}/game" )

add_test( NAME resources COMMAND resources_test )

add_executable( scene_test scene_test.cpp )
target_link_libraries( scene_test PRIVATE engine )

add_test( NAME scene COMMAND scene_test )

add_executable( physics_test physics_test.cpp )
target_link_libraries( physics_test PRIVATE engine )

add_test( NAME physics COMMAND physics_test )

add_executable( reflection_test reflection_test.cpp )
target_link_libraries( reflection_test PRIVATE engine )

add_test( NAME reflection COMMAND reflection_test )

add_executable( game_test game_test.cpp )
target_link_libraries( game_test PRIVATE engine )

add_test( NAME game COMMAND game_test )

set( SANDBOX_DIR "${PROJECT_SOURCE_DIR}/src/sandbox" )
add_executable( sandbox_test
        sandbox_test.cpp
        ${SANDBOX_DIR}/server/entities/door.cpp
        ${SANDBOX_DIR}/server/entities/lamp.cpp
        ${SANDBOX_DIR}/server/entities/monkey.cpp
        ${SANDBOX_DIR}/server/entities/player.cpp
        ${SANDBOX_DIR}/server/sandboxserver.cpp
        ${SANDBOX_DIR}/shared/level.cpp
)
target_include_directories( sandbox_test PRIVATE ${SANDBOX_DIR} )
target_link_libraries( sandbox_test PRIVATE engine )

add_test( NAME sandbox COMMAND sandbox_test )
