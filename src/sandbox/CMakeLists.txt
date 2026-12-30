add_executable( sandbox
        main.cpp
        sandbox.cpp
        sandbox.hpp

        client/entities/c_door.cpp
        client/entities/c_door.hpp
        client/entities/c_monkey.cpp
        client/entities/c_monkey.hpp
        client/entities/c_player.cpp
        client/entities/c_player.hpp
        client/localplayer.cpp
        client/localplayer.hpp
        client/sandboxclient.cpp
        client/sandboxclient.hpp

        server/entities/door.cpp
        server/entities/door.hpp
        server/entities/monkey.cpp
        server/entities/monkey.hpp
        server/entities/player.cpp
        server/entities/player.hpp
        server/sandboxserver.cpp
        server/sandboxserver.hpp

        shared/buttons.hpp
        shared/character.hpp
        shared/door.hpp
        shared/level.cpp
        shared/level.hpp
)

target_include_directories( sandbox PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} )

# --- libs ---- #
target_link_libraries( sandbox PRIVATE
        mimalloc
        engine
)

set_target_properties( sandbox PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${GAME_BIN_DIR}"
)
