#include <mimalloc.h>

#include "engine/engine.hpp"
#include "sandbox.hpp"

// TODO: make args (command line)

int main()
{
    (void)mi_version();

    g_Engine = new Engine();
    g_Engine->Initialize( EngineArgs{"sandbox", "Sandbox"} );
    g_Engine->Run( std::make_unique<sandbox::Sandbox>() );

    delete g_Engine;
    g_Engine = nullptr;
}
