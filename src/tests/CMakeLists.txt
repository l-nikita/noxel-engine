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
