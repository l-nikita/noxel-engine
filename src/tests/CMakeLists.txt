add_executable( filesystem_test filesystem_test.cpp )
target_link_libraries( filesystem_test PRIVATE engine )

add_test( NAME filesystem COMMAND filesystem_test )
