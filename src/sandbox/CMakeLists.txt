add_executable( sandbox
        main.cpp
        game/player.hpp
        game/sandbox.cpp
        game/sandbox.hpp
)

# --- libs ---- #
target_link_libraries( sandbox PRIVATE
        mimalloc
        engine
)

set_target_properties( sandbox PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${GAME_BIN_DIR}"
)
