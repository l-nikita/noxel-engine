#include "client/entities/c_monkey.hpp"
#include "game/client/components/modelcomponent.hpp"

namespace sandbox
{
    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    void C_Monkey::OnSpawn()
    {
        SetScale( 0.5f );
        AddComponent<game::ModelComponent>( "models/monkey_smooth.nmdl" );
    }
}
