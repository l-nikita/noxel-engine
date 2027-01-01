# Links the engine to the executable of a game and puts it into game/bin of the project that calls this
function( noxel_setup_game TARGET )
    target_link_libraries( ${TARGET} PRIVATE
            mimalloc
            engine
    )

    set( GAME_DIR "${PROJECT_SOURCE_DIR}/game" )
    if ( PLATFORM_WIN32 )
        set( BIN_DIR "${GAME_DIR}/bin/win64" )
    else ()
        set( BIN_DIR "${GAME_DIR}/bin/linux64" )
    endif ()

    set_target_properties( ${TARGET} PROPERTIES
            RUNTIME_OUTPUT_DIRECTORY "${BIN_DIR}$<$<CONFIG:Debug>:_debug>"
    )

    # The engine looks for core next to the assets of the game
    file( REAL_PATH "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../game/core" ENGINE_CORE )
    set( GAME_CORE "${GAME_DIR}/core" )

    if ( NOT EXISTS "${GAME_CORE}" )
        file( MAKE_DIRECTORY "${GAME_DIR}" )

        if ( WIN32 )
            # Symlinks need admin rights on Windows, junctions don't
            file( TO_NATIVE_PATH "${GAME_CORE}" LINK )
            file( TO_NATIVE_PATH "${ENGINE_CORE}" DESTINATION )
            execute_process( COMMAND cmd /c mklink /J "${LINK}" "${DESTINATION}" OUTPUT_QUIET COMMAND_ERROR_IS_FATAL ANY )
        else ()
            file( CREATE_LINK "${ENGINE_CORE}" "${GAME_CORE}" SYMBOLIC )
        endif ()
    endif ()

    file( REAL_PATH "${GAME_CORE}" CURRENT_CORE )
    if ( NOT CURRENT_CORE STREQUAL ENGINE_CORE )
        message( FATAL_ERROR "${GAME_CORE} is not the core of this engine (${ENGINE_CORE}). Delete it and configure again" )
    endif ()
endfunction()
