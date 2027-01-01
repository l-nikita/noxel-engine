add_executable( sandbox
        main.cpp
        sandbox.cpp
        sandbox.hpp

        client/entities/c_player.cpp
        client/entities/c_player.hpp
        client/sandboxclient.cpp
        client/sandboxclient.hpp

        server/entities/door.cpp
        server/entities/door.hpp
        server/entities/lamp.cpp
        server/entities/lamp.hpp
        server/entities/monkey.cpp
        server/entities/monkey.hpp
        server/entities/player.cpp
        server/entities/player.hpp
        server/sandboxserver.cpp
        server/sandboxserver.hpp

        shared/buttons.hpp
        shared/character.hpp
        shared/level.cpp
        shared/level.hpp
)

target_include_directories( sandbox PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} )

noxel_setup_game( sandbox )
