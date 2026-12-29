#include <algorithm>
#include <cstdlib>
#include <print>

#include "filesystem/filesystem.hpp"

#define CHECK(expr)                                               \
    if ( !( expr ) )                                              \
    {                                                             \
        std::println( "line {}: failed: {}", __LINE__, #expr );   \
        return EXIT_FAILURE;                                      \
    }

int main()
{
    const auto dir = std::filesystem::temp_directory_path() / "noxel_filesystem_test";
    std::filesystem::remove_all( dir );

    const auto game = dir / "game";
    const auto engine = dir / "engine";

    const fs::FileSystem files( {game, engine} );
    CHECK( files.WriteText( game / "both.txt", "game" ) );
    CHECK( files.WriteText( engine / "both.txt", "engine" ) );
    CHECK( files.WriteText( engine / "engine.txt", "engine" ) );

    // The game overrides the engine, everything else falls through
    CHECK( files.ReadText( "both.txt" ) == "game" );
    CHECK( files.ReadText( "engine.txt" ) == "engine" );
    CHECK( !files.ReadText( "missing.txt" ) );

    CHECK( files.Relative( engine / "engine.txt" ) == fs::Path( "engine.txt" ) );
    CHECK( *files.Relative( dir / "outside.txt" ).begin() == ".." );

    // An existing file is rewritten in place, a new one goes to the game
    CHECK( files.WriteText( "engine.txt", "changed" ) );
    CHECK( !files.Exists( game / "engine.txt" ) );
    CHECK( files.WriteText( "new.txt", "new" ) );
    CHECK( files.Exists( game / "new.txt" ) );

    // An overridden file is listed once
    fs::FileSystem search( {game, engine} );
    search.SearchFiles();
    CHECK( search.GetAllFiles().size() == 3 );
    CHECK( std::ranges::contains( search.GetAllFiles(), ( game / "both.txt" ).lexically_normal() ) );

    std::filesystem::remove_all( dir );
    return EXIT_SUCCESS;
}
